#include "transfer.h"

#include "../network/protocole.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <zlib.h>

/* Taille des blocs lus et envoyes sur le reseau. */
#define TRANSFERT_TAILLE_BLOC 65536U
/* Limite la longueur des chemins relatifs transmis dans les metadonnees. */
#define TRANSFERT_TAILLE_CHEMIN_MAX 4096U

enum {
    entree_fichier = 1,
    entree_repertoire = 2,
    /* 1 octet type + 1 octet compression + 2 octets longueur + 8 octets taille. */
    taille_meta_entree = 12
};

typedef struct {
    /* Nombre total d'octets non compresses contenus dans la source. */
    uint64_t taille_totale;
    /* Nombre d'octets deja lus pendant l'envoi. */
    uint64_t octets_transferees;
    /* Rappel optionnel appele apres chaque progression. */
    rappel_progression progression;
    /* Donnees transmises sans modification au rappel de progression. */
    void *contexte;
} etat_transfert;

/* Convertit une taille 64 bits dans le format binaire du protocole (big endian). */
static void encoder_uint64(uint8_t *destination, uint64_t valeur)
{
    int index;

    for (index=7; index>=0; --index) {
        destination[index] = (uint8_t)(valeur & 0xffU);
        valeur >>= 8;
    }
}

/* Decode un entier 64 bits du protocole en ordre reseau (big endian). */
static uint64_t decoder_uint64(const uint8_t *source)
{
    uint64_t valeur = 0;
    size_t index;

    for (index=0; index<8; ++index) {
        valeur = (valeur << 8) | source[index];
    }
    return valeur;
}

/* Joint deux chemins en ajoutant un separateur uniquement lorsque necessaire. */
static char *joindre_chemin(const char *gauche, const char *droite)
{
    size_t taille_gauche = strlen(gauche);
    size_t taille_droite = strlen(droite);
    bool separateur = taille_gauche > 0 && gauche[taille_gauche - 1] != '/';
    char *resultat = malloc(taille_gauche + taille_droite +
                            (separateur ? 2 : 1));

    if (resultat == NULL) {
        return NULL;
    }
    memcpy(resultat, gauche, taille_gauche);
    if (separateur) {
        resultat[taille_gauche++] = '/';
    }
    memcpy(resultat + taille_gauche, droite, taille_droite + 1);
    return resultat;
}

/* Calcule recursivement la taille totale des fichiers d'un chemin source. */
static int calculer_taille(const char *chemin, uint64_t *taille)
{
    struct stat informations;

    if (lstat(chemin, &informations) != 0 || S_ISLNK(informations.st_mode)) {
        return -1;
    }
    if (S_ISREG(informations.st_mode)) {
        if (informations.st_size < 0) {
            return -1;
        }
        *taille += (uint64_t)informations.st_size;
        return 0;
    }
    if (S_ISDIR(informations.st_mode)) {
        DIR *repertoire = opendir(chemin);
        struct dirent *entree;

        if (repertoire == NULL) {
            return -1;
        }
        while ((entree = readdir(repertoire)) != NULL) {
            char *enfant;
            int resultat;

            if (strcmp(entree->d_name, ".") == 0 ||
                strcmp(entree->d_name, "..") == 0) {
                continue;
            }
            enfant = joindre_chemin(chemin, entree->d_name);
            if (enfant == NULL) {
                closedir(repertoire);
                return -1;
            }
            resultat = calculer_taille(enfant, taille);
            free(enfant);
            if (resultat != 0) {
                closedir(repertoire);
                return -1;
            }
        }
        closedir(repertoire);
        return 0;
    }
    return -1;
}

/* Cree et envoie les metadonnees d'un fichier ou dossier transmis. */
static int envoyer_entree(int socket_fd, uint8_t type, uint8_t compresse,
                          const char *chemin, uint64_t taille)
{
    size_t taille_chemin = strlen(chemin);
    uint8_t *donnees;
    int resultat;

    if (taille_chemin == 0 ||
        taille_chemin > TRANSFERT_TAILLE_CHEMIN_MAX) {
        return -1;
    }
    donnees = malloc(taille_meta_entree + taille_chemin);
    if (donnees == NULL) {
        return -1;
    }
    donnees[0] = type;
    donnees[1] = compresse;
    donnees[2] = (uint8_t)((taille_chemin >> 8) & 0xffU);
    donnees[3] = (uint8_t)(taille_chemin & 0xffU);
    encoder_uint64(donnees + 4, taille);
    memcpy(donnees + taille_meta_entree, chemin, taille_chemin);
    resultat = protocole_envoyer(socket_fd, message_transfert_entree,
                                 donnees,
                                 (uint32_t)(taille_meta_entree +
                                            taille_chemin));
    free(donnees);
    return resultat;
}

/* Signale la fin du contenu d'une entree, avant l'entree suivante. */
static int envoyer_fin_entree(int socket_fd)
{
    return protocole_envoyer(socket_fd, message_transfert_fin_entree,
                             NULL, 0);
}

/* Envoie le contenu binaire d'un bloc de donnees. */
static int envoyer_bloc(int socket_fd, const void *donnees, size_t taille)
{
    return protocole_envoyer(socket_fd, message_transfert_bloc,
                             donnees, (uint32_t)taille);
}

/* Ecrit exactement tous les octets demandes, meme si write les accepte par morceaux. */
static int ecrire_tout(int fichier, const void *donnees, size_t taille)
{
    const uint8_t *curseur = donnees;

    while (taille > 0) {
        ssize_t ecrits = write(fichier, curseur, taille);
        if (ecrits < 0 && errno == EINTR) {
            continue;
        }
        if (ecrits <= 0) {
            return -1;
        }
        curseur += (size_t)ecrits;
        taille -= (size_t)ecrits;
    }
    return 0;
}

/* Ajoute les octets lus et avertit l'appelant en cas de rappel configure. */
static void notifier_progression(etat_transfert *etat, uint64_t octets)
{
    etat->octets_transferees += octets;
    if (etat->progression != NULL) {
        etat->progression(etat->octets_transferees,
                          etat->taille_totale, etat->contexte);
    }
}

/* Lit un fichier, le compresse eventuellement avec zlib et envoie ses blocs. */
static int envoyer_fichier(int socket_fd, const char *chemin,
                           const char *chemin_relatif,
                           mode_compression mode, etat_transfert *etat)
{
    struct stat informations;
    uint8_t tampon[TRANSFERT_TAILLE_BLOC];
    int fichier;
    int resultat = -1;
    z_stream flux;
    bool compresse = mode == transfert_compresse;

    if (stat(chemin, &informations) != 0 || informations.st_size < 0) {
        return -1;
    }
    if (envoyer_entree(socket_fd, entree_fichier, compresse ? 1 : 0,
                       chemin_relatif, (uint64_t)informations.st_size) != 0) {
        return -1;
    }

    fichier = open(chemin, O_RDONLY | O_NOFOLLOW);
    if (fichier < 0) {
        return -1;
    }
    memset(&flux, 0, sizeof(flux));
    if (compresse && deflateInit(&flux, Z_DEFAULT_COMPRESSION) != Z_OK) {
        close(fichier);
        return -1;
    }

    for (;;) {
        ssize_t lus = read(fichier, tampon, sizeof(tampon));
        if (lus < 0 && errno == EINTR) {
            continue;
        }
        if (lus < 0) {
            goto fin;
        }
        if (lus == 0) {
            break;
        }
        notifier_progression(etat, (uint64_t)lus);
        if (!compresse) {
            if (envoyer_bloc(socket_fd, tampon, (size_t)lus) != 0) {
                goto fin;
            }
        } else {
            uint8_t sortie[TRANSFERT_TAILLE_BLOC];
            flux.next_in = tampon;
            flux.avail_in = (uInt)lus;
            while (flux.avail_in > 0) {
                int code;
                flux.next_out = sortie;
                flux.avail_out = sizeof(sortie);
                code = deflate(&flux, Z_NO_FLUSH);
                if (code != Z_OK) {
                    goto fin;
                }
                if (flux.avail_out < sizeof(sortie) &&
                    envoyer_bloc(socket_fd, sortie,
                                 sizeof(sortie) - flux.avail_out) != 0) {
                    goto fin;
                }
            }
        }
    }

    if (compresse) {
        int code;
        uint8_t sortie[TRANSFERT_TAILLE_BLOC];

        do {
            flux.next_out = sortie;
            flux.avail_out = sizeof(sortie);
            code = deflate(&flux, Z_FINISH);
            if (code != Z_OK && code != Z_STREAM_END) {
                goto fin;
            }
            if (flux.avail_out < sizeof(sortie) &&
                envoyer_bloc(socket_fd, sortie,
                             sizeof(sortie) - flux.avail_out) != 0) {
                goto fin;
            }
        } while (code != Z_STREAM_END);
    }

    if (envoyer_fin_entree(socket_fd) == 0) {
        resultat = 0;
    }

fin:
    if (compresse) {
        deflateEnd(&flux);
    }
    close(fichier);
    return resultat;
}

/* Parcourt recursivement un chemin source et envoie fichiers et repertoires. */
static int envoyer_chemin(int socket_fd, const char *chemin,
                          const char *chemin_relatif,
                          mode_compression mode, etat_transfert *etat)
{
    struct stat informations;

    if (lstat(chemin, &informations) != 0 || S_ISLNK(informations.st_mode)) {
        return -1;
    }
    if (S_ISREG(informations.st_mode)) {
        return envoyer_fichier(socket_fd, chemin, chemin_relatif,
                               mode, etat);
    }
    if (S_ISDIR(informations.st_mode)) {
        DIR *repertoire;
        struct dirent *entree;

        if (envoyer_entree(socket_fd, entree_repertoire, 0,
                           chemin_relatif, 0) != 0) {
            return -1;
        }
        repertoire = opendir(chemin);
        if (repertoire == NULL) {
            return -1;
        }
        while ((entree = readdir(repertoire)) != NULL) {
            char *chemin_enfant;
            char *relatif_enfant;
            int resultat;

            if (strcmp(entree->d_name, ".") == 0 ||
                strcmp(entree->d_name, "..") == 0) {
                continue;
            }
            chemin_enfant = joindre_chemin(chemin, entree->d_name);
            relatif_enfant = joindre_chemin(chemin_relatif, entree->d_name);
            if (chemin_enfant == NULL || relatif_enfant == NULL) {
                free(chemin_enfant);
                free(relatif_enfant);
                closedir(repertoire);
                return -1;
            }
            resultat = envoyer_chemin(socket_fd, chemin_enfant,
                                      relatif_enfant, mode, etat);
            free(chemin_enfant);
            free(relatif_enfant);
            if (resultat != 0) {
                closedir(repertoire);
                return -1;
            }
        }
        closedir(repertoire);
        return envoyer_fin_entree(socket_fd);
    }
    return -1;
}

/*
 * Verifie qu'un chemin relatif est sur : non absolu, sans segment vide,
 * "." ou "..". Cette validation empeche une entree recue d'ecrire hors cible.
 */
static int chemin_relatif_valide(const char *chemin)
{
    const char *segment = chemin;
    const char *curseur;

    if (chemin[0] == '/' || chemin[0] == '\0') {
        return 0;
    }
    for (curseur=chemin; ; ++curseur) {
        if (*curseur == '/' || *curseur == '\0') {
            size_t longueur = (size_t)(curseur - segment);
            if (longueur == 0 ||
                (longueur == 1 && segment[0] == '.') ||
                (longueur == 2 && segment[0] == '.' &&
                 segment[1] == '.')) {
                return 0;
            }
            if (*curseur == '\0') {
                return 1;
            }
            segment = curseur + 1;
        }
    }
}

/* Cree tous les repertoires parents necessaires jusqu'au chemin complet. */
static int creer_repertoire(const char *chemin)
{
    char *copie = strdup(chemin);
    char *curseur;
    struct stat informations;
    int resultat = -1;

    if (copie == NULL) {
        return -1;
    }
    for (curseur=copie+(copie[0]=='/'); ; ++curseur) {
        if (*curseur == '/' || *curseur == '\0') {
            char caractere = *curseur;
            *curseur = '\0';
            if (copie[0] != '\0') {
                if (lstat(copie, &informations) != 0) {
                    if (errno != ENOENT || mkdir(copie, 0755) != 0) {
                        goto fin;
                    }
                } else if (!S_ISDIR(informations.st_mode)) {
                    goto fin;
                }
            }
            *curseur = caractere;
            if (caractere == '\0') {
                break;
            }
        }
    }
    resultat = 0;

fin:
    free(copie);
    return resultat;
}

/* Cree le dossier parent d'un fichier ou utilise le dossier courant. */
static int creer_parent(const char *chemin)
{
    char *parent = strdup(chemin);
    char *separateur;
    int resultat;

    if (parent == NULL) {
        return -1;
    }
    separateur = strrchr(parent, '/');
    if (separateur == NULL) {
        resultat = 0;
    } else {
        if (separateur == parent) {
            separateur[1] = '\0';
        } else {
            *separateur = '\0';
        }
        resultat = creer_repertoire(parent);
    }
    free(parent);
    return resultat;
}

/*
 * Recoit les blocs d'un fichier.
 * Les donnees sont decompressees avec zlib si la premiere entree est compressee.
 */
static int recevoir_fichier(int socket_fd, int fichier, uint8_t compresse,
                            uint64_t taille, rappel_progression progression,
                            void *contexte)
{
    message_protocole message;
    uint64_t recus = 0;
    z_stream flux;
    int flux_initialise = 0;
    int flux_termine = !compresse;
    int resultat = -1;

    memset(&flux, 0, sizeof(flux));
    if (compresse) {
        if (inflateInit(&flux) != Z_OK) {
            return -1;
        }
        flux_initialise = 1;
    }

    for (;;) {
        if (protocole_recevoir(socket_fd, &message) != 0) {
            goto fin;
        }
        if (message.type == message_transfert_fin_entree) {
            if (message.taille_donnees != 0) {
                protocole_liberer(&message);
                goto fin;
            }
            protocole_liberer(&message);
            break;
        }
        if (message.type != message_transfert_bloc ||
            message.taille_donnees == 0) {
            protocole_liberer(&message);
            goto fin;
        }

        if (!compresse) {
            if (ecrire_tout(fichier, message.donnees,
                            message.taille_donnees) != 0) {
                protocole_liberer(&message);
                goto fin;
            }
            recus += message.taille_donnees;
            if (progression != NULL) {
                progression(recus, taille, contexte);
            }
        } else {
            uint8_t sortie[TRANSFERT_TAILLE_BLOC];
            flux.next_in = message.donnees;
            flux.avail_in = message.taille_donnees;
            while (flux.avail_in > 0) {
                int code;
                size_t produits;

                flux.next_out = sortie;
                flux.avail_out = sizeof(sortie);
                code = inflate(&flux, Z_NO_FLUSH);
                if (code != Z_OK && code != Z_STREAM_END) {
                    protocole_liberer(&message);
                    goto fin;
                }
                produits = sizeof(sortie) - flux.avail_out;
                if (produits > 0) {
                    if (ecrire_tout(fichier, sortie, produits) != 0) {
                        protocole_liberer(&message);
                        goto fin;
                    }
                    recus += produits;
                    if (progression != NULL) {
                        progression(recus, taille, contexte);
                    }
                }
                if (code == Z_STREAM_END) {
                    flux_termine = 1;
                    if (flux.avail_in != 0) {
                        protocole_liberer(&message);
                        goto fin;
                    }
                    break;
                }
                if (produits == 0 && flux.avail_in > 0 &&
                    flux.avail_out == sizeof(sortie)) {
                    protocole_liberer(&message);
                    goto fin;
                }
            }
        }
        protocole_liberer(&message);
        if (recus > taille) {
            goto fin;
        }
    }

    if (recus == taille && flux_termine) {
        resultat = 0;
    }

fin:
    if (flux_initialise) {
        inflateEnd(&flux);
    }
    return resultat;
}

/*
 * Ecrit d'abord dans un fichier temporaire ".part.XXXXXX", puis renomme
 * uniquement apres un transfert complet pour eviter un fichier partiel final.
 */
static int recevoir_fichier_vers_chemin(
    int socket_fd, const char *chemin, uint8_t compresse, uint64_t taille,
    rappel_progression progression, void *contexte)
{
    static const char suffixe[] = ".part.XXXXXX";
    size_t longueur_chemin = strlen(chemin);
    char *chemin_temporaire;
    int fichier;
    int resultat;

    if (longueur_chemin > SIZE_MAX - sizeof(suffixe)) {
        return -1;
    }
    chemin_temporaire = malloc(longueur_chemin + sizeof(suffixe));
    if (chemin_temporaire == NULL) {
        return -1;
    }
    memcpy(chemin_temporaire, chemin, longueur_chemin);
    memcpy(chemin_temporaire + longueur_chemin, suffixe, sizeof(suffixe));

    fichier = mkstemp(chemin_temporaire);
    if (fichier < 0) {
        free(chemin_temporaire);
        return -1;
    }
    resultat = recevoir_fichier(socket_fd, fichier, compresse, taille,
                                progression, contexte);
    if (close(fichier) != 0) {
        resultat = -1;
    }
    if (resultat == 0 && rename(chemin_temporaire, chemin) != 0) {
        resultat = -1;
    }
    if (resultat != 0) {
        unlink(chemin_temporaire);
    }
    free(chemin_temporaire);
    return resultat;
}

/* Prepare l'envoi d'une source unique et envoie son nom comme chemin relatif initial. */
int transfert_envoyer(int socket_fd, const char *chemin,
                      mode_compression mode, rappel_progression progression,
                      void *contexte)
{
    const char *nom;
    char *chemin_relatif;
    uint64_t taille_totale = 0;
    etat_transfert etat;
    int resultat;

    if (chemin == NULL ||
        (mode != transfert_brut && mode != transfert_compresse) ||
        calculer_taille(chemin, &taille_totale) != 0) {
        return -1;
    }
    nom = strrchr(chemin, '/');
    nom = nom == NULL ? chemin : nom + 1;
    if (nom[0] == '\0' || strcmp(nom, ".") == 0 ||
        strcmp(nom, "..") == 0) {
        return -1;
    }
    chemin_relatif = strdup(nom);
    if (chemin_relatif == NULL) {
        return -1;
    }
    etat.taille_totale = taille_totale;
    etat.octets_transferees = 0;
    etat.progression = progression;
    etat.contexte = contexte;
    resultat = envoyer_chemin(socket_fd, chemin, chemin_relatif, mode, &etat);
    free(chemin_relatif);
    if (resultat != 0) {
        return -1;
    }
    return protocole_envoyer(socket_fd, message_transfert_termine, NULL, 0);
}

/*
 * Recoit les metadonnees, cree la destination adaptee et route chaque entree
 * vers la reception d'un repertoire ou d'un fichier.
 */
int transfert_recevoir(int socket_fd, const char *destination,
                       rappel_progression progression, void *contexte)
{
    message_protocole message;
    bool destination_initialisee = false;
    bool destination_repertoire = false;
    bool fichier_destination_exact_recu = false;
    size_t longueur_destination;

    if (destination == NULL || destination[0] == '\0') {
        return -1;
    }
    longueur_destination = strlen(destination);

    for (;;) {
        uint8_t *donnees;
        uint16_t taille_chemin;
        uint64_t taille;
        char *chemin_relatif;
        char *chemin_complet;
        uint8_t type;
        uint8_t compresse;

        if (protocole_recevoir(socket_fd, &message) != 0) {
            return -1;
        }
        if (message.type == message_transfert_termine) {
            bool valide = message.taille_donnees == 0;
            protocole_liberer(&message);
            return valide ? 0 : -1;
        }
        if (fichier_destination_exact_recu) {
            protocole_liberer(&message);
            return -1;
        }
        if (message.type != message_transfert_entree ||
            message.taille_donnees < taille_meta_entree) {
            protocole_liberer(&message);
            return -1;
        }
        if (message.type == message_transfert_fin_entree) {
            bool valide = message.taille_donnees == 0;
            protocole_liberer(&message);
            if (!valide) {
                return -1;
            }
            continue;
        }

        donnees = message.donnees;
        type = donnees[0];
        compresse = donnees[1];
        taille_chemin = (uint16_t)(((uint16_t)donnees[2] << 8) | donnees[3]);
        taille = decoder_uint64(donnees + 4);
        if (taille_chemin == 0 ||
            message.taille_donnees !=
                (uint32_t)taille_meta_entree + (uint32_t)taille_chemin ||
            memchr(donnees + taille_meta_entree, '\0', taille_chemin) != NULL) {
            protocole_liberer(&message);
            return -1;
        }
        chemin_relatif = malloc((size_t)taille_chemin + 1);
        if (chemin_relatif == NULL) {
            protocole_liberer(&message);
            return -1;
        }
        memcpy(chemin_relatif, donnees + taille_meta_entree, taille_chemin);
        chemin_relatif[taille_chemin] = '\0';
        protocole_liberer(&message);

        if (!chemin_relatif_valide(chemin_relatif)) {
            free(chemin_relatif);
            return -1;
        }
        if (!destination_initialisee) {
            struct stat informations_destination;
            bool destination_existe =
                stat(destination, &informations_destination) == 0;
            bool barre_finale = destination[longueur_destination - 1] == '/';

            destination_repertoire =
                type == entree_repertoire || barre_finale ||
                (destination_existe &&
                 S_ISDIR(informations_destination.st_mode));
            if ((destination_repertoire &&
                 creer_repertoire(destination) != 0) ||
                (!destination_repertoire &&
                 creer_parent(destination) != 0)) {
                free(chemin_relatif);
                return -1;
            }
            destination_initialisee = true;
        }
        if (destination_repertoire) {
            chemin_complet = joindre_chemin(destination, chemin_relatif);
        } else if (type == entree_fichier) {
            chemin_complet = strdup(destination);
        } else {
            free(chemin_relatif);
            return -1;
        }
        free(chemin_relatif);
        if (chemin_complet == NULL) {
            return -1;
        }

        if (type == entree_repertoire && compresse == 0 && taille == 0) {
            if (creer_repertoire(chemin_complet) != 0 ||
                protocole_recevoir(socket_fd, &message) != 0 ||
                message.type != message_transfert_fin_entree ||
                message.taille_donnees != 0) {
                protocole_liberer(&message);
                free(chemin_complet);
                return -1;
            }
            protocole_liberer(&message);
        } else if (type == entree_fichier && compresse <= 1) {
            char *separateur = strrchr(chemin_complet, '/');
            int resultat;

            if (separateur != NULL) {
                char sauvegarde = *separateur;
                *separateur = '\0';
                resultat = creer_repertoire(chemin_complet);
                *separateur = sauvegarde;
                if (resultat != 0) {
                    free(chemin_complet);
                    return -1;
                }
            }
            resultat = recevoir_fichier_vers_chemin(
                socket_fd, chemin_complet, compresse, taille,
                progression, contexte);
            if (resultat != 0) {
                free(chemin_complet);
                return -1;
            }
            if (!destination_repertoire) {
                fichier_destination_exact_recu = true;
            }
        } else {
            free(chemin_complet);
            return -1;
        }
        free(chemin_complet);
    }
}
