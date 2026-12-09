#include "server.h"
#include "../commun/opt.h"
#include "../network/communication.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define REPONSE_OK 0
#define REPONSE_ERREUR 1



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


