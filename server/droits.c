#include "droits.h"

#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static bool autoriser_suppression(const char *chemin)
{
    /* Sous Unix, supprimer un element exige l'ecriture et la traversee du parent. */
    char *parent = strdup(chemin);
    char *separateur;
    int resultat;

    if (parent == NULL) {
        return false;
    }
    separateur = strrchr(parent, '/');
    if (separateur == NULL) {
        strcpy(parent, ".");
    } else if (separateur == parent) {
        separateur[1] = '\0';
    } else {
        *separateur = '\0';
    }
    resultat = access(parent, W_OK | X_OK);
    free(parent);
    return resultat == 0;
}

/* Verifie les permissions effectives du processus pour les operations demandees. */
bool droits_autoriser(const char *chemin, masque_droits droits_requis)
{
    struct stat informations;

    if (chemin == NULL || chemin[0] == '\0') {
        return false;
    }
    if ((droits_requis & (droit_lecture | droit_ecriture)) != 0 &&
        stat(chemin, &informations) != 0) {
        return false;
    }
    if ((droits_requis & droit_lecture) != 0) {
        int acces = R_OK | (S_ISDIR(informations.st_mode) ? X_OK : 0);
        if (access(chemin, acces) != 0) {
            return false;
        }
    }
    if ((droits_requis & droit_ecriture) != 0) {
        int acces = W_OK | (S_ISDIR(informations.st_mode) ? X_OK : 0);
        if (access(chemin, acces) != 0) {
            return false;
        }
    }
    if ((droits_requis & droit_suppression) != 0 &&
        !autoriser_suppression(chemin)) {
        return false;
    }
    return true;
}
