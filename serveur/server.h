#ifndef SERVER_SERVER_H
#define SERVER_SERVER_H

#include <stdint.h>

#define SERVER_PORT_PAR_DEFAUT 2121

/* Mode de fonctionnement du serveur FTP. */

typedef enum {
    /* Accepte une seule connexion client avant de refermer le serveur. */
    serveur_connexion_unique = 0,
    /* Cree un thread distinct pour chaque connexion acceptee. */
    serveur_connexions_multiples = 1
} mode_connexions;

/* Structure de configuration du serveur FTP. */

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

/* Resultat de l'analyse des options de la ligne de commande. */

typedef enum {
    options_serveur_ok,
    options_serveur_aide,
    options_serveur_erreur
} resultat_options_serveur;


/* Analyse les options de la ligne de commande et remplit la structure de configuration. */
resultat_options_serveur serveur_lire_options( int argc, char *argv[], configuration_serveur *configuration);

/* Affiche l'aide sur la ligne de commande. */
void serveur_afficher_aide(const char *nom_programme);

/* Lance le serveur FTP avec la configuration specifiee. */
int serveur_lancer(const configuration_serveur *configuration); //PAS IMPLEMENTE

/* Traite les commandes d'un client connecte. */
int serveur_traiter_client(int socket_client, const configuration_serveur *configuration); //PAS IMPLEMENTE

#endif