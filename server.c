#include "server.h"
#include "../commun/compress.h"
#include "../commun/opt.h"
#include "../commun/communication.h"
#include "../transfer/transfer.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>

#define REPONSE_OK 0
#define REPONSE_ERREUR 1



static int serveur_envoyer_reponse(int socket_client, uint8_t resultat) {
    paquet reponse = {0};

    reponse.data[0] = resultat;
    reponse.size = 1;
    return envoyer_paquet(socket_client, &reponse);
}




static int serveur_ecrire_tout(int fichier, const uint8_t *donnees, size_t taille) {
    size_t ecrits = 0;

    while (ecrits < taille) {
        ssize_t resultat = write(fichier, donnees + ecrits, taille - ecrits);
        if (resultat < 0 && errno == EINTR) {
            continue;
        }
        if (resultat <= 0) {
            return -1;
        }
        ecrits += (size_t)resultat;
    }
    return 0;
}



static int serveur_recevoir_compresse(int socket_client, int fichier) {
    uint8_t *bloc_compresse = malloc(COMPRESS_TAILLE_BLOC_MAX);
    uint8_t *bloc_decompresse = malloc(COMPRESS_TAILLE_FRACTION);
    paquet paquet_recu;
    int resultat = -1;

    if (bloc_compresse == NULL || bloc_decompresse == NULL) {
        perror("malloc");
        free(bloc_compresse);
        free(bloc_decompresse);
        return -1;
    }

    while (1) {
        size_t taille_compressee = 0;

        while (1) {
            if (recevoir_paquet(socket_client, &paquet_recu) != 0) {
                goto terminer;
            }
            if (paquet_recu.size == 0) {
                break;
            }
            if (paquet_recu.size >
                COMPRESS_TAILLE_BLOC_MAX - taille_compressee) {
                fprintf(stderr, "Bloc compresse trop volumineux.\n");
                goto terminer;
            }

            memcpy(
                bloc_compresse + taille_compressee,
                paquet_recu.data,
                paquet_recu.size);
            taille_compressee += paquet_recu.size;
        }

        if (taille_compressee == 0) {
            resultat = 0;
            break;
        }

        {
            long taille_decompressee = decompress(
                bloc_compresse,
                taille_compressee,
                bloc_decompresse,
                COMPRESS_TAILLE_FRACTION);
            if (taille_decompressee < 0 ||
                serveur_ecrire_tout(
                    fichier,
                    bloc_decompresse,
                    (size_t)taille_decompressee) != 0) {
                fprintf(stderr, "Bloc compresse invalide ou ecriture impossible.\n");
                goto terminer;
            }
        }
    }

terminer:
    free(bloc_compresse);
    free(bloc_decompresse);
    return resultat;
}



static int serveur_extraire_nom(
    const paquet *demande,
    enum_action action_attendue,
    char *nom) {
    size_t longueur;

    if (demande == NULL || nom == NULL ||
        demande->size < 2 || demande->data[0] != action_attendue) {
        return -1;
    }

    longueur = demande->size - 1;
    if (longueur > NAME_MAX || memchr(&demande->data[1], '\0', longueur) != NULL) {
        return -1;
    }

    memcpy(nom, &demande->data[1], longueur);
    nom[longueur] = '\0';
    if (nom[0] == '\0' || strcmp(nom, ".") == 0 || strcmp(nom, "..") == 0 ||
        strchr(nom, '/') != NULL || strchr(nom, '\\') != NULL) {
        return -1;
    }
    return 0;
}



static int serveur_lire_tout(int fichier,uint8_t *donnees,size_t taille) {
    
    size_t lus = 0;

    while (lus < taille) {
        ssize_t resultat = read(fichier, donnees + lus, taille - lus);
        if (resultat < 0 && errno == EINTR) {
            continue;
        }
        if (resultat <= 0) {
            return -1;
        }
        lus += (size_t)resultat;
    }
    return 0;
}

/************************************  SUPPRIMER UN FICHIER OU UN DOSSIER ****************************************************************/

static int serveur_supprimer_repertoire(int repertoire_parent, const char *nom) {
    int repertoire;
    DIR *contenu;
    struct dirent *entree;
    struct stat informations;

    /* openat ouvre le dossier par rapport au dossier parent, pas depuis le
       répertoire courant du processus. */
    repertoire = openat(repertoire_parent, nom, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    if (repertoire < 0) {
        return -1;
    }

    contenu = fdopendir(repertoire);
    if (contenu == NULL) {
        close(repertoire);
        return -1;
    }

    errno = 0;
    while ((entree = readdir(contenu)) != NULL) {
        if (strcmp(entree->d_name, ".") == 0 || strcmp(entree->d_name, "..") == 0) {
            continue;
        }

        /* fstatat vérifie l'élément sans suivre un éventuel lien symbolique. */
        if (fstatat(repertoire, entree->d_name, &informations, AT_SYMLINK_NOFOLLOW) != 0) {
            closedir(contenu);
            return -1;
        }

        if (S_ISDIR(informations.st_mode)) {
            if (serveur_supprimer_repertoire(repertoire, entree->d_name) != 0) {
                closedir(contenu);
                return -1;
            }
        /* unlinkat supprime le fichier dans le dossier désigné par son descripteur. */
        } else if (unlinkat(repertoire, entree->d_name, 0) != 0) {
            closedir(contenu);
            return -1;
        }
    }

    if (errno != 0) {
        closedir(contenu);
        return -1;
    }
    if (closedir(contenu) != 0) {
        return -1;
    }
    /* AT_REMOVEDIR indique à unlinkat de supprimer un dossier vide. */
    return unlinkat(repertoire_parent, nom, AT_REMOVEDIR);
}



static int serveur_supprimer(int socket_client, const configuration_serveur *configuration, const char *nom) {
    int repertoire;
    struct stat informations;

    if (mkdir(configuration->repertoire_racine, 0755) < 0 && errno != EEXIST) {
        perror("mkdir");
        serveur_envoyer_reponse(socket_client, REPONSE_ERREUR);
        return -1;
    }

    /* On garde un descripteur de la racine pour empêcher les opérations hors
       du répertoire racine. */
    repertoire = open(configuration->repertoire_racine, O_RDONLY | O_DIRECTORY);
    if (repertoire < 0) {
        perror("open repertoire");
        serveur_envoyer_reponse(socket_client, REPONSE_ERREUR);
        return -1;
    }

    /* fstatat travaille ici à partir de la racine déjà ouverte. */
    if (fstatat(repertoire, nom, &informations, AT_SYMLINK_NOFOLLOW) != 0 ||
        (!S_ISREG(informations.st_mode) && !S_ISDIR(informations.st_mode))) {
        close(repertoire);
        serveur_envoyer_reponse(socket_client, REPONSE_ERREUR);
        return -1;
    }

    if (S_ISDIR(informations.st_mode)) {
        if (serveur_supprimer_repertoire(repertoire, nom) != 0) {
            perror("unlink dossier");
            close(repertoire);
            serveur_envoyer_reponse(socket_client, REPONSE_ERREUR);
            return -1;
        }
    } else if (unlinkat(repertoire, nom, 0) != 0) {
        perror("unlink fichier");
        close(repertoire);
        serveur_envoyer_reponse(socket_client, REPONSE_ERREUR);
        return -1;
    }

    close(repertoire);
    if (serveur_envoyer_reponse(socket_client, REPONSE_OK) != 0) {
        return -1;
    }
    return 0;
}



static int serveur_lister(int socket_client, const configuration_serveur *configuration) {
    int descripteur;
    DIR *contenu;
    struct dirent *entree;
    struct stat informations;
    int erreur_liste = 0;
    paquet reponse = {0};

    descripteur = open(configuration->repertoire_racine, O_RDONLY | O_DIRECTORY);
    if (descripteur < 0) {
        perror("open repertoire");
        serveur_envoyer_reponse(socket_client, REPONSE_ERREUR);
        return -1;
    }

    contenu = fdopendir(descripteur);
    if (contenu == NULL) {
        perror("fdopendir");
        close(descripteur);
        serveur_envoyer_reponse(socket_client, REPONSE_ERREUR);
        return -1;
    }

    if (serveur_envoyer_reponse(socket_client, REPONSE_OK) != 0) {
        closedir(contenu);
        return -1;
    }

    while (1) {
        errno = 0;
        entree = readdir(contenu);
        if (entree == NULL) {
            if (errno != 0) {
                perror("readdir");
                erreur_liste = 1;
            }
            break;
        }

        if (strcmp(entree->d_name, ".") == 0 ||
            strcmp(entree->d_name, "..") == 0) {
            continue;
        }

        if (fstatat(
                dirfd(contenu),
                entree->d_name,
                &informations,
                AT_SYMLINK_NOFOLLOW) != 0) {
            perror("fstatat");
            erreur_liste = 1;
            break;
        }

        if (!S_ISREG(informations.st_mode) && !S_ISDIR(informations.st_mode)) {
            continue;
        }

        /* Après le statut OK, chaque entrée est 'F' ou 'D' suivi du nom.
           'E' signale une erreur et un paquet vide termine la liste. */
        reponse.data[0] = S_ISDIR(informations.st_mode) ? 'D' : 'F';
        memcpy(&reponse.data[1], entree->d_name, strlen(entree->d_name));
        reponse.size = (uint16_t)(strlen(entree->d_name) + 1);
        if (envoyer_paquet(socket_client, &reponse) != 0) {
            closedir(contenu);
            return -1;
        }
    }

    if (closedir(contenu) != 0) {
        perror("closedir");
        erreur_liste = 1;
    }

    if (erreur_liste) {
        reponse.data[0] = 'E';
        reponse.size = 1;
        if (envoyer_paquet(socket_client, &reponse) != 0) {
            return -1;
        }
    }

    reponse.size = 0;
    if (envoyer_paquet(socket_client, &reponse) != 0) {
        return -1;
    }
    return erreur_liste ? -1 : 0;
}





static int serveur_envoyer_taille(int socket_client, uint64_t taille) {
    paquet reponse = {0};
    unsigned int index;

    reponse.size = 8;
    for (index = 0; index < 8; ++index) {
        reponse.data[7 - index] = (uint8_t)((taille >> (index * 8)) & 0xff);
    }
    return envoyer_paquet(socket_client, &reponse);
}






/******************************************* TELECHARGER UN FICHIER ****************************************************************/


static int serveur_telecharger(int socket_client, const configuration_serveur *configuration, const char *nom_fichier) {
    int repertoire = -1;
    int fichier = -1;
    struct stat informations;
    uint64_t taille_restante;
    paquet bloc = {0};

    if (mkdir(configuration->repertoire_racine, 0755) < 0 && errno != EEXIST) {
        perror("mkdir");
        return -1;
    }

    repertoire = open( configuration->repertoire_racine, O_RDONLY | O_DIRECTORY);
    if (repertoire < 0) {
        perror("open repertoire");
        return -1;
    }

    fichier = openat(repertoire, nom_fichier, O_RDONLY | O_NOFOLLOW);
    if (fichier < 0) {
        perror("open fichier");
        close(repertoire);
        serveur_envoyer_reponse(socket_client, REPONSE_ERREUR);
        return -1;
    }

    if (fstat(fichier, &informations) != 0) {
        perror("stat fichier");
        close(fichier);
        close(repertoire);
        serveur_envoyer_reponse(socket_client, REPONSE_ERREUR);
        return -1;
    }
    if (!S_ISREG(informations.st_mode)) {
        fprintf(stderr, "Le chemin demande n'est pas un fichier.\n");
        close(fichier);
        close(repertoire);
        serveur_envoyer_reponse(socket_client, REPONSE_ERREUR);
        return -1;
    }

    taille_restante = (uint64_t)informations.st_size;

    if (serveur_envoyer_reponse(socket_client, REPONSE_OK) != 0 || serveur_envoyer_taille(socket_client, taille_restante) != 0) {
        close(fichier);
        close(repertoire);
        return -1;
    }

    while (taille_restante > 0) {
        size_t taille_bloc = taille_restante < TRANSFER_TAILLE_BLOC ? (size_t)taille_restante : TRANSFER_TAILLE_BLOC;

        if (serveur_lire_tout(fichier, bloc.data, taille_bloc) != 0) {
            perror("read");
            close(fichier);
            close(repertoire);
            return -1;
        }

        bloc.size = (uint16_t)taille_bloc;
        if (envoyer_paquet(socket_client, &bloc) != 0) {
            close(fichier);
            close(repertoire);
            return -1;
        }

        taille_restante -= taille_bloc;
    }

    bloc.size = 0;
    if (envoyer_paquet(socket_client, &bloc) != 0) {
        close(fichier);
        close(repertoire);
        return -1;
    }

    close(fichier);
    close(repertoire);
    return 0;
}










/******************************************* OTIONS SERVEUR *******************************************/

/* Affiche l'aide sur la ligne de commande. */
void serveur_afficher_aide(const char *nom_programme) {
    printf("Usage: %s -p MOT_DE_PASSE [-r RACINE] [-P PORT] [-m]\n"
           "  -h, --help       Affiche cette aide\n"
           "  -P, --port       Port TCP (defaut: %u)\n"
           "  -p, --password   Mot de passe exige\n"
           "  -r, --root       Repertoire racine servi (defaut: ./ftp_root)\n"
           "  -m, --multi      Accepte plusieurs clients simultanement\n",
           nom_programme, (unsigned)SERVER_PORT_PAR_DEFAUT);
}


/* Analyse les options de la ligne de commande et remplit la structure de configuration. */
resultat_options_serveur serveur_lire_options(int argc, char *argv[], configuration_serveur *configuration) {
    int option;

    if (configuration == NULL) {
        return options_serveur_erreur;
    }

    configuration->port = SERVER_PORT_PAR_DEFAUT;
    configuration->mot_de_passe = NULL;
    configuration->repertoire_racine = "ftp_root";
    configuration->mode = serveur_connexion_unique;

    optind = 1;
    while ((option = getopt_long(argc, argv, "hP:p:r:m", options_serveur, NULL)) != -1) {
        switch (option) {

            case 'h':
                return options_serveur_aide;
            

            case 'P': {
                char *fin;
                unsigned long port;

                if (optarg == NULL || optarg[0] == '\0') {
                    return options_serveur_erreur;
                }
                errno = 0;
                port = strtoul(optarg, &fin, 10);
                if (*fin != '\0' || errno != 0 || port == 0 ||
                    port > UINT16_MAX) {
                    return options_serveur_erreur;
                }
                configuration->port = (uint16_t)port;
                break;
            }


            case 'p':
                if (optarg == NULL || optarg[0] == '\0') {
                    return options_serveur_erreur;
                }
                configuration->mot_de_passe = optarg;
                break;

            
            case 'r':
                if (optarg == NULL || optarg[0] == '\0') {
                    return options_serveur_erreur;
                }
                configuration->repertoire_racine = optarg;
                break;


            case 'm':
                configuration->mode = serveur_connexions_multiples;
                break;

                
            default:
                return options_serveur_erreur;
        }
    }

    if (optind != argc || configuration->mot_de_passe == NULL) {
        return options_serveur_erreur;
    }
    return options_serveur_ok;
}







/****************************** LANCEMENT ET GESTION DES CLIENTS ***********************************************/

int serveur_lancer(const configuration_serveur *configuration) {
    int socket_serveur;
    int repertoire;
    int traitement_reussi;

    if (configuration == NULL || configuration->port == 0 ||
        configuration->mot_de_passe == NULL ||
        configuration->repertoire_racine == NULL || 
        configuration->repertoire_racine[0] == '\0') {
        return -1;
    }

    if (mkdir(configuration->repertoire_racine, 0755) < 0 && errno != EEXIST) {
        perror("mkdir repertoire");
        return -1;
    }

    repertoire = open(configuration->repertoire_racine, O_RDONLY | O_DIRECTORY);
    if (repertoire < 0) {
        perror("open repertoire");
        return -1;
    }
    close(repertoire);

    socket_serveur = ecouter_tcp(configuration->port, 5);
    if (socket_serveur < 0) {
        perror("ecoute TCP");
        return -1;
    }

    printf("Serveur en ecoute sur le port %u\n", (unsigned)configuration->port);
    fflush(stdout);

    do {
        int socket_client;

        do {
            socket_client = accepter_tcp(socket_serveur);
        } while (socket_client < 0 && errno == EINTR);

        if (socket_client < 0) {
            perror("accept");
            fermer_socket(socket_serveur);
            return -1;
        }

        traitement_reussi =
            serveur_traiter_client(socket_client, configuration) == 0;
        if (!traitement_reussi) {
            fprintf(stderr, "Erreur lors du traitement du client.\n");
        }
        fermer_socket(socket_client);
    } while (configuration->mode == serveur_connexions_multiples);

    fermer_socket(socket_serveur);
    return 0;
}




int serveur_traiter_client(
    int socket_client,
    const configuration_serveur *configuration) {
    paquet demande;
    char nom_fichier[NAME_MAX + 1];
    int repertoire = -1;
    int fichier = -1;
    int ecriture_reussie = 1;
    int transfert_termine = 0;
    int reception_reussie = 1;
    int transfert_compresse = 0;

    if (socket_client < 0 || configuration == NULL) {
        return -1;
    }

    if (serveur_authentifier_client(socket_client, configuration->mot_de_passe) != 0) {
        return -1;
    }
    if (recevoir_paquet(socket_client, &demande) != 0) {
        serveur_envoyer_reponse(socket_client, REPONSE_ERREUR);
        return -1;
    }

    if (demande.size > 0 && demande.data[0] == LST) {
        if (demande.size != 1) {
            serveur_envoyer_reponse(socket_client, REPONSE_ERREUR);
            return -1;
        }
        return serveur_lister(socket_client, configuration);
    }

    if (demande.size >= 2 && demande.data[0] == DL) {
        if (serveur_extraire_nom(
                &demande,
                DL,
                nom_fichier) != 0) {
            serveur_envoyer_reponse(socket_client, REPONSE_ERREUR);
            return -1;
        }
        return serveur_telecharger(
            socket_client,
            configuration,
            nom_fichier);
    }

    if (demande.size >= 2 && demande.data[0] == RM) {
        if (serveur_extraire_nom(&demande, RM, nom_fichier) != 0) {
            serveur_envoyer_reponse(socket_client, REPONSE_ERREUR);
            return -1;
        }
        return serveur_supprimer(socket_client, configuration, nom_fichier);
    }

    if (demande.size >= 2 && demande.data[0] == UPL_COMP) {
        transfert_compresse = 1;
        if (serveur_extraire_nom(&demande, UPL_COMP, nom_fichier) != 0) {
            serveur_envoyer_reponse(socket_client, REPONSE_ERREUR);
            return -1;
        }
    } else if (serveur_extraire_nom(&demande, UPL, nom_fichier) != 0) {
        serveur_envoyer_reponse(socket_client, REPONSE_ERREUR);
        return -1;
    }

    if (mkdir(configuration->repertoire_racine, 0755) < 0 && errno != EEXIST) {
        perror("mkdir");
        serveur_envoyer_reponse(socket_client, REPONSE_ERREUR);
        return -1;
    }
    repertoire = open(configuration->repertoire_racine, O_RDONLY | O_DIRECTORY);
    if (repertoire < 0) {
        perror("open repertoire");
        serveur_envoyer_reponse(socket_client, REPONSE_ERREUR);
        return -1;
    }

    /* openat crée/tronque le fichier à partir du dossier racine ouvert,
       plutôt qu'en utilisant directement un chemin complet. */
    fichier = openat(repertoire, nom_fichier, O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW, 0644);
    if (fichier < 0) {
        perror("open fichier");
        close(repertoire);
        serveur_envoyer_reponse(socket_client, REPONSE_ERREUR);
        return -1;
    }
    if (serveur_envoyer_reponse(socket_client, REPONSE_OK) != 0) {
        close(fichier);
        unlinkat(repertoire, nom_fichier, 0);
        close(repertoire);
        return -1;
    }

    if (transfert_compresse) {
        if (serveur_recevoir_compresse(socket_client, fichier) == 0) {
            transfert_termine = 1;
        } else {
            reception_reussie = 0;
        }
    }

    while (!transfert_compresse && !transfert_termine && reception_reussie) {
        if (recevoir_paquet(socket_client, &demande) != 0) {
            reception_reussie = 0;
        } else if (demande.size == 0) {
            transfert_termine = 1;
        } else if (ecriture_reussie &&
            serveur_ecrire_tout(fichier, demande.data, demande.size) != 0) {
            perror("write");
            ecriture_reussie = 0;
        }
    }

    if (!transfert_termine || !reception_reussie) {
        ecriture_reussie = 0;
    }
    if (close(fichier) != 0) {
        perror("close fichier");
        ecriture_reussie = 0;
    }
    if (!ecriture_reussie) {
        unlinkat(repertoire, nom_fichier, 0);
    }
    close(repertoire);

    if (serveur_envoyer_reponse(
            socket_client,
            ecriture_reussie ? REPONSE_OK : REPONSE_ERREUR) != 0) {
        return -1;
    }
    return ecriture_reussie ? 0 : -1;
}




int serveur_authentifier_client(int socket_client,const char *mot_de_passe) {
    paquet demande;
    size_t longueur;
    int authentifie;

    if (socket_client < 0 || mot_de_passe == NULL) {
        return -1;
    }

    longueur = strlen(mot_de_passe);
    if (longueur == 0 || longueur >= MAX_SIZE_PAQUET ||
        recevoir_paquet(socket_client, &demande) != 0) {
        return -1;
    }

    authentifie = demande.size == longueur + 1 &&
        demande.data[0] == MDP &&
        memcmp(&demande.data[1], mot_de_passe, longueur) == 0;

    if (serveur_envoyer_reponse(
            socket_client,
            authentifie ? REPONSE_OK : REPONSE_ERREUR) != 0) {
        return -1;
    }
    return authentifie ? 0 : -1;
}

