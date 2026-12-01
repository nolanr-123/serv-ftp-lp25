#ifndef action_H
#include <stdint.h>

//ici on met les codes des actions que le client envoie au serveur

/*
par exemple:
-download
-upload
etc...
*/

typedef enum{
    UPL, //UPLOAD
    DL, //DOWNLOAD
    MDP, //MOT DE PASSE
    RM, //REMOVE
    INT //INTERACTIVE
}enum_action;


typedef struct {
    uint8_t action;//une des valeurs du enum ci dessus
    char chemin[512];//une chaine de caractère qui est la source ou la destination 
    uint8_t compress;//mettre une valeur true/false pour activer ou non la compression du fichier
}paquet_action;

//il faut ajouter un paquet pour envoyer par petit bout les fichiers
// a faire par la personne qui s'occupe du réseau
#endif