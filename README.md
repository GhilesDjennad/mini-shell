# Mini-shell

Un interpréteur de commandes Unix écrit en C. Il lit une ligne, l'analyse, puis lance les programmes avec `fork`, `execve`, `dup2`, `pipe` et `waitpid`.

Il gère les suites de commandes (`;`, `&&`, `||`), l'arrière-plan (`&`), l'inversion du résultat (`!`), les redirections, les tubes, les variables d'environnement et six commandes intégrées.

Projet universitaire réalisé en binôme (2025-2026), à partir d'un squelette de code imposé par le sujet ([`doc/projet.md`](doc/projet.md)).

## Sommaire

1. [Aperçu](#aperçu)
2. [Fonctionnalités](#fonctionnalités)
3. [Prérequis](#prérequis)
4. [Compiler et lancer](#compiler-et-lancer)
5. [Structure du dépôt](#structure-du-dépôt)
6. [Fonctionnement interne](#fonctionnement-interne)
7. [Tests](#tests)
8. [Limites connues](#limites-connues)
9. [Auteurs](#auteurs)

## Aperçu

Le prompt affiche l'utilisateur et le dossier courant, en couleur :

```text
ghiles@/home/ghiles/mini-shell >> echo bonjour | grep bon
bonjour
ghiles@/home/ghiles/mini-shell >> ls fichier_absent 2> erreurs.txt || echo "ls a échoué"
ls a échoué
ghiles@/home/ghiles/mini-shell >> cat erreurs.txt
ls: cannot access 'fichier_absent': No such file or directory
ghiles@/home/ghiles/mini-shell >> export NOM=Ghiles
ghiles@/home/ghiles/mini-shell >> echo "Bonjour $NOM" > salut.txt ; cat salut.txt
Bonjour Ghiles
ghiles@/home/ghiles/mini-shell >> ! false && echo inversé
inversé
ghiles@/home/ghiles/mini-shell >> cd /tmp && pwd
/tmp
ghiles@/tmp >> exit
```

## Fonctionnalités

### Commandes et enchaînements

| Syntaxe | Exemple | Effet |
|---|---|---|
| `cmd args` | `ls -l` | Lance un programme, cherché dans le `PATH` |
| `&` | `sleep 5 & echo suite` | Lance la commande en arrière-plan, sans l'attendre |
| `!` | `! false && echo ok` | Inverse le succès et l'échec de la commande |
| `;` | `echo A ; echo B` | Enchaîne les commandes sans condition |
| `&&` | `make && ./minishell` | Lance la suivante seulement si la précédente réussit |
| `\|\|` | `ls absent \|\| echo raté` | Lance la suivante seulement si la précédente échoue |

Une commande introuvable affiche `commande: command not found` et compte comme un échec (code 127), ce qui permet de la rattraper avec `||`.

### Redirections et tubes

| Syntaxe | Exemple | Effet |
|---|---|---|
| `<` | `wc -l < notes.txt` | Lit l'entrée standard depuis un fichier |
| `>` | `ls > liste.txt` | Écrit la sortie standard dans un fichier (remplacement) |
| `>>` | `date >> journal.txt` | Écrit la sortie standard à la fin d'un fichier (ajout) |
| `2>` | `ls absent 2> erreurs.txt` | Écrit la sortie d'erreur dans un fichier (remplacement) |
| `2>>` | `ls absent 2>> erreurs.txt` | Écrit la sortie d'erreur à la fin d'un fichier (ajout) |
| `2>&1` | `ls absent > tout.txt 2>&1` | Envoie la sortie d'erreur vers la sortie standard |
| `>&2` | `echo attention >&2` | Envoie la sortie standard vers la sortie d'erreur |
| `\|` | `cat notes.txt \| grep todo \| wc -l` | Relie la sortie d'une commande à l'entrée de la suivante |

Les redirections s'appliquent dans l'ordre où elles sont écrites, comme dans bash : `> tout.txt 2>&1` envoie les deux sorties dans le fichier, alors que `2>&1 > tout.txt` laisse les erreurs à l'écran.

### Variables et guillemets

- `$VAR` et `${VAR}` sont remplacées par la valeur de la variable d'environnement, ou par rien si elle n'existe pas.
- Les guillemets simples et doubles regroupent plusieurs mots en un seul argument : `mkdir "mon dossier"`.

### Commandes intégrées

| Commande | Effet |
|---|---|
| `cd [dossier]` | Change de dossier courant (sans argument : `$HOME`) |
| `pwd` | Affiche le dossier courant |
| `export VAR=valeur` | Crée ou modifie une variable d'environnement |
| `unset VAR` | Supprime une variable d'environnement |
| `env` | Affiche toutes les variables d'environnement |
| `exit [code]` | Quitte le shell, avec le code indiqué (0 par défaut) |

Elles s'exécutent dans le processus du shell lui-même : lancées dans un processus fils, `cd` et `export` n'auraient aucun effet sur le shell. Elles acceptent quand même les redirections et les tubes : `pwd > dossier.txt`, `env | grep PATH`.

Ctrl+D quitte aussi le shell.

## Prérequis

| Outil | Usage |
|---|---|
| Linux | Le code utilise `<linux/limits.h>` |
| Compilateur C (gcc ou clang) | Compiler le projet |
| make | Lancer la compilation |
| Doxygen (facultatif) | Générer la documentation du code |

Sur Debian ou Ubuntu :

```bash
sudo apt install build-essential
```

## Compiler et lancer

```bash
git clone https://github.com/GhilesDjennad/mini-shell.git
cd mini-shell
make
./minishell
```

Le code compile sans avertissement avec `-Wall -Wextra`.

| Commande | Effet |
|---|---|
| `make` | Compile les sources et crée l'exécutable `minishell` |
| `make doc` | Génère la documentation dans `doc/html` (nécessite Doxygen) |
| `make clean` | Supprime les fichiers objets (`build/*.o`) |
| `make deepclean` | Supprime aussi l'exécutable et la documentation |

## Structure du dépôt

```text
mini-shell/
├── include/
│   ├── processus.h     structures processus_t, control_flow_t et command_line_t
│   ├── parser.h        analyse de la ligne de commande
│   └── builtins.h      commandes intégrées
├── src/
│   ├── main.c          boucle principale et prompt
│   ├── parser.c        nettoyage, variables, découpage en tokens, construction des structures
│   ├── processus.c     lancement des processus, redirections, contrôle de flux
│   └── builtins.c      cd, pwd, export, unset, env, exit
├── build/              fichiers objets produits par make
├── doc/
│   ├── projet.md       sujet du projet
│   ├── Doxyfile        configuration de Doxygen
│   └── images/         schéma des structures de données
├── tests.txt           lignes de commande de test
└── Makefile
```

## Fonctionnement interne

### 1. La boucle principale (`main.c`)

À chaque tour : affichage du prompt, lecture de la ligne avec `fgets`, analyse avec `parse_command_line()`, puis exécution avec `launch_command_line()`. Une erreur d'analyse ou d'exécution affiche un message et passe à la ligne suivante, sans quitter le shell.

### 2. L'analyse de la ligne (`parser.c`)

1. **Nettoyage** : suppression des espaces en trop au début, à la fin et entre les mots.
2. **Variables** : remplacement de `$VAR` et `${VAR}` par leur valeur.
3. **Opérateurs** : ajout d'espaces autour des opérateurs pour pouvoir découper la ligne. `||` et `2>>` sont d'abord remplacés par des marqueurs temporaires, pour ne pas être coupés en deux par le traitement de `|` et de `2>`.
4. **Découpage** : la ligne est coupée sur les espaces, sauf entre guillemets, puis les guillemets sont retirés.
5. **Construction** : chaque mot est soit un argument, soit un opérateur. Un opérateur d'enchaînement crée un nouveau processus relié au précédent :
   - `;` et `&` en mode inconditionnel ;
   - `&&` en mode « si succès » ;
   - `||` en mode « si échec ».

   Une redirection ouvre le fichier et s'ajoute à la liste ordonnée des redirections du processus. Un `|` crée un tube entre les deux processus.

Le schéma ci-dessous, fourni avec le sujet, montre comment ces structures sont reliées :

![Structures de données du shell](doc/images/schema_struct.png)

### 3. L'exécution (`processus.c`)

- `launch_command_line()` parcourt les processus. Après chaque commande, elle suit le lien « si succès » si le code de retour vaut 0, le lien « si échec » sinon, et à défaut le lien inconditionnel. Avec `!`, le code est inversé avant ce choix. Une commande en arrière-plan passe directement à la suivante.
- Une commande intégrée s'exécute directement dans le shell, en écrivant dans les descripteurs de ses redirections.
- Une commande externe est cherchée dans le `PATH`, puis lancée avec `fork()`. Dans le processus fils :
  1. les redirections sont appliquées dans l'ordre avec `dup2()` ;
  2. tous les descripteurs ouverts par le shell sont fermés. Sans cette étape, l'extrémité d'écriture d'un tube resterait ouverte et la commande qui lit attendrait indéfiniment ;
  3. le programme est lancé avec `execve()`.
- Le shell ferme ses propres copies des descripteurs, puis attend la fin du fils avec `waitpid()`, sauf en arrière-plan. Le code de retour vaut 127 pour une commande introuvable, et 128 + le numéro du signal si le programme a été tué par un signal.

## Tests

Le fichier [`tests.txt`](tests.txt) contient 50 lignes de commande qui couvrent les fonctionnalités du sujet : enchaînements, arrière-plan, inversion, redirections, tubes, guillemets, variables et commandes intégrées. Il se teste ligne par ligne, en les tapant dans le shell.

Certaines lignes testent volontairement des erreurs (`cd non_existant`, `ls azerty 2> error.txt`). D'autres supposent que des dossiers existent déjà (`Bureau`, `dossier/dossier`).

## Limites connues

- **`>` et `&` doivent être entourés d'espaces** : `echo hi > f.txt` et `sleep 1 &` fonctionnent, mais pas `echo hi>f.txt` ni `sleep 1&`. Les autres opérateurs (`|`, `;`, `&&`, `||`, `<`, `>>`, `2>`) fonctionnent aussi collés.
- **Après une condition non remplie, la fin de la ligne est abandonnée** : `false && echo A ; echo B` n'affiche rien, alors que bash affiche `B`. Chaque commande n'est reliée qu'à celle qui la suit directement.
- **Les commandes d'un tube sont lancées et attendues l'une après l'autre.** Si la première écrit plus que la capacité du tube (64 Ko sous Linux), elle reste bloquée : `seq 1 100000 | wc -l` ne se termine pas.
- **Les variables sont remplacées sur toute la ligne avant l'exécution** : `export A=1 ; echo $A` affiche une ligne vide, mais `echo $A` fonctionne à la ligne suivante. Elles sont aussi remplacées entre guillemets simples.
- **Les processus en arrière-plan terminés ne sont pas récupérés** par `waitpid()` : ils restent à l'état zombie jusqu'à la fermeture du shell.
- **Pas de gestion des signaux** : Ctrl+C arrête aussi le shell. Pas d'historique ni d'édition de la ligne.

## Auteurs

**Ghiles Djennad**, en binôme.

Le sujet, le squelette de code et le schéma des structures ont été fournis par l'équipe pédagogique.
