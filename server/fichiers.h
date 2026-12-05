#ifndef SERVER_FICHIERS_H
#define SERVER_FICHIERS_H

#include <stdbool.h>
#include <stddef.h>

/** Liste les entrees d'un repertoire sans liens symboliques; liberer avec fichiers_liberer_liste(). */
int fichiers_lister(const char *chemin, char ***elements, size_t *nombre);
/** Libere les noms alloues par fichiers_lister(). */
void fichiers_liberer_liste(char **elements, size_t nombre);
/** Supprime un fichier ou un dossier recursivement. */
int fichiers_supprimer(const char *chemin);
/** Compare les chemins resolus pour verifier qu'un element reste dans la racine. */
bool fichiers_est_dans_racine(const char *racine, const char *chemin);

#endif
