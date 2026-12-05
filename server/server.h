#ifndef SERVER_SERVER_H
#define SERVER_SERVER_H

#include <stdint.h>

#define SERVER_PORT_PAR_DEFAUT 2121

typedef enum {
    /* Accepte une seule connexion client avant de refermer le serveur. */
    serveur_connexion_unique = 0,
    /* Cree un thread distinct pour chaque connexion acceptee. */
    serveur_connexions_multiples = 1
} mode_connexions;

typedef struct {
    /* Port TCP sur lequel ecouter. */
    uint16_t port;
    /* Racine locale que les commandes du protocole peuvent consulter. */
    const char *repertoire_racine;
    /* Secret exige lors de l'authentification du client. */
    const char *mot_de_passe;
    /* Politique de concurrence des connexions clientes. */
    mode_connexions mode;
} configuration_serveur;

typedef enum {
    options_serveur_ok,
    options_serveur_aide,
    options_serveur_erreur
} resultat_options_serveur;

/** Analyse les options CLI; les chaines de configuration pointent dans `argv`. */
resultat_options_serveur serveur_lire_options(
    int argc, char *argv[],
    configuration_serveur *configuration);
void serveur_afficher_aide(const char *nom_programme);
/** Ecoute les connexions et sert le contenu de la racine configuree. */
int serveur_lancer(const configuration_serveur *configuration);
/** Authentifie et traite les requetes d'un client sur sa socket. */
int serveur_traiter_client(int socket_client,
                           const configuration_serveur *configuration);

#endif
