#ifndef SERVER_SERVER_H
#define SERVER_SERVER_H

#include "../commun/action.h"

#include <stdint.h>

#define SERVER_PORT_PAR_DEFAUT 2121


typedef enum {
    serveur_connexion_unique,
    serveur_connexions_multiples
} mode_connexions;



typedef struct {
    uint16_t port;
    const char *mot_de_passe;
    const char *repertoire_racine;
    mode_connexions mode;
} configuration_serveur;



typedef enum {
    options_serveur_ok,
    options_serveur_aide,
    options_serveur_erreur
} resultat_options_serveur;



resultat_options_serveur serveur_lire_options(int argc, char *argv[], configuration_serveur *configuration);

int serveur_lancer(const configuration_serveur *configuration);
int serveur_authentifier_client(int socket_client, const char *mot_de_passe);
int serveur_traiter_client(int socket_client, const configuration_serveur *configuration);
int serveur_traiter_requete(int socket_client, const paquet_action *requete, const configuration_serveur *configuration);

void serveur_afficher_aide(const char *nom_programme);

#endif