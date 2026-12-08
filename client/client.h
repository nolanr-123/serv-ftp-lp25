#ifndef CLIENT_CLIENT_H
#define CLIENT_CLIENT_H


#include "../transfer/transfer.h"

#include <stddef.h>
#include <stdint.h>

#define CLIENT_PORT_PAR_DEFAUT 2121


/* Structure de configuration du client FTP. */
typedef struct {
    /* Adresse ou nom DNS du serveur. */
    const char *hote;
    /* Port TCP du serveur. */
    uint16_t port;
    /* Mot de passe partage envoye au serveur juste apres la connexion TCP. */
    const char *mot_de_passe;
} configuration_client;

/* Resultat de l'analyse des options de la ligne de commande. */
typedef enum {
    action_interactif,
    action_envoyer,
    action_envoyer_compresse,
    action_telecharger,
    action_lister,
    action_supprimer,
    action_quitter
} action_client;


typedef struct {
    /* Action a executer, selectionnee par la ou le menu interactif. */
    action_client action;
    /* Source locale ou destination locale, selon l'action choisie. */
    const char *chemin_source;
    /* Chemins distants a telecharger ou supprimer. */
    const char *const *chemins_distants;
    /* Nombre d'elements du tableau chemins_distants. */
    size_t nombre_chemins_distants;
    /* Mode brut ou compresse pour l'envoi. */
    mode_compression mode_compression; // def dans transfert.h
} options_client;

/* Resultat de l'analyse des options de la ligne de commande. */
typedef enum {
    options_client_ok,
    options_client_aide,
    options_client_erreur
} resultat_options_client;



/* Analyse les options de la ligne de commande et remplit la structure de configuration. */
resultat_options_client client_lire_options(int argc, char *argv[], configuration_client *configuration, options_client *options);

/* Affiche l'aide sur la ligne de commande. */
void client_afficher_aide(const char *nom_programme);

/* Lance le client FTP avec la configuration et les options specifiees. */
int client_executer(int socket_serveur, const options_client *options);


#endif
