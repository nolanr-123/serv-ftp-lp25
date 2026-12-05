#include "fichiers.h"

#include <dirent.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

/* Compare deux noms pour trier les resultats sans distinction de casse. */
static int comparer_noms(const void *gauche, const void *droite)
{
    const char *const *nom_gauche = gauche;
    const char *const *nom_droite = droite;
    return strcasecmp(*nom_gauche, *nom_droite);
}

/* Copie un nom dans la liste et marque visuellement les dossiers avec "/". */
static int ajouter_nom(char ***elements, size_t *nombre, const char *nom,
                       bool est_repertoire)
{
    char **nouveaux_elements;
    size_t taille_nom = strlen(nom);
    char *copie;

    copie = malloc(taille_nom + (est_repertoire ? 2 : 1));
    if (copie == NULL) {
        return -1;
    }
    memcpy(copie, nom, taille_nom);
    if (est_repertoire) {
        copie[taille_nom++] = '/';
    }
    copie[taille_nom] = '\0';

    nouveaux_elements = realloc(*elements,
                                (*nombre + 1) * sizeof(**elements));
    if (nouveaux_elements == NULL) {
        free(copie);
        return -1;
    }
    *elements = nouveaux_elements;
    (*elements)[*nombre] = copie;
    ++*nombre;
    return 0;
}

/* Lit un dossier, ignore les liens symboliques puis trie ses entrees. */
int fichiers_lister(const char *chemin, char ***elements, size_t *nombre)
{
    DIR *repertoire;
    struct dirent *entree;

    if (chemin == NULL || elements == NULL || nombre == NULL) {
        return -1;
    }
    *elements = NULL;
    *nombre = 0;
    repertoire = opendir(chemin);
    if (repertoire == NULL) {
        return -1;
    }

    while ((entree = readdir(repertoire)) != NULL) {
        char chemin_entree[PATH_MAX];
        struct stat informations;
        int longueur;

        if (strcmp(entree->d_name, ".") == 0 ||
            strcmp(entree->d_name, "..") == 0) {
            continue;
        }
        longueur = snprintf(chemin_entree, sizeof(chemin_entree), "%s/%s",
                            chemin, entree->d_name);
        if (longueur < 0 || (size_t)longueur >= sizeof(chemin_entree) ||
            lstat(chemin_entree, &informations) != 0) {
            fichiers_liberer_liste(*elements, *nombre);
            *elements = NULL;
            *nombre = 0;
            closedir(repertoire);
            return -1;
        }
        if (S_ISLNK(informations.st_mode)) {
            continue;
        }
        if (ajouter_nom(elements, nombre, entree->d_name,
                        S_ISDIR(informations.st_mode)) != 0) {
            fichiers_liberer_liste(*elements, *nombre);
            *elements = NULL;
            *nombre = 0;
            closedir(repertoire);
            return -1;
        }
    }
    closedir(repertoire);
    qsort(*elements, *nombre, sizeof(**elements), comparer_noms);
    return 0;
}

/* Libere toutes les chaines et le tableau produit par fichiers_lister(). */
void fichiers_liberer_liste(char **elements, size_t nombre)
{
    size_t index;

    for (index=0; index<nombre; ++index) {
        free(elements[index]);
    }
    free(elements);
}

/* Supprime un fichier ou vide un dossier avant de supprimer ce dossier. */
static int supprimer_recursivement(const char *chemin)
{
    struct stat informations;

    if (lstat(chemin, &informations) != 0) {
        return -1;
    }
    if (!S_ISDIR(informations.st_mode) || S_ISLNK(informations.st_mode)) {
        return unlink(chemin);
    }
    {
        DIR *repertoire = opendir(chemin);
        struct dirent *entree;

        if (repertoire == NULL) {
            return -1;
        }
        while ((entree = readdir(repertoire)) != NULL) {
            char chemin_entree[PATH_MAX];
            int longueur;

            if (strcmp(entree->d_name, ".") == 0 ||
                strcmp(entree->d_name, "..") == 0) {
                continue;
            }
            longueur = snprintf(chemin_entree, sizeof(chemin_entree), "%s/%s",
                                chemin, entree->d_name);
            if (longueur < 0 ||
                (size_t)longueur >= sizeof(chemin_entree) ||
                supprimer_recursivement(chemin_entree) != 0) {
                closedir(repertoire);
                return -1;
            }
        }
        closedir(repertoire);
    }
    return rmdir(chemin);
}

/* Valide le chemin puis lance la suppression recursive. */
int fichiers_supprimer(const char *chemin)
{
    if (chemin == NULL || chemin[0] == '\0') {
        return -1;
    }
    return supprimer_recursivement(chemin);
}

/* Verifie que le chemin resolu, ou son parent, appartient a la racine autorisee. */
bool fichiers_est_dans_racine(const char *racine, const char *chemin)
{
    char racine_reelle[PATH_MAX];
    char chemin_reel[PATH_MAX];
    char parent[PATH_MAX];
    char *separateur;
    size_t longueur_racine;

    if (racine == NULL || chemin == NULL ||
        realpath(racine, racine_reelle) == NULL) {
        return false;
    }
    if (realpath(chemin, chemin_reel) == NULL) {
        if (strlen(chemin) >= sizeof(parent)) {
            return false;
        }
        strcpy(parent, chemin);
        separateur = strrchr(parent, '/');
        if (separateur == NULL) {
            strcpy(parent, ".");
        } else if (separateur == parent) {
            separateur[1] = '\0';
        } else {
            *separateur = '\0';
        }
        if (realpath(parent, chemin_reel) == NULL) {
            return false;
        }
    }

    longueur_racine = strlen(racine_reelle);
    if (longueur_racine == 1 && racine_reelle[0] == '/') {
        return chemin_reel[0] == '/';
    }
    return strncmp(racine_reelle, chemin_reel, longueur_racine) == 0 &&
           (chemin_reel[longueur_racine] == '\0' ||
            chemin_reel[longueur_racine] == '/');
}
