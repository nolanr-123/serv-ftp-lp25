#include "server.h"

#include <getopt.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>


/* Affiche l'aide sur la ligne de commande. */
void serveur_afficher_aide(const char *nom_programme) {
    printf("Usage: %s -p MOT_DE_PASSE [-r RACINE] [-P PORT] [-m]\n"
           "  -h, --help       Affiche cette aide\n"
           "  -P, --port       Port TCP (defaut: %u)\n"
           "  -p, --password   Mot de passe exige\n"
           "  -r, --root       Repertoire racine servi (defaut: ./ftp_root)\n"
           "  -m, --multi      Accepte plusieurs clients simultanement\n",
           nom_programme, SERVER_PORT_PAR_DEFAUT);
}


/* Analyse les options de la ligne de commande et remplit la structure de configuration. */
resultat_options_serveur serveur_lire_options(int argc, char *argv[], configuration_serveur *configuration) {
    static const struct option options[] = {
        {"help", no_argument, NULL, 'h'},
        {"port", required_argument, NULL, 'P'},
        {"password", required_argument, NULL, 'p'},
        {"root", required_argument, NULL, 'r'},
        {"multi", no_argument, NULL, 'm'},
        {NULL, 0, NULL, 0}
    };
    bool mot_de_passe_fourni = false;
    int option;

    if (configuration == NULL) {
        return options_serveur_erreur;
    }
    configuration->port = SERVER_PORT_PAR_DEFAUT;
    configuration->repertoire_racine = "ftp_root";
    configuration->mot_de_passe = NULL;
    configuration->mode = serveur_connexion_unique;

    optind = 1;
    while ((option = getopt_long(argc, argv, "hP:p:r:m", options, NULL)) != -1) {
        switch (option) {
        case 'h':
            return options_serveur_aide;
        case 'P':
        {
            char *fin;
            unsigned long port;

            errno = 0;
            port = strtoul(optarg, &fin, 10);
            if (errno != 0 || optarg[0] == '\0' || *fin != '\0' ||
                port == 0 || port > UINT16_MAX) {
                return options_serveur_erreur;
            }
            configuration->port = (uint16_t)port;
            break;
        }
        case 'p':
            configuration->mot_de_passe = optarg;
            mot_de_passe_fourni = true;
            break;
        case 'r':
            configuration->repertoire_racine = optarg;
            break;
        case 'm':
            configuration->mode = serveur_connexions_multiples;
            break;
        default:
            return options_serveur_erreur;
        }
    }

    if (optind != argc || !mot_de_passe_fourni) {
        return options_serveur_erreur;
    }
    return options_serveur_ok;
}



