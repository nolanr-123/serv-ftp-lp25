#ifndef SERVER_DROITS_H
#define SERVER_DROITS_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    /* Autorise la lecture d'un fichier ou l'ouverture/listage d'un dossier. */
    droit_lecture = 1U << 0,
    /* Autorise l'ecriture dans un fichier ou la creation dans un dossier. */
    droit_ecriture = 1U << 1,
    /* Autorise la suppression si le dossier parent est accessible en ecriture. */
    droit_suppression = 1U << 2
} droit;

typedef uint32_t masque_droits;

/** Verifie les droits du processus sur un fichier ou un repertoire. */
bool droits_autoriser(const char *chemin, masque_droits droits_requis);

#endif
