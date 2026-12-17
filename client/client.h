#ifndef CLIENT_H
#define CLIENT_H

#include <getopt.h>
#include <stdint.h>
#include <stdbool.h>

/* 
Le programme (client) est piloté par des options en ligne de commande. On attend au minimum :

la spécification du mot de passe de connexion,
le chemin du fichier ou dossier source (utilisé pour l'envoi ou le téléchargement),
le mode de transfert (brut, téléchargement/suppression, compressé).

Liste des options (client)
Les options suivantes sont gérées au moyen de getopt/getopt_long :

-h ou --help : affiche l'aide du programme ainsi que la syntaxe d'exécution.
-s ou --server : spécifie l'adresse (IP ou nom DNS) du serveur FTP auquel se connecter.
-P ou --port : spécifie le port TCP du serveur. En l'absence de cette option, un port par défaut est utilisé (ex. 2121).
-p ou --password : spécifie le mot de passe de connexion. S'il n'est pas fourni, il est demandé interactivement.
-f ou --source : spécifie le chemin du fichier ou dossier source (utilisé pour l'envoi ou comme destination de téléchargement).
-u ou --upload : envoie l'élément source vers le serveur (mode brut).
-z ou --compress : envoie l'élément source vers le serveur en le compressant au préalable (transfert binaire par blocs).
-d ou --download : télécharge un ou plusieurs éléments depuis le serveur.
-r ou --remove : supprime un ou plusieurs éléments sur le serveur (selon les droits).
-i ou --interactive : lance l'interface interactive ncurses (menu) après connexion.

NB : si aucune des options d'action (-u, -z, -d, -r) n'est fournie, le programme bascule par défaut en mode interactif après la connexion.
*/


struct option my_options[] = {
    {.name="help",.has_arg=0,.flag=0,.val='h'},
    {.name="server",.has_arg=1,.flag=0,.val='s'},
    {.name="port",.has_arg=1,.flag=0,.val='P'},
    {.name="password",.has_arg=2,.flag=0,.val='p'},
    {.name="source",.has_arg=1,.flag=0,.val='f'},
    {.name="upload",.has_arg=0,.flag=0,.val='u'},
    {.name="compress",.has_arg=0,.flag=0,.val='z'},
    {.name="download",.has_arg=1,.flag=0,.val='d'},
    {.name="remove",.has_arg=1,.flag=0,.val='r'},
    {.name="interactive",.has_arg=0,.flag=0,.val='i'},
    {.name=0,.has_arg=0,.flag=0,.val=0}, // last element must be zero
};

typedef enum {
    NO_ACTIONS = 0,
    UPLOAD,
    DOWNLOAD,
    REMOVE,
    INTERACTIVE,
} client_actions;

typedef struct {
    char server[256]; // Adresse du serveur FTP
    uint16_t port;    // Port du serveur FTP
    char password[256]; // Mot de passe de connexion
    char source[1024]; // Chemin du fichier ou dossier source
    client_actions action; // Action à effectuer (UPLOAD, DOWNLOAD, REMOVE, INTERACTIVE)
    bool compress;
} client_config;

#endif