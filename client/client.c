#define _DEFAULT_SOURCE

#include "client.h"
#include "../commun/action.h"
#include "../commun/opt.h"
#include "../commun/communication.h"
#include "../transfer/transfer.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define REPONSE_OK 0

/* Affiche l'aide sur la ligne de commande. */
void client_afficher_aide(const char *nom_programme) {
    printf("Usage: %s -s SERVEUR -p MOT_DE_PASSE [-P PORT] -f CHEMIN ACTION\n"
           "  -h, --help       Affiche cette aide\n"
           "  -s, --server     Adresse IP ou nom DNS (defaut: 127.0.0.1)\n"
           "  -P, --port       Port TCP (defaut: %u)\n"
           "  -p, --password   Mot de passe obligatoire\n"
           "  -f, --source     Fichier/dossier source ou destination locale\n"
           "  -u, --upload     Envoi brut de -f\n"
           "  -z, --compress   Envoi compresse de -f\n"
           "  -d, --download   Telecharge les chemins distants donnes apres les options\n"
           "  -r, --remove     Supprime les chemins distants donnes apres les options\n"
           "  -i, --interactive Lance le menu ncurses (mode par defaut)\n",
           nom_programme, CLIENT_PORT_PAR_DEFAUT);
}



resultat_options_client client_lire_options(int argc, char *argv[], configuration_client *configuration, client_options *options) {
    int option;

    if (configuration == NULL || options == NULL) {
        return options_client_erreur;
    }

    configuration->hote = "127.0.0.1";
    configuration->port = CLIENT_PORT_PAR_DEFAUT;
    configuration->mot_de_passe = NULL;
    options->action = action_envoyer;
    options->chemin_source = NULL;
    options->chemins_distants = NULL;
    options->nombre_chemins_distants = 0;
    options->mode_compression = transfert_brut;

    optind = 1;
    while ((option = getopt_long(argc, argv, "hs:P:p::u:", options_client, NULL)) != -1) {
        switch (option) {


        case 'h':
            return options_client_aide;


        case 's':
            if (optarg == NULL || optarg[0] == '\0') {
                return options_client_erreur;
            }
            configuration->hote = optarg;
            break;


        case 'P': {
            char *fin;
            unsigned long port;

            if (optarg == NULL || optarg[0] == '\0') {
                return options_client_erreur;
            }

            errno = 0;
            port = strtoul(optarg, &fin, 10);
            if (*fin != '\0' || errno != 0 || port == 0 || port > 65535) {
                return options_client_erreur;
            }
            configuration->port = (uint16_t)port;
            break;
        }


        case 'p':
            if (optarg == NULL && optind < argc && argv[optind][0] != '-') {
                optarg = argv[optind++];
            }
            if (optarg != NULL && optarg[0] == '\0') {
                return options_client_erreur;
            }
            configuration->mot_de_passe = optarg;
            break;


        case 'u':
            if (optarg == NULL || optarg[0] == '\0' || options->chemin_source != NULL) {
                return options_client_erreur;
            }
            options->chemin_source = optarg;
            break;


        default:
            return options_client_erreur;
        }
    }

    if (optind != argc || options->chemin_source == NULL) {
        return options_client_erreur;
    }

    return options_client_ok;
}




static int client_lire_reponse(int socket_client) {
    paquet reponse;

    if (recevoir_paquet(socket_client, &reponse) != 0 || reponse.size != 1) {
        return -1;
    }

    return reponse.data[0] == REPONSE_OK ? 0 : -1;
}

static void client_afficher_progression(
    uint64_t octets_transferes,
    uint64_t taille_totale,
    void *contexte);

static int client_authentifier(int socket_client, const char *mot_de_passe) {
    paquet demande = {0};
    size_t longueur = strlen(mot_de_passe);

    if (longueur == 0 || longueur >= MAX_SIZE_PAQUET) {
        return -1;
    }

    demande.data[0] = MDP;
    memcpy(&demande.data[1], mot_de_passe, longueur);
    demande.size = (uint16_t)(longueur + 1);

    if (envoyer_paquet(socket_client, &demande) != 0) {
        return -1;
    }

    return client_lire_reponse(socket_client);
}





static const char *client_nom_fichier(const char *chemin) {
    const char *nom = strrchr(chemin, '/');
    const char *separateur_windows = strrchr(chemin, '\\');

    if (separateur_windows != NULL && (nom == NULL || separateur_windows > nom)) {
        nom = separateur_windows;
    }

    return nom == NULL ? chemin : nom + 1;
}






static int client_envoyer_fichier(int socket_client, const char *chemin) {
    
    paquet demande = {0};
    const char *nom;
    size_t longueur;
    struct stat informations;

    if (chemin == NULL || chemin[0] == '\0') {
        fprintf(stderr, "Chemin du fichier manquant.\n");
        return -1;
    }
    if (stat(chemin, &informations) != 0) {
        perror("stat");
        return -1;
    }
    if (!S_ISREG(informations.st_mode)) {
        fprintf(stderr, "Seuls les fichiers sont pris en charge.\n");
        return -1;
    }

    nom = client_nom_fichier(chemin);
    longueur = strlen(nom);
    
    if (longueur == 0 || longueur > NAME_MAX || longueur >= MAX_SIZE_PAQUET) {
        fprintf(stderr, "Nom de fichier trop long ou invalide.\n");
        return -1;
    }

    demande.data[0] = UPL;
    memcpy(&demande.data[1], nom, longueur);
    demande.size = (uint16_t)(longueur + 1);

    if (envoyer_paquet(socket_client, &demande) != 0 || client_lire_reponse(socket_client) != 0) {
        fprintf(stderr, "Le serveur a refuse le fichier.\n");
        return -1;
    }

    if (transfer_envoyer_chemin(socket_client, chemin, transfert_brut, client_afficher_progression, NULL) != 0) {
        fprintf(stderr, "Echec de l'envoi du fichier.\n");
        return -1;
    }

    if (client_lire_reponse(socket_client) != 0) {
        fprintf(stderr, "Le serveur n'a pas confirme l'envoi.\n");
        return -1;
    }

    printf("Fichier envoye : %s\n", nom);
    return 0;
}





int client_lancer(const configuration_client *configuration, const client_options *options) {
    const char *mot_de_passe;
    int socket_client;
    int resultat;

    if (configuration == NULL || options == NULL ||
        configuration->hote == NULL || options->chemin_source == NULL ||
        options->action != action_envoyer ||
        options->mode_compression != transfert_brut) {
            fprintf(stderr, "Seul l'envoi brut d'un fichier est disponible.\n");
            return -1;
    }

    mot_de_passe = configuration->mot_de_passe;
    if (mot_de_passe == NULL) {
        mot_de_passe = getpass("Mot de passe : ");
    }
    if (mot_de_passe == NULL || mot_de_passe[0] == '\0') {
        fprintf(stderr, "Mot de passe requis.\n");
        return -1;
    }

    socket_client = connecter_tcp(configuration->hote, configuration->port);
    if (socket_client < 0) {
        perror("Connexion au serveur");
        return -1;
    }

    if (client_authentifier(socket_client, mot_de_passe) != 0) {
        fprintf(stderr, "Authentification refusee.\n");
        fermer_socket(socket_client);
        return -1;
    }

    resultat = client_envoyer_fichier(socket_client, options->chemin_source);
    fermer_socket(socket_client);
    return resultat;
}


//a verifier
static void client_afficher_progression(
    uint64_t octets_transferes,
    uint64_t taille_totale,
    void *contexte) {
    unsigned progression;

    (void)contexte;

    if (taille_totale == 0 || octets_transferes >= taille_totale) {
        progression = 100;
    } else {
        progression = (unsigned)(
            (double)octets_transferes * 100.0 / (double)taille_totale);
    }

    fprintf(stderr, "\rProgression : %3u%%", progression);
    if (progression == 100) {
        fputc('\n', stderr);
    }
    fflush(stderr);
}
