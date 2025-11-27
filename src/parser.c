/** @file parser.c
 * @brief Implementation of command line parsing
 * @author Nom1
 * @author Nom2
 * @date 2025-26
 * @details Implémentation des fonctions d'analyse des lignes de commande.
 */

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <fcntl.h>
#include "parser.h"
#include "processus.h"
#include <ctype.h>
#include <unistd.h> // Pour pipe()

/** @brief Fonction de suppression des espaces inutiles au début et à la fin d'une chaîne de caractères.
 * @param str Chaîne de caractères à traiter.
 * @return int 0 en cas de succès, -1 en cas d'erreur.
 */

// OK
int trim(char *str)
{
    if (str == NULL)
        return -1;

    char *start = str;
    char *end;

    // Avancer start jusqu'au premier caractère non blanc
    while (*start && isspace((unsigned char)*start))
    {
        start++;
    }

    if (*start == '\0')
    {
        str[0] = '\0';
        return 0;
    }

    // Positionner end sur le dernier caractère non blanc
    end = start + strlen(start) - 1;
    while (end > start && isspace((unsigned char)*end))
    {
        *end = '\0'; // Remplacer l'espace par '\0'
        end--;       // On recule
    }

    // Déplacer le contenu trimé vers le début de la chaine
    if (start != str)
    {
        memmove(str, start, strlen(start) + 1); // +1 pour copier '\0' aussi
    }

    return 0;
}

/** @brief Fonction de nettoyage d'une chaîne de caractères en supprimant les doublons d'espaces.
 * @param str Chaîne de caractères à nettoyer.
 * @return int 0 en cas de succès, -1 en cas d'erreur.
 */

// OK
int clean(char *str)
{
    if (str == NULL)
        return -1;

    char *src = str;
    char *dst = str;
    int space_found = 0;

    while (*src)
    {
        if (isspace((unsigned char)*src))
        {
            if (space_found == 0)
            {                    // Si on n'a pas encore touver un espace
                space_found = 1; // On marque qu'on a trouver un espace
                *dst = *src;     // On copie l'espace pour le garder
                dst++;           // On avance dst
            } // Si on a déjà trouver un espace, on avance src sans copier dans dst
        }
        else
        {
            *dst = *src;     // On copie le caractère non espace
            dst++;           // On avance dst
            space_found = 0; // On remet à zero le marqueur d'espace
        }
        src++; // On avance src
    }
    *dst = '\0'; // On termine la chaine
    return 0;
}

/** @brief Fonction d'ajout de caractères d'espacement autour de tous les caractères de la chaîne *s* présents dans *str*.
 * @param str Chaîne de caractères à traiter.
 * @param s Chaîne de caractères contenant les séparateurs.
 * @param max Taille maximale de la chaîne *str*.
 * @return int 0 en cas de succès, -1 en cas d'erreur (dépassement de taille).
 * @details Cette fonction ajoute un espace avant et après chaque occurrence d'un caractère de *s* dans *str*.
 *    Si l'ajout d'espaces dépasse la taille maximale *max*, la fonction retourne -1.
 */

// OK
int separate_s(char *str, char *s, size_t max)
{
    if (str == NULL || s == NULL)
        return -1;

    size_t len = strlen(str);
    if (len == 0)
        return 0;

    // Compter combien d'espaces supplémentaires seront nécessaires
    size_t extra_spaces = 0;
    for (size_t i = 0; i < len; i++)
    {
        if (strchr(s, str[i]))
        {
            extra_spaces += 2; // un avant + un après
        }
    }

    // Vérification du dépassement de max
    if (len + extra_spaces + 1 > max)
        return -1; // +1 pour '\0'

    // Préparer le décalage deuis la fin
    size_t new_len = len + extra_spaces;
    str[new_len] = '\0'; // Fin de la nouvelle chaine

    size_t i = len - 1;     // Indice pour parcourir l'ancienne chaine depuis la fin
    size_t j = new_len - 1; // Indice pour écrire dans la chaine finale depuis la fin

    // Boucle principale pour déclarer et ajouter les espaces
    while (1)
    {
        if (strchr(s, str[i]))
        {
            if (j < 2)
                return -1;
            str[j--] = ' ';
            str[j--] = str[i];
            str[j--] = ' ';
        }
        else
        {
            str[j] = str[i];
            j--;
        }

        if (i == 0)
            break; // Après traitement du premier caractère
        i--;
    }
    return 0;
}

/** @brief Fonction de remplacement de toutes les occurrences de la sous-chaîne *s* par la sous-chaîne *t* dans la chaîne *str*.
 * @param str Chaîne de caractères à traiter.
 * @param s Sous-chaîne à remplacer.
 * @param t Sous-chaîne de remplacement.
 * @param max Taille maximale de la chaîne *str*.
 * @return int 0 en cas de succès, -1 en cas d'erreur (dépassement de taille).
 * @details Cette fonction remplace toutes les occurrences de la sous-chaîne *s* par la sous-chaîne *t* dans la chaîne *str*.
 *    Si le remplacement dépasse la taille maximale *max*, la fonction retourne -1.
 */

// OK
int replace(char *str, const char *s, const char *t, size_t max)
{
    if (str == NULL || s == NULL || t == NULL)
        return -1;
    if (*s == '\0')
        return 0; // Eviter la boucle infini si s == ""

    size_t len_s = strlen(s);
    size_t len_t = strlen(t);
    size_t len_str = strlen(str);
    int count = 0;
    char *pos = str;
    char *p = str;

    while ((pos = strstr(p, s)))
    {
        count++;
        p = pos + len_s;
    }

    if (len_str - count * len_s + count * len_t + 1 > max)
        return -1;

    char buffer[max];
    buffer[0] = '\0';
    p = str;

    while ((pos = strstr(p, s)))
    {
        strncat(buffer, p, pos - p);
        strncat(buffer, t, len_t);
        p = pos + len_s;
    }
    strcat(buffer, p);
    strncpy(str, buffer, max - 1);

    size_t buf_len = strlen(buffer);
    if (buf_len < max)
    {
        str[buf_len] = '\0';
    }
    else
    {
        str[max - 1] = '\0';
    }

    return 0;
}

/** @brief Fonction de substitution des variables d'environnement dans une chaîne de caractères.
 * @param str Chaîne de caractères à traiter.
 * @param max Taille maximale de la chaîne *str*.
 * @return int 0 en cas de succès, -1 en cas d'erreur (dépassement de taille).
 * @details Cette fonction remplace toutes les occurrences de variables d'environnement au format $VAR ou ${VAR} par leur valeur dans la chaîne *str*.
 *    Si une variable n'existe pas, elle est remplacée par une chaîne vide.
 *    Si le remplacement dépasse la taille maximale *max*, la fonction retourne -1.
 */

// OK
int substenv(char *str, size_t max)
{
    if (str == NULL || max == 0)
        return -1;

    char tmp[4096];
    size_t i = 0, j = 0;
    size_t len = strlen(str);

    while (i < len && str[i] != 0)
    {
        if (str[i] == '$')
        {
            i++;
            char varname[128];
            size_t k = 0;

            if (str[i] == '{')
            {
                i++;
                while (str[i] != '\0' && str[i] != '}' && k < sizeof(varname) - 1)
                {
                    varname[k++] = str[i++];
                }
                if (str[i] == '}')
                    i++; // Sauter '}'
            }
            else
            {
                while ((isalnum((unsigned char)str[i]) || str[i] == '_') && k < sizeof(varname) - 1)
                {
                    varname[k++] = str[i++];
                }
            }
            varname[k] = '\0';

            const char *value = getenv(varname);
            if (!value)
                value = "";

            size_t val_len = strlen(value);
            if (j + val_len >= max - 1 || j + val_len >= sizeof(tmp) - 1)
                return -1;

            memcpy(&tmp[j], value, val_len);
            j += val_len;
        }
        else
        {
            if (j + 1 >= max - 1 || j + 1 >= sizeof(tmp) - 1)
                return -1;
            tmp[j++] = str[i++];
        }
    }
    tmp[j] = '\0';
    strncpy(str, tmp, max - 1);
    str[max - 1] = '\0';
    return 0;
}

/** @brief Fonction de découpage d'une chaîne de caractères en tokens selon un séparateur.
 * @param str Chaîne de caractères à découper. Attention, cette chaîne est modifiée par la fonction.
 * @param sep Caractère séparateur.
 * @param tokens Tableau de chaînes de caractères pour stocker les tokens extraits. Le tableau est terminé par un pointeur NULL.
 * @param max Taille maximale du tableau *tokens*.
 * @return int Nombre de tokens extraits, -1 en cas d'erreur (dépassement de taille).
 * @details Cette fonction découpe la chaîne *str* en tokens en utilisant le caractère *sep* comme séparateur.
 *    Les tokens extraits sont stockés dans le tableau *tokens*.
 *    Si le nombre de tokens dépasse la taille maximale *max*, la fonction retourne -1.
 */

// OK
int strcut(char *str, char sep, char **tokens, size_t max)
{
    if (str == NULL || tokens == NULL || max == 0)
        return -1;
    size_t count = 0;               // Compteur de tokens
    char *p = str;                  // Pointeur pour parcourir la chaine
    char *token_start = str;        // Début du token actuel
    int in_single = 0, in_double = 0;

    while (*p)
    {
        if (*p == '\\')
        {
            // Skip escaped character so it is kept as-is in the token
            if (*(p + 1) != '\0')
                p += 2;
            else
                p++;
            continue;
        }

        if (*p == '\'' && !in_double)
        {
            in_single = !in_single;
            p++;
            continue;
        }
        if (*p == '"' && !in_single)
        {
            in_double = !in_double;
            p++;
            continue;
        }

        if (*p == sep && !in_single && !in_double)
        {
            *p = '\0'; // Terminer le token courant
            if (count >= max - 1)
            {
                return -1; // trop de tokens
            }
            tokens[count++] = token_start; // Stocker le token
            token_start = p + 1;           // Prochain token commence après le séparateur
        }
        p++;
    }

    // Ajouter le dernier token (même si vide)
    if (count < max - 1)
    {
        tokens[count++] = token_start;
    }
    else
    {
        return -1;
    }
    tokens[count] = NULL; // Marqueur de fin

    /* Supprimer les quotes entourant chaque token s'il y en a */
    for (size_t i = 0; i < count; i++)
    {
        char *t = tokens[i];
        size_t len = strlen(t);
        if (len >= 2)
        {
            if ((t[0] == '"' && t[len - 1] == '"') || (t[0] == '\'' && t[len - 1] == '\''))
            {
                /* Déplacer la sous-chaîne sans les quotes */
                memmove(t, t + 1, len - 2);
                t[len - 2] = '\0';
            }
        }
    }

    return (int)count;
}

/** @brief Fonction d'analyse d'une ligne de commande.
 * @param cmdl Pointeur vers la structure de ligne de commande à remplir.
 * @param line Chaîne de caractères contenant la ligne de commande à analyser.
 * @return int 0 en cas de succès, -1 en cas d'erreur (ligne trop longue, trop de commandes, etc.).
 * @details Cette fonction analyse la ligne de commande *line* et remplit la structure *cmdl* avec les informations extraites.
 *    La ligne de commande est copiée dans *cmdl->command_line* dans la limite de MAX_CMD_LINE caractères.
 *    La ligne est ensuite nettoyée (trim, clean, separate_s, replace, substenv), puis découpée en tokens.
 *    Les tokens sont ensuite utilisés pour remplir les structures processus_t et control_flow_t dans *cmdl*.
 *    Si la ligne dépasse la taille maximale ou si le nombre de commandes dépasse MAX_CMDS, la fonction retourne -1.
 *    Si une erreur est détectée, les descripteurs de fichiers ouverts sont fermés via close_fds(cmdl) avant de retourner -1.
 */
int parse_command_line(command_line_t *cmdl, const char *line)
{
    if (!cmdl || !line)
        return -1;

    // Copie de la ligne de commande dans la structure
    strncpy(cmdl->command_line, line, MAX_CMD_LINE - 1);
    cmdl->command_line[MAX_CMD_LINE - 1] = '\0';

    // 1. Nettoyage initial
    if (trim(cmdl->command_line) != 0)
        return -1;
    if (clean(cmdl->command_line) != 0)
        return -1;

    // 2. Substitution des variables d'environnement
    if (substenv(cmdl->command_line, MAX_CMD_LINE) != 0)
        return -1;

    // 3. Gérer les opérateurs à 3 caractères
    // Protect '2>>' early by using a placeholder so later replacements like "2>" don't split it.
    if (replace(cmdl->command_line, "2>>", "__2APP__", MAX_CMD_LINE) != 0)
        return -1;
    if (replace(cmdl->command_line, "2>", " 2> ", MAX_CMD_LINE) != 0)
        return -1;
    // Supporte les formes sans espace comme ">&2" -> "> &2"
    if (replace(cmdl->command_line, ">&", " > & ", MAX_CMD_LINE) != 0)
        return -1;

    // 4. Gérer les opérateurs à 2 caractères (AVANT les simples)
    if (replace(cmdl->command_line, ">>", " >> ", MAX_CMD_LINE) != 0)
        return -1;
    if (replace(cmdl->command_line, "<<", " << ", MAX_CMD_LINE) != 0)
        return -1;
    if (replace(cmdl->command_line, "&&", " && ", MAX_CMD_LINE) != 0)
        return -1;
    /* Protect certain multi-character tokens from being split by later single-character separation.
       We replace them temporarily with placeholders, handle single-character replacements, then restore them.
    */
    if (replace(cmdl->command_line, "||", "__OR__", MAX_CMD_LINE) != 0)
        return -1;
    if (replace(cmdl->command_line, "2>>", "__2APP__", MAX_CMD_LINE) != 0)
        return -1;

    // 6. Gérer les autres opérateurs simples
    // Handle single '|' now (safe because '||' is protected as '__OR__' and '2>>' as '__2APP__')
    if (replace(cmdl->command_line, "|", " | ", MAX_CMD_LINE) != 0)
        return -1;

    // Restore the logical OR token
    if (replace(cmdl->command_line, "__OR__", " || ", MAX_CMD_LINE) != 0)
        return -1;

    // Restore the 2>> token
    if (replace(cmdl->command_line, "__2APP__", " 2>> ", MAX_CMD_LINE) != 0)
        return -1;

    // Now separate the remaining single-character operators (exclude '|')
    if (separate_s(cmdl->command_line, "<;!", MAX_CMD_LINE) != 0)
        return -1;

    // 7. Nettoyage final
    if (clean(cmdl->command_line) != 0)
        return -1;
    if (trim(cmdl->command_line) != 0)
        return -1;

    // Découpage de la ligne en tokens
    int num_tokens = strcut(cmdl->command_line, ' ', cmdl->tokens, MAX_CMD_LINE / 2 + 1);
    if (num_tokens < 0)
    {
        return -1;
    }

    // Index des tokens
    int token_index = 0;

    // Index des arguments dans le processus courant
    int argv_index = 0;
    // Premier processus de la ligne de commande
    processus_t *current_proc = add_processus(cmdl, UNCONDITIONAL);

    if (!current_proc)
        return -1;

    if (cmdl->num_commands > MAX_CMDS)
    {
        close_fds(cmdl);
        return -1;
    }

    while (cmdl->tokens[token_index] != NULL)
    {
        char *token = cmdl->tokens[token_index];

        // BIEN
        if (strcmp(token, ";") == 0)
        {
            // Fin d'une commande.
            // Si le ';' est le dernier token, on peut arrêter le parsing
            current_proc->argv[argv_index] = NULL; // Terminer argv

            if (cmdl->tokens[token_index + 1] == NULL)
            {
                break;
            }
            // Sinon, on passe au processus suivant
            current_proc = add_processus(cmdl, UNCONDITIONAL);

            if (!current_proc || cmdl->num_commands > MAX_CMDS)
            {
                fprintf(stderr, "ERROR [;]: Échec d'ajout du nouveau processus.\n");
                close_fds(cmdl);
                return -1;
            }

            // On réinitialise l'index des arguments
            argv_index = 0;
            // On passe au token suivant
            token_index++;
            continue;
        }

        // BIEN
        if (strcmp(token, "<") == 0)
        {
            // Redirection de l'entrée standard
            // Le token suivant doit être le fichier
            token_index++;
            if (cmdl->tokens[token_index] == NULL)
            {
                fprintf(stderr, "Erreur de syntaxe: fichier attendu après '<'\n");
                close_fds(cmdl);
                return -1;
            }
            // Ouvrir le fichier en lecture
            int fd = open(cmdl->tokens[token_index], O_RDONLY);
            if (fd < 0)
            {
                perror("open");
                close_fds(cmdl);
                return -1;
            }

            // Ajouter le descripteur à la liste des descripteurs ouverts
            if (add_fd(cmdl, fd) != 0)
            {
                close(fd);
                close_fds(cmdl);
                return -1;
            }

            if (current_proc->n_redirs >= 16)
            {
                fprintf(stderr, "Erreur: trop de redirections\n");
                close(fd);
                close_fds(cmdl);
                return -1;
            }
            current_proc->redirs[current_proc->n_redirs].target_fd = STDIN_FILENO;
            current_proc->redirs[current_proc->n_redirs].kind = REDIR_TO_FILE;
            current_proc->redirs[current_proc->n_redirs].fd = fd;
            current_proc->n_redirs++;
            current_proc->stdin_fd = fd;

            // On passe au token suivant
            token_index++;
            continue;
        }

        // Traitement des autres opérateurs du shell (>, >>, 2>, |, &&, ||, ...)

        // BIEN
        if (strcmp(token, ">") == 0)
        {
            token_index++;
            // Ouvrir le fichier en écriture (O_WRONLY | O_CREAT | O_TRUNC)
            if (cmdl->tokens[token_index] == NULL)
            {
                fprintf(stderr, "Erreur : fichier attendu après '>'\n");
                close_fds(cmdl);
                return -1;
            }
            char *target = cmdl->tokens[token_index];

            // Support de la duplication de descripteur: >&N (ex: > &1)
            if (target[0] == '&' && isdigit((unsigned char)target[1]))
            {
                int fddup = atoi(&target[1]);
                if (current_proc->n_redirs >= 16)
                {
                    fprintf(stderr, "Erreur: trop de redirections\n");
                    close_fds(cmdl);
                    return -1;
                }
                current_proc->redirs[current_proc->n_redirs].target_fd = STDOUT_FILENO;
                current_proc->redirs[current_proc->n_redirs].kind = REDIR_TO_FD;
                current_proc->redirs[current_proc->n_redirs].fd = fddup;
                current_proc->n_redirs++;
                current_proc->stdout_fd = fddup;
            }
            else
            {
                int fd = open(target, O_WRONLY | O_CREAT | O_TRUNC, 0644);

                if (fd < 0)
                {
                    perror("open");
                    close_fds(cmdl);
                    return -1;
                }

                // Ajouter le descripteur à la liste des descripteurs ouverts
                if (add_fd(cmdl, fd) != 0)
                {
                    close(fd);
                    close_fds(cmdl);
                    return -1;
                }

                if (current_proc->n_redirs >= 16)
                {
                    fprintf(stderr, "Erreur: trop de redirections\n");
                    close(fd);
                    close_fds(cmdl);
                    return -1;
                }
                current_proc->redirs[current_proc->n_redirs].target_fd = STDOUT_FILENO;
                current_proc->redirs[current_proc->n_redirs].kind = REDIR_TO_FILE;
                current_proc->redirs[current_proc->n_redirs].fd = fd;
                current_proc->n_redirs++;
                current_proc->stdout_fd = fd;
            }
            token_index++;
            continue;
        }

        // BIEN
        if (strcmp(token, ">>") == 0)
        {
            token_index++;
            // Ouvrir le fichier en écriture (O_WRONLY | O_CREAT | O_APPEND)
            if (cmdl->tokens[token_index] == NULL)
            {
                fprintf(stderr, "Erreur : fichier attendu après '>>'\n");
                close_fds(cmdl);
                return -1;
            }
            char *target = cmdl->tokens[token_index];
            if (target[0] == '&' && isdigit((unsigned char)target[1]))
            {
                int fddup = atoi(&target[1]);
                if (current_proc->n_redirs >= 16)
                {
                    fprintf(stderr, "Erreur: trop de redirections\n");
                    close_fds(cmdl);
                    return -1;
                }
                current_proc->redirs[current_proc->n_redirs].target_fd = STDOUT_FILENO;
                current_proc->redirs[current_proc->n_redirs].kind = REDIR_TO_FD;
                current_proc->redirs[current_proc->n_redirs].fd = fddup;
                current_proc->n_redirs++;
                current_proc->stdout_fd = fddup;
            }
            else
            {
                int fd = open(target, O_WRONLY | O_CREAT | O_APPEND, 0644);

                if (fd < 0)
                {
                    perror("open");
                    close_fds(cmdl);
                    return -1;
                }

                // Ajouter le descripteur à la liste des descripteurs ouverts
                if (add_fd(cmdl, fd) != 0)
                {
                    close(fd);
                    close_fds(cmdl);
                    return -1;
                }

                if (current_proc->n_redirs >= 16)
                {
                    fprintf(stderr, "Erreur: trop de redirections\n");
                    close(fd);
                    close_fds(cmdl);
                    return -1;
                }
                current_proc->redirs[current_proc->n_redirs].target_fd = STDOUT_FILENO;
                current_proc->redirs[current_proc->n_redirs].kind = REDIR_TO_FILE;
                current_proc->redirs[current_proc->n_redirs].fd = fd;
                current_proc->n_redirs++;
                current_proc->stdout_fd = fd;
            }

            token_index++;
            continue;
        }

        // BIEN
        if (strcmp(token, "2>") == 0)
        {
            // Reprendre le même traitement que pour ">", mais pour stderr_fd
            token_index++;
            if (cmdl->tokens[token_index] == NULL)
            {
                fprintf(stderr, "Erreur : fichier attendu après '2>'\n");
                close_fds(cmdl);
                return -1;
            }
            char *target = cmdl->tokens[token_index];
            if (target[0] == '&' && isdigit((unsigned char)target[1]))
            {
                int fddup = atoi(&target[1]);
                if (current_proc->n_redirs >= 16)
                {
                    fprintf(stderr, "Erreur: trop de redirections\n");
                    close_fds(cmdl);
                    return -1;
                }
                current_proc->redirs[current_proc->n_redirs].target_fd = STDERR_FILENO;
                current_proc->redirs[current_proc->n_redirs].kind = REDIR_TO_FD;
                current_proc->redirs[current_proc->n_redirs].fd = fddup;
                current_proc->n_redirs++;
                current_proc->stderr_fd = fddup;
            }
            else
            {
                int fd = open(target, O_WRONLY | O_CREAT | O_TRUNC, 0644);

                if (fd < 0)
                {
                    perror("open");
                    close_fds(cmdl);
                    return -1;
                }

                if (add_fd(cmdl, fd) != 0)
                {
                    close(fd);
                    close_fds(cmdl);
                    return -1;
                }

                if (current_proc->n_redirs >= 16)
                {
                    fprintf(stderr, "Erreur: trop de redirections\n");
                    close(fd);
                    close_fds(cmdl);
                    return -1;
                }
                current_proc->redirs[current_proc->n_redirs].target_fd = STDERR_FILENO;
                current_proc->redirs[current_proc->n_redirs].kind = REDIR_TO_FILE;
                current_proc->redirs[current_proc->n_redirs].fd = fd;
                current_proc->n_redirs++;
                current_proc->stderr_fd = fd;
            }

            token_index++;
            continue;
        }

        // BIEN
        if (strcmp(token, "2>>") == 0)
        {
            // Reprendre le même traitement que pour ">>", mais pour stderr_fd
            token_index++;
            if (cmdl->tokens[token_index] == NULL)
            {
                fprintf(stderr, "Erreur : fichier attendu après '2>>'\n");
                close_fds(cmdl);
                return -1;
            }
            char *target = cmdl->tokens[token_index];
            if (target[0] == '&' && isdigit((unsigned char)target[1]))
            {
                int fddup = atoi(&target[1]);
                if (current_proc->n_redirs >= 16)
                {
                    fprintf(stderr, "Erreur: trop de redirections\n");
                    close_fds(cmdl);
                    return -1;
                }
                current_proc->redirs[current_proc->n_redirs].target_fd = STDERR_FILENO;
                current_proc->redirs[current_proc->n_redirs].kind = REDIR_TO_FD;
                current_proc->redirs[current_proc->n_redirs].fd = fddup;
                current_proc->n_redirs++;
                current_proc->stderr_fd = fddup;
            }
            else
            {
                const char *filename = target;

                int fd = open(filename, O_WRONLY | O_CREAT | O_APPEND, 0644);

                if (fd < 0)
                {
                    perror("open");
                    close_fds(cmdl);
                    return -1;
                }


                if (add_fd(cmdl, fd) != 0)
                {
                    close(fd);
                    close_fds(cmdl);
                    return -1;
                }

                if (current_proc->n_redirs >= 16)
                {
                    fprintf(stderr, "Erreur: trop de redirections\n");
                    close(fd);
                    close_fds(cmdl);
                    return -1;
                }
                current_proc->redirs[current_proc->n_redirs].target_fd = STDERR_FILENO;
                current_proc->redirs[current_proc->n_redirs].kind = REDIR_TO_FILE;
                current_proc->redirs[current_proc->n_redirs].fd = fd;
                current_proc->n_redirs++;
                current_proc->stderr_fd = fd;
            }

            token_index++;
            continue;
        }

        // BIEN
        if (strcmp(token, "|") == 0)
        {
            // Pour la gestion du pipe, vous pourrez utiliser next_processus(cmdl) pour initialiser les descripteurs
            // des IOs standards de la structure processus_t courante et de la suivante.
            // next_processus(cmdl) retourne un pointeur vers le processus qui sera renvoyé par add_processus(cmdl, mode)
            // lors du prochain appel.

            // Terminer argv du processus actuel
            current_proc->argv[argv_index] = NULL;

            // Créer un pipe
            int pipefd[2];
            if (pipe(pipefd) == -1)
            {
                perror("pipe");
                close_fds(cmdl);
                return -1;
            }

            // Ajouter les descripteurs à la liste des descripteurs ouverts
            if (add_fd(cmdl, pipefd[0]) != 0 || add_fd(cmdl, pipefd[1]) != 0)
            {
                close(pipefd[0]);
                close(pipefd[1]);
                close_fds(cmdl);
                return -1;
            }

            // Le processus actuel écrit dans le pipe (stdout -> pipefd[1])
            if (current_proc->n_redirs >= 16)
            {
                close(pipefd[0]);
                close(pipefd[1]);
                close_fds(cmdl);
                return -1;
            }
            current_proc->redirs[current_proc->n_redirs].target_fd = STDOUT_FILENO;
            current_proc->redirs[current_proc->n_redirs].kind = REDIR_TO_FILE;
            current_proc->redirs[current_proc->n_redirs].fd = pipefd[1];
            current_proc->n_redirs++;
            current_proc->stdout_fd = pipefd[1];

            // Créer le processus suivant
            current_proc = add_processus(cmdl, UNCONDITIONAL);
            if (!current_proc || cmdl->num_commands > MAX_CMDS)
            {
                close_fds(cmdl);
                return -1;
            }

            // Le nouveau processus lit depuis le pipe (stdin <- pipefd[0])
            if (current_proc->n_redirs >= 16)
            {
                close(pipefd[0]);
                close(pipefd[1]);
                close_fds(cmdl);
                return -1;
            }
            current_proc->redirs[current_proc->n_redirs].target_fd = STDIN_FILENO;
            current_proc->redirs[current_proc->n_redirs].kind = REDIR_TO_FILE;
            current_proc->redirs[current_proc->n_redirs].fd = pipefd[0];
            current_proc->n_redirs++;
            current_proc->stdin_fd = pipefd[0];

            // Réinitialiser l'index des arguments
            argv_index = 0;
            token_index++;
            continue;
        }

        // BIEN
        if (strcmp(token, "&&") == 0)
        {
            // Même traitement que pour ";", mais avec le mode ON_SUCCESS
            current_proc->argv[argv_index] = NULL;

            current_proc = add_processus(cmdl, ON_SUCCESS);
            if (!current_proc || cmdl->num_commands > MAX_CMDS)
            {
                close_fds(cmdl);
                return -1;
            }
            argv_index = 0;
            token_index++;
            continue;
        }

        // BIEN
        if (strcmp(token, "||") == 0)
        {
            // Terminer l'argumentation de la commande actuelle
            current_proc->argv[argv_index] = NULL;


            // Ajouter le processus suivant avec le bon mode
        current_proc = add_processus(cmdl, ON_FAILURE);

            if (!current_proc || cmdl->num_commands > MAX_CMDS)
            {
                close_fds(cmdl);
                return -1;
            }

            argv_index = 0;
            token_index++;
            continue;
        }

        // BIEN
        if (strcmp(token, "&") == 0)
        {
            current_proc->argv[argv_index] = NULL;
            current_proc->is_background = 1;

            // 2. VERIFICATION CRITIQUE : Y a-t-il un token après le '&' ?
            if (cmdl->tokens[token_index + 1] != NULL)
            {
                // Traiter comme un séparateur de commande (équivalent à ';')
                current_proc = add_processus(cmdl, UNCONDITIONAL);

                if (!current_proc || cmdl->num_commands > MAX_CMDS)
                {
                    close_fds(cmdl);
                    return -1;
                }

                argv_index = 0;
                token_index++;
                continue; // Retourne en haut de la boucle pour lire le token 'echo'
            }
            else
            {
                // Le '&' est le dernier token
                token_index++;
                break;
            }
        }

        // BIEN
        if (strcmp(token, "!") == 0)
        {
            // Mettre le flag invert du processus courant à 1
            current_proc->invert = 1;
            token_index++;
            continue;
        }

        // Le token n'est pas un opérateur, c'est une commande ou un argument
        if (argv_index >= MAX_ARGS - 1)
        {
            fprintf(stderr, "Erreur: trop d'arguments pour une commande (max %d)\n", MAX_ARGS - 1);
            close_fds(cmdl);
            return -1;
        }

        current_proc->argv[argv_index++] = token;
        // On passe au token suivant
        token_index++;
    }
    // On a traité tous les tokens.
    // À ce moment, la structure cmdl contient toutes les informations nécessaires
    // pour exécuter la ligne de commande avec le controle de flux associé.
    current_proc->argv[argv_index] = NULL;
    return 0;
}
