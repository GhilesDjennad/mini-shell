/** @file processus.c
 * @brief Implementation of process management functions
 * @author Nom1
 * @author Nom2
 * @date 2025-26
 * @details Implémentation des fonctions de gestion des processus.
 */

#define _GNU_SOURCE
#define _POSIX_C_SOURCE 199309L
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <sys/wait.h>
#include "processus.h"
#include "builtins.h"
#include <unistd.h>
#include <sys/stat.h>
#include <limits.h>

/**
 * @brief Fonction d'initialisation d'une structure de processus.
 * @param proc Pointeur vers la structure de processus à initialiser.
 * @return int 0 en cas de succès, -1 en cas d'erreur.
 * @details Cette fonction initialise les champs de la structure avec les valeurs suivantes:
 * - *pid*: 0
 * - *argv*: {NULL}
 * - *envp*: {NULL}
 * - *path*: NULL
 * - *stdin_fd*: 0
 * - *stdout_fd*: 1
 * - *stderr_fd*: 2
 * - *status*: 0
 * - *is_background*: 0
 * - *start_time*: {0}
 * - *end_time*: {0}
 * - *cf*: NULL
 */
int init_processus(processus_t *proc)
{
    if (!proc)
        return -1;

    proc->pid = 0;
    proc->path = NULL;
    proc->stdin_fd = 0;
    proc->stdout_fd = 1;
    proc->stderr_fd = 2;
    proc->status = 0;
    proc->is_background = 0;
    proc->invert = 0;
    proc->cf = NULL;
    proc->start_time.tv_sec = proc->start_time.tv_nsec = 0;
    proc->end_time.tv_sec = proc->end_time.tv_nsec = 0;

    for (int i = 0; i < MAX_ARGS; i++)
        proc->argv[i] = NULL;

    for (int i = 0; i < MAX_ENV; i++)
        proc->envp[i] = NULL;

    return 0;
}

/** @brief Cherche le chemin complet d'une commande dans le PATH.
 * @param cmd Nom de la commande (ex: "ls").
 * @return char* Chemin complet si trouvé, NULL sinon.
 * @details La mémoire allouée doit être libérée après usage.
 */
char *find_command_path(const char *cmd, char **envp)
{
    if (!cmd)
        return NULL;

    // Si le nom contient un '/', on suppose que c’est déjà un chemin
    if (strchr(cmd, '/'))
    {
        return strdup(cmd);
    }

    // Récupérer PATH depuis l'environnement
    char *path_env = NULL;
    for (int i = 0; envp && envp[i]; i++)
    {
        if (strncmp(envp[i], "PATH=", 5) == 0)
        {
            path_env = envp[i] + 5;
            break;
        }
    }
    if (!path_env)
        path_env = "/bin:/usr/bin"; // valeur par défaut

    char *path_copy = strdup(path_env);
    char *token = strtok(path_copy, ":");
    while (token)
    {
        char full_path[1024];
        snprintf(full_path, sizeof(full_path), "%s/%s", token, cmd);
        if (access(full_path, X_OK) == 0)
        {
            free(path_copy);
            return strdup(full_path);
        }
        token = strtok(NULL, ":");
    }
    free(path_copy);
    return NULL;
}

/** @brief Fonction de lancement d'un processus à partir d'une structure de processus.
 * @param proc Pointeur vers la structure de processus à lancer.
 * @return int 0 en cas de succès, un code d'erreur sinon.
 * @details Cette fonction utilise *fork()* et *execve()* pour lancer le processus décrit par la structure.
 *    Elle gère également les redirections des IOs standards (via *dup2()*).
 *    En cas de succès, le champ *pid* de la structure est mis à jour avec le PID du processus fils.
 *    Le flag *is_background* détermine si on attend la fin du processus ou non.
 *    La valeur de *status* est mise à jour à l'issue de l'exécution avec le code de retour du processus fils lorsque le flag *is_background* est désactivé.
 *    Les temps de démarrage et d'arrêt sont enregistrés dans *start_time* et *end_time* respectivement. *end_time* est mis à jour uniquement si *is_background* est désactivé.
 *    Les descripteurs de fichiers ouverts sont gérés dans *cf->cmdl->opened_descriptors* : le processus "fils" ferme tous les descripteurs listés dans ce tableau avant d'exécuter la commande.
 */
int launch_processus(processus_t *proc)
{
    if (!proc || !proc->argv[0])
        return -1;

    extern char **environ;

    // ---- Gestion des builtins ----
    if (is_builtin(proc))
    {
        // Pour les builtins, copier l'environnement actuel SANS libérer l'ancien
        int i = 0;

        // Libérer l'ancien environnement seulement si'il existe
        for (i = 0; i < MAX_ENV && proc->envp[i] != NULL; i++)
        {
            free(proc->envp[i]);
            proc->envp[i] = NULL;
        }

        // Copier l'environnement système actuel
        i = 0;
        while (environ[i] && i < MAX_ENV - 1)
        {
            proc->envp[i] = strdup(environ[i]);
            i++;
        }
        proc->envp[i] = NULL;

        clock_gettime(CLOCK_REALTIME, &proc->start_time);
        int res = exec_builtin(proc);
        proc->status = (res == 0) ? 0 : 1;
        clock_gettime(CLOCK_REALTIME, &proc->end_time);
        return res;
    }

    // ---- Gestion des commaneds externes ----

    // Pour les commandes externes, copier l'environnement juste avant le fork
    int i = 0;

    // Libérer l'ancien environnement
    for (i = 0; i < MAX_ENV && proc->envp[i] != NULL; i++)
    {
        free(proc->envp[i]);
        proc->envp[i] = NULL;
    }

    // Copier l'environnement système actuel
    i = 0;
    while (environ[i] && i < MAX_ENV - 1)
    {
        proc->envp[i] = strdup(environ[i]);
        i++;
    }
    proc->envp[i] = NULL;

    // Rechercher le chemin complet de la commande
    char *found_path = find_command_path(proc->argv[0], proc->envp);
    if (!found_path)
    {
        dprintf(proc->stderr_fd, "%s: command not found\n", proc->argv[0]);
        // Mettre le status du processus à 127 (code d'échec "command not found")
        proc->status = 127;
        return 0; // retourne 0 (succès) pour la fonction launch_processus mais le status du processus est échec (127)
    }
    proc->path = found_path;

    // Enregister le moment du lancement
    // CLOCK_REALTIME correspond à l'horloge système réelle
    clock_gettime(CLOCK_REALTIME, &proc->start_time);

    // Créer un nouveau processus
    pid_t pid = fork();
    if (pid < 0)
        return -1;

    if (pid == 0)
    {
        // Processus fils
        /*
        Le fils va préparer son environnement avant d'exécuter le nouveau programme
        Les étapes sont :
            1- Rediriger les entrées/sorties
            2- Fermer les descripteurs inutiles
            3- Lancer le programme avec execve()
        */

        // Rediriger les entrées/sorties
        if (proc->stdin_fd != 0)
            dup2(proc->stdin_fd, 0); // Copie stdin_fd dans le descripteur 0
        if (proc->stdout_fd != 1)
            dup2(proc->stdout_fd, 1); // Copie stdout_fd dans le descripteur 1
        if (proc->stderr_fd != 2)
            dup2(proc->stderr_fd, 2); // Copie stderr_fd dans le descripteur 2

        // Fermer les descripteur inutiles
        if (proc->cf && proc->cf->cmdl)
        {
            for (int i = 0; i < proc->cf->cmdl->nb_opened; i++)
            {
                close(proc->cf->cmdl->opened_descriptors[i]);
            }
        }

        // Lancer le programme
        execve(proc->path, proc->argv, proc->envp);

        // Si execve échoue
        perror("execve");
        _exit(1); // Termine le fils sans affecté le père
    }
    else
    {
        // On est dans le processus père
        // Le père garde le pid du fils dans la structure
        proc->pid = pid;

        // Attendre le fils si l'éxecution ne se fait pas en background
        if (!proc->is_background)
        {
            int status;
            // Attendre le processus fils
            if (waitpid(proc->pid, &status, 0) != -1)
            {
                // EXTRATION DU VRAI CODE DE SORTIE ICI
                if (WIFEXITED(status))
                {
                    proc->status = WEXITSTATUS(status);
                }
                else
                {
                    // Terminé par un signal, erreur, etc.
                    proc->status = 1; // Échec
                }
            }
            else
            {
                // Erreur de waitpid
                proc->status = 1;
            }
            // Enregistrer L'heure de fin
            clock_gettime(CLOCK_REALTIME, &proc->end_time);
        }
    }
    free(proc->path);
    proc->path = NULL;
    return 0;
}

/** @brief Fonction d'initialisation d'une structure de contrôle de flux.
 * @param cf Pointeur vers la structure de contrôle de flux à initialiser.
 * @return int 0 en cas de succès, -1 en cas d'erreur.
 * @details Cette fonction initialise les champs de la structure avec les valeurs suivantes:
 * - *proc*: NULL
 * - *unconditionnal_next*: NULL
 * - *on_success_next*: NULL
 * - *on_failure_next*: NULL
 * - *cmdl*: NULL
 */
int init_control_flow(control_flow_t *cf)
{
    if (!cf)
        return -1;

    cf->proc = NULL;
    cf->unconditionnal_next = NULL;
    cf->on_success_next = NULL;
    cf->on_failure_next = NULL;
    cf->cmdl = NULL;

    return 0;
}

/** @brief Fonction d'ajout d'un processus à la structure de contrôle de flux.
 * @param cmdl Pointeur vers la structure de ligne de commande dans laquelle le processus doit être ajouté.
 * @param mode Mode d'ajout (UNCONDITIONAL, ON_SUCCESS, ON_FAILURE).
 * @return processus_t* Pointeur vers le processus ajouté, ou NULL en cas d'erreur (tableau plein par exemple).
 * @details Cette fonction ajoute le processus *proc* à la structure de contrôle de flux *cf* selon le mode spécifié:
 * Le dernier élément du tableau *commands* est retourné après avoir été initialisé dans le dernier élément du tableau *flow*.
 * Cette structure control_flow_t est mise à jour pour que le champ *proc* pointe vers le processus ajouté et la liste est mise à jour de la manière suivante :
 * - Si *mode* est UNCONDITIONAL, *proc* est ajouté à la liste des processus à exécuter inconditionnellement après le processus courant.
 * - Si *mode* est ON_SUCCESS, *proc* est ajouté à la liste des processus à exécuter uniquement si le processus courant s'est terminé avec succès (code de retour 0).
 * - Si *mode* est ON_FAILURE, *proc* est ajouté à la liste des processus à exécuter uniquement si le processus courant s'est terminé avec un échec (code de retour non nul).
 */
processus_t *add_processus(command_line_t *cmdl, control_flow_mode_t mode)
{
    // Vérifier que le cmdl est valide et que le tableau des processus n'est pas plein
    if (!cmdl || cmdl->num_commands >= MAX_CMDS)
        return NULL;

    // Trouver le prochain index libre pour ajouter le processus dedans
    int idx = cmdl->num_commands;
    // Initialiser le processus
    if (init_processus(&cmdl->commands[idx]) != 0)
        return NULL;
    // Initialiser le control flow
    if (init_control_flow(&cmdl->flow[idx]) != 0)
        return NULL;

    // Relier le nouveau processus au précédent selon le mode
    if (idx > 0)
    {                                                   // S'il y a un processus précédent
        control_flow_t *prev_cf = &cmdl->flow[idx - 1]; // Pointe vers le control_flow_t du processus précédent

        switch (mode)
        {
        case UNCONDITIONAL: // Toujours exécuter le suivant
            prev_cf->unconditionnal_next = &cmdl->flow[idx];
            break;

        case ON_SUCCESS: // Exécuter si le précédent réussit (status == 0)
            prev_cf->on_success_next = &cmdl->flow[idx];
            break;

        case ON_FAILURE: // Exécuter si le précédent échoue (status != 0)
            prev_cf->on_failure_next = &cmdl->flow[idx];
            break;
        }
    }

    // Mettre à jour le pointeur proc dans le nouveau control flow
    cmdl->flow[idx].proc = &cmdl->commands[idx]; // Chaque flow doit savoir quel processus il représente
    // Lier le processus à son contol flow
    cmdl->commands[idx].cf = &cmdl->flow[idx];

    // Incrémenter le nombre de commandes
    cmdl->num_commands++;

    // Retourner le pointeur vers le processus ajouté
    return &cmdl->commands[idx];
}

/** @brief Fonction de récupération du prochain processus à exécuter selon le contrôle de flux.
 * @param cmdl Pointeur vers la structure de ligne de commande.
 * @return processus_t* Pointeur vers le prochain processus à exécuter, ou NULL si le nombre maximum est atteint.
 * @details Cette fonction retourne un pointeur vers la structure processus_t dans le tableau *commands* situé à l'indice *num_commands + 1*.
 *  Si le nombre maximum de commandes est atteint (MAX_CMDS), la fonction retourne NULL.
 *  Cela permet notamment d'initialiser les descripteurs des IOs standards qui dépendent du processus en court de traitement (dans le cas des pipes par exemple).
 */
processus_t *next_processus(command_line_t *cmdl)
{
    // Si la cmdl n'est pas valide ou aucune commande n'a encore été ajoutée, on a rien à exécuter
    if (!cmdl || cmdl->num_commands == 0)
        return NULL;

    // Récupérer le flux du dernier processus ajouté
    control_flow_t *current_cf = &cmdl->flow[cmdl->num_commands - 1];

    // Vérifier si le nombre max est atteint
    if (cmdl->num_commands >= MAX_CMDS)
        return NULL;

    processus_t *next_proc = NULL;

    // Vérifier les flux conditionnels selon le status du processus courant
    if (current_cf->proc)
    {
        int status = current_cf->proc->status;

        if (status == 0 && current_cf->on_success_next)
        {
            next_proc = current_cf->on_success_next->proc;
        }
        else if (status != 0 && current_cf->on_failure_next)
        {
            next_proc = current_cf->on_failure_next->proc;
        }
        else if (current_cf->unconditionnal_next)
        {
            next_proc = current_cf->unconditionnal_next->proc;
        }
    }

    // Retourner le processus choisi
    return next_proc;
}

/** @brief Fonction d'ajout d'un descripteur de fichier à la structure de contrôle de flux.
 * @param cmdl Pointeur vers la structure de ligne de commande.
 * @param fd Descripteur de fichier à ajouter.
 * @return int 0 en cas de succès, -1 en cas d'erreur (tableau plein ou fd invalide).
 * @details Cette fonction ajoute le descripteur de fichier *fd* au tableau *opened_descriptors* de la structure *cf*.
 *    Si le tableau est plein ou si *fd* est invalide (négatif), la fonction retourne -1
 */
int add_fd(command_line_t *cmdl, int fd)
{
    if (!cmdl || fd < 0)
        return -1;

    // Vérifier si le tableau n'est pas plein
    if (cmdl->nb_opened >= MAX_CMDS * 3 + 1)
        return -1;

    // Ajouter le descripteur à la prochaine position libre
    cmdl->opened_descriptors[cmdl->nb_opened] = fd;

    // Incrémenter le compteur
    cmdl->nb_opened++;
    return 0;
}

/** @brief Fonction de fermeture des descripteurs de fichiers listés dans la structure de contrôle de flux.
 * @param cmdl Pointeur vers la structure de ligne de commande.
 * @return int 0 en cas de succès, -1 en cas d'erreur.
 * @details Cette fonction ferme tous les descripteurs de fichiers listés dans le tableau *opened_descriptors* de la structure *cf*.
 *    Après fermeture, les entrées du tableau sont remises à -1.
 */
int close_fds(command_line_t *cmdl)
{
    if (!cmdl)
        return -1;

    for (int i = 0; i < cmdl->nb_opened; i++)
    {
        int fd = cmdl->opened_descriptors[i]; // Récuperer le descripteur courant

        if (fd >= 0)
        { // On ferme unoquement les descripteurs valides
            close(fd);
            cmdl->opened_descriptors[i] = -1; // On marque la case comme vide
        }
    }

    // Réinitialiser le compteur
    cmdl->nb_opened = 0;
    return 0;
}

/** @brief Fonction d'initialisation d'une structure de ligne de commande.
 * @param cmdl Pointeur vers la structure de ligne de commande à initialiser.
 * @return int 0 en cas de succès, -1 en cas d'erreur.
 * @details Cette fonction initialise les champs de la structure avec les valeurs suivantes:
 * - *command_line*: "\0"
 * - *tokens*: {NULL}
 * - *commands*: tableau de processus initialisés via *init_processus()*
 * - *flow*: tableau de contrôle de flux initialisé via *init_control_flow()*
 * - *num_commands*: 0
 * - *opened_descriptors*: {-1}
 */
int init_command_line(command_line_t *cmdl)
{
    if (!cmdl)
        return -1;

    cmdl->num_commands = 0;
    cmdl->nb_opened = 0;
    cmdl->command_line[0] = '\0';

    // Initialiser tokens
    for (int i = 0; i < MAX_CMD_LINE / 2 + 1; i++)
        cmdl->tokens[i] = NULL;

    // Initialiser les descripteurs ouverts à -1
    for (int i = 0; i < MAX_CMDS * 3 + 1; i++)
        cmdl->opened_descriptors[i] = -1;

    // Initialiser chaque processus et sa structure de contrôle de flux
    for (int i = 0; i < MAX_CMDS; i++)
    {
        if (init_processus(&cmdl->commands[i]) != 0)
        {
            dprintf(2, "init_command_line: erreur lors de l'initialisation du processus %d\n", i);
            return -1;
        }
        cmdl->flow[i].proc = &cmdl->commands[i];
        cmdl->flow[i].unconditionnal_next = NULL;
        cmdl->flow[i].on_success_next = NULL;
        cmdl->flow[i].on_failure_next = NULL;
        cmdl->flow[i].cmdl = cmdl;
    }

    return 0;
}

/** @brief Fonction de lancement d'une ligne de commande.
 * @param cmdl Pointeur vers la structure de ligne de commande à lancer.
 * @return int 0 en cas de succès, un code d'erreur sinon.
 * @details Cette fonction lance les processus selon le flux défini dans la structure *cmdl*. Les lancements sont effectués via *launch_processus()* en
 *    respectant les conditions de contrôle de flux (inconditionnel, en cas de succès, en cas d'échec).
 *    Le tableau *opened_descriptors* est utilisé pour fermer les descripteurs ouverts au moment de l'initialisation des structures processus_t.
 *    La fonction retourne 0 si tous les processus à lancer en fonction du contrôle de flux ont pu être lancés sans erreur.
 */
int launch_command_line(command_line_t *cmdl)
{
    if (!cmdl)
        return -1;

    // Vérifier qu'il y a au moins un processus
    if (cmdl->num_commands == 0)
        return 0;

    // Pointer vers le premier processus
    processus_t *current = &cmdl->commands[0];

    while (current != NULL)
    {
        if (!current->cf)
        {
            fprintf(stderr, "Error: processus control flow non initialisé\n");
            return -1;
        }

        // Sauvgarder les descripteurs du processus actuel
        int save_stdin = current->stdin_fd;
        int save_stdout = current->stdout_fd;
        int save_stderr = current->stderr_fd;

        // Lancer le processus actuel
        int res = launch_processus(current);

        // Nous ne faisons plus de 'return' immédiat ici
        // car l'échec de la recherche de commande est géré dans launch_processus
        if (res != 0)
        {
            // En cas d'erreur, fermer les descripteurs et sortir
            close_fds(cmdl);
        }

        // Fermer les descripteurs dans le parent
        // Le processus fils a déjà dupliqué ce dont il a besoin
        // On ferme uniquement les descripteurs > 2 (pas stdin/stdout/stderr standards)
        if (save_stdin > 2)
        {
            close(save_stdin);
        }

        if (save_stdout > 2)
        {
            close(save_stdout);
        }

        if (save_stderr > 2)
        {
            close(save_stderr);
        }

        // Si le processus est en background, on ne connait pas encore son status
        // Donc on ne suit que le flux inconditionnel pour avancer
        if (current->is_background)
        {
            current = current->cf->unconditionnal_next ? current->cf->unconditionnal_next->proc : NULL;
            continue;
        }

        // Gestion de l'inversion du status (opérateur !)
        if (current->invert)
        {
            if (current->status == 0)
            {
                current->status = 1; // Le succès devient un échec
            }
            else
            {
                current->status = 0; // L'échec devien un succès
            }
        }

        // Déterminer le prochain processus selon le control flow
        int status = current->status;
        processus_t *next_proc = NULL;

        if (status == 0)
        {
            // Succès
            // 1. Priorité au lien ON_SUCCESS (pour '&&')
            if (current->cf->on_success_next)
            {
                next_proc = current->cf->on_success_next->proc;
            }
            // 2. Sinon on prend le lien UNCONDITIONAL (pour ';')
            else if (current->cf->unconditionnal_next)
            {
                next_proc = current->cf->unconditionnal_next->proc;
            }
        }
        else
        {
            // Echec
            // 1. Priorité au lien ON_FAILURE (pour '||')
            if (current->cf->on_failure_next)
            {
                next_proc = current->cf->on_failure_next->proc;
            }
            // 2. Sinon, on prend le lien UNCONDITIONAL (pour ';')
            else if (current->cf->unconditionnal_next)
            {
                next_proc = current->cf->unconditionnal_next->proc;
            }
        }
        current = next_proc; // Passage au processus suivant ou NULL pour terminer
    }

    // Fermer tous les descripteurs restants à la fin
    close_fds(cmdl);

    return 0;
}
