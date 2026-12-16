#ifndef COMMUN_ACTION_H
#define COMMUN_ACTION_H

#include <stdint.h>

#define ACTION_CHEMIN_MAX 512

//ici on met les codes des actions que le client envoie au serveur

/*
par exemple:
-download
-upload
etc...
*/


typedef enum{
    UPL = 1,
    DL,
    MDP,
    RM,
    INT,
    LST,
    UPL_COMP
}enum_action;


typedef struct {
    uint8_t action;
    char chemin[ACTION_CHEMIN_MAX];
    uint8_t compress;
} paquet_action;

#endif
