/** @file builtins.c
 * @brief Implementation of built-in commands
 * @author Nom1
 * @author Nom2
 * @date 2025-26
 * @details Implémentation des fonctions des commandes intégrées.
 */

#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "builtins.h"
#include "processus.h"
#include <limits.h>
#include <limits.h>
#include <linux/limits.h>

/** @brief Fonction de vérification si une commande est une commande "built-in".
 * @param cmd Nom de la commande à vérifier.
 * @return int 1 si la commande est intégrée, 0 sinon.
 * @details Les commandes intégrées sont a minima: cd, exit, export, unset, pwd.
 */

 // OK
int is_builtin(const processus_t* cmd) {
    if(!cmd || !cmd->argv[0]) return 0;
    const char* name = cmd->argv[0];
    return (strcmp(name, "cd") == 0 ||
            strcmp(name, "exit") == 0 ||
            strcmp(name, "export") == 0 ||
            strcmp(name, "unset") == 0 ||
            strcmp(name, "pwd") == 0 ||
            strcmp(name, "env") == 0);
}

/** @brief Fonction d'exécution d'une commande intégrée.
 * @param cmd Pointeur vers la structure de commande à exécuter.
 * @return int 0 en cas de succès, -1 en cas d'erreur.
 */
// OK
int exec_builtin(processus_t* cmd) {
    if (!cmd || !cmd->argv[0])
        return -1;

    if (strcmp(cmd->argv[0], "cd") == 0) {
        return builtin_cd(cmd);

    } else if (strcmp(cmd->argv[0], "exit") == 0) {
        return builtin_exit(cmd);

    } else if (strcmp(cmd->argv[0], "pwd") == 0) {
        return builtin_pwd(cmd);

    } else if (strcmp(cmd->argv[0], "export") == 0) {
        return builtin_export(cmd);

    } else if(strcmp(cmd->argv[0], "unset") == 0) {
        return builtin_unset(cmd);

    } else if (strcmp(cmd->argv[0], "env") == 0) {
        return builtin_env(cmd);
    }

    return -1;  
}


/** Fonctions spécifiques aux commandes intégrées. */
/** @brief Fonction d'exécution de la commande "cd".
 * @param cmd Pointeur vers la structure de commande à exécuter.
 * @return int 0 en cas de succès, -1 en cas d'erreur.
 * @details Déplace le CWD du processus vers le répertoire spécifié dans le premier argument de la commande.
 *  Si aucun argument n'est fourni, le CWD est déplacé vers le répertoire HOME de l'utilisateur.
 *  En cas d'erreur (répertoire inexistant, permission refusée, etc.), un message d'erreur est affiché sur *cmd->stderr* et la fonction retourne un code d'erreur.
 */

// OK
int builtin_cd(processus_t* cmd) {
    if(!cmd) return -1;

    const char* path = cmd->argv[1]; // Argument du cd
    if(!path){
        path = getenv("HOME"); // Si aucun argument aller vers HOME

        if(!path){
            dprintf(cmd->stderr_fd, "cd: HOME not set\n");
            return -1;
        }
    }
    if(chdir(path) != 0){
        dprintf(cmd->stderr_fd, "cd: cannot change directory to '%s'\n", path);
        return -1;
    }
    return 0;
}

/** @brief Fonction d'exécution de la commande "exit".
 * @param cmd Pointeur vers la structure de commande à exécuter.
 * @return int 0 en cas de succès, -1 en cas d'erreur.
 * @details Termine le shell avec le code de sortie spécifié dans le premier argument de la commande.
 *  Si aucun argument n'est fourni, le shell se termine avec le code de sortie 0.
 *  En cas d'erreur (argument non numérique, etc.), un message d'erreur est affiché sur *cmd->stderr* et la fonction retourne un code d'erreur
 */

//OK
int builtin_exit(processus_t* cmd) {
    long code = 0; // Code de sortie par défaut
    
    if(cmd && cmd->argv[1]){
        char* endptr;
        /*
            strtol = string to long
            strtol(const char* nptr, char** endptr, int base);
            nptr = chaine à convertir
            endptr = pointeur qui sera positionné sur le premier caractère non convertible
        */
       code = strtol(cmd->argv[1], &endptr, 10);

       if(*endptr != '\0'){
        dprintf(cmd->stderr_fd, "exit: numeric argument required: %s\n", cmd->argv[1]);
        return -1;
       }
    }
    exit((int)code);
}

/** @brief Fonction d'exécution de la commande "export".
 * @param cmd Pointeur vers la structure de commande à exécuter.
 * @return int 0 en cas de succès, -1 en cas d'erreur.
 * @details Ajoute ou modifie une variable d'environnement dans le tableau *cmd->envp*.
 *  En cas d'erreur (format invalide ou tableau plein), un message d'erreur est affiché sur *cmd->stderr* et la fonction retourne -1.
 */
int builtin_export(processus_t* cmd) {
    if (!cmd || !cmd->argv[1]) return -1;

    char* var = cmd->argv[1];
    char* equal = strchr(var, '=');

    if (!equal) {
        dprintf(cmd->stderr_fd, "export: invalid format\n");
        return -1;
    }

    // Séparer nom et valeur
    *equal = '\0';
    char* name = var;
    char* value = equal + 1;

    // Modifier l'environnement global
    if (setenv(name, value, 1) != 0) {
        dprintf(cmd->stderr_fd, "export: failed to set variable\n");
        return -1;
    }

    return 0;
}

/** @brief Fonction d'exécution de la commande "unset".
 * @param cmd Pointeur vers la structure de commande à exécuter.
 * @return int 0 en cas de succès, -1 en cas d'erreur.
 * @details Supprime une variable d'environnement du tableau *cmd->envp*.
 *  En cas d'erreur (variable inexistante), un message d'erreur est affiché sur *cmd->stderr* et la fonction retourne -1.
 */
int builtin_unset(processus_t* cmd) {
    if (!cmd || !cmd->argv[1]) return -1;

    if (unsetenv(cmd->argv[1]) != 0) {
        dprintf(cmd->stderr_fd, "unset: failed to unset variable\n");
        return -1;
    }

    return 0;
}


/** @brief Fonction d'exécution de la commande "pwd".
 * @param cmd Pointeur vers la structure de commande à exécuter.
 * @return int 0 en cas de succès, -1 en cas d'erreur.
 * @details Affiche le répertoire de travail actuel (CWD) du processus sur la sortie standard *cmd->stdout*. En cas d'erreur, un message d'erreur est affiché sur *cmd->stderr* et la fonction retourne un code d'erreur.
 */
//OK
int builtin_pwd(processus_t* cmd) {
    if(!cmd) return -1;

    char cwd[PATH_MAX]; // Pour stocket le répertoire courant et PATH_MAX c'est une constante qui définit la taille maximale d'un chemin sur Linux

    // Récuperer le répertoire courant
    if(getcwd(cwd, sizeof(cwd)) == NULL){
        dprintf(cmd->stderr_fd, "pwd: impossible de récupérer le répertoire courant\n");
        return -1;
    }

    // Rediriger la sortie dans le discripteur et aficher le chemin suivi d'un saut de ligne
    dprintf(cmd->stdout_fd, "%s\n", cwd);
    return 0;
}

int builtin_env(processus_t *cmd) {
    if (!cmd) return -1;
    
    extern char **environ;
    
    for (int i = 0; environ[i] != NULL; i++) {
        dprintf(cmd->stdout_fd, "%s\n", environ[i]);  // Affiche l'environnement global
    }
    return 0;
}


