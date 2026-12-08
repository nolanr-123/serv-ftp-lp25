#include "client.h"

#include <errno.h>
#include <getopt.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

/* Affiche l'aide sur la ligne de commande. */
void client_afficher_aide(const char *nom_programme) {
    printf("Usage: %s -s SERVEUR [-P PORT] [-p MOT_DE_PASSE] -f CHEMIN ACTION\n"
           "  -h, --help       Affiche cette aide\n"
           "  -s, --server     Adresse IP ou nom DNS (defaut: 127.0.0.1)\n"
           "  -P, --port       Port TCP (defaut: %u)\n"
           "  -p, --password   Mot de passe (demande s'il est omis)\n"
           "  -f, --source     Fichier/dossier source ou destination locale\n"
           "  -u, --upload     Envoi brut de -f\n"
           "  -z, --compress   Envoi compresse de -f\n"
           "  -d, --download   Telecharge les chemins distants donnes apres les options\n"
           "  -r, --remove     Supprime les chemins distants donnes apres les options\n"
           "  -i, --interactive Lance le menu ncurses (mode par defaut)\n",
           nom_programme, CLIENT_PORT_PAR_DEFAUT);
}

static int definir_action(options_client *options, bool *action_fournie, action_client action, mode_compression mode) {
    if (*action_fournie) {
        return -1;
    }

    options->action = action;
    options->mode_compression = mode;
    *action_fournie = true;
    return 0;
}


resultat_options_client client_lire_options(int argc, char *argv[], configuration_client *configuration, options_client *options) {
    static const struct option options_longues[] = {
        {"help", no_argument, NULL, 'h'},
        {"server", required_argument, NULL, 's'},
        {"port", required_argument, NULL, 'P'},
        {"password", required_argument, NULL, 'p'},
        {"source", required_argument, NULL, 'f'},
        {"upload", no_argument, NULL, 'u'},
        {"compress", no_argument, NULL, 'z'},
        {"download", no_argument, NULL, 'd'},
        {"remove", no_argument, NULL, 'r'},
        {"interactive", no_argument, NULL, 'i'},
        {NULL, 0, NULL, 0}
    };
    bool action_fournie = false;
    int option;

    if (configuration == NULL || options == NULL) {
        return options_client_erreur;
    }
    configuration->hote = "127.0.0.1";
    configuration->port = CLIENT_PORT_PAR_DEFAUT;
    configuration->mot_de_passe = NULL;
    options->action = action_interactif;
    options->chemin_source = NULL;
    options->chemins_distants = NULL;
    options->nombre_chemins_distants = 0;
    options->mode_compression = transfert_brut;

    optind = 1;
    while ((option = getopt_long(argc, argv, "hs:P:p:f:uzdri", options_longues, NULL)) != -1) {
        switch (option) {
        case 'h':
            return options_client_aide;
        case 's':
            if (optarg[0] == '\0') {
                return options_client_erreur;
            }
            configuration->hote = optarg;
            break;
        case 'P': {
            char *fin;
            unsigned long port;

            if (optarg[0] < '0' || optarg[0] > '9') {
                return options_client_erreur;
            }
            errno = 0;
            port = strtoul(optarg, &fin, 10);
            if (*optarg == '\0' || *fin != '\0' || errno != 0 || port == 0 || port > 65535) {
                return options_client_erreur;
            }
            configuration->port = (uint16_t)port;
            break;
        }
        case 'p':
            if (optarg[0] == '\0') {
                return options_client_erreur;
            }
            configuration->mot_de_passe = optarg;
            break;
        case 'f':
            if (optarg[0] == '\0') {
                return options_client_erreur;
            }
            options->chemin_source = optarg;
            break;
        case 'u':
            if (definir_action(options, &action_fournie, action_envoyer, transfert_brut) != 0) {
                return options_client_erreur;
            }
            break;
        case 'z':
            if (definir_action(options, &action_fournie, action_envoyer, transfert_compresse) != 0) {
                return options_client_erreur;
            }
            break;
        case 'd':
            if (definir_action(options, &action_fournie, action_telecharger, transfert_brut) != 0) {
                return options_client_erreur;
            }
            break;
        case 'r':
            if (definir_action(options, &action_fournie, action_supprimer, transfert_brut) != 0) {
                return options_client_erreur;
            }
            break;
        case 'i':
            if (definir_action(options, &action_fournie, action_interactif, transfert_brut) != 0) {
                return options_client_erreur;
            }
            break;
        default:
            return options_client_erreur;
        }
    }

    if (!action_fournie) {
        options->action = action_interactif;
    }
    if (options->action == action_telecharger ||
        options->action == action_supprimer) {
        options->chemins_distants = (const char *const *)&argv[optind];
        options->nombre_chemins_distants = (size_t)(argc - optind);
    } else if (optind != argc) {
        return options_client_erreur;
    }
    if (options->action == action_envoyer &&
        (options->chemin_source == NULL ||
         options->chemin_source[0] == '\0')) {
        return options_client_erreur;
    }
    if (options->action == action_telecharger &&
        (options->chemin_source == NULL ||
         options->chemin_source[0] == '\0' ||
         options->nombre_chemins_distants == 0)) {
        return options_client_erreur;
    }
    if (options->action == action_supprimer &&
        options->nombre_chemins_distants == 0) {
        return options_client_erreur;
    }
    return options_client_ok;
}
