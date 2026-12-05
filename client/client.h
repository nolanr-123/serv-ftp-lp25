#ifndef CLIENT_CLIENT_H
#define CLIENT_CLIENT_H

#include "../transfer/transfer.h"

#include <stddef.h>
#include <stdint.h>

#define CLIENT_PORT_PAR_DEFAUT 2121

typedef struct {
    /* Adresse ou nom DNS du serveur. */
    const char *hote;
    /* Port TCP du serveur. */
    uint16_t port;
    /* Mot de passe partage envoye au serveur juste apres la connexion TCP. */
    const char *mot_de_passe;
} configuration_client;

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
    /* Action a executer, selectionnee par la CLI ou le menu interactif. */
    action_client action;
    /* Source locale ou destination locale, selon l'action choisie. */
    const char *chemin_source;
    /* Chemins distants a telecharger ou supprimer. */
    const char *const *chemins_distants;
    /* Nombre d'elements du tableau chemins_distants. */
    size_t nombre_chemins_distants;
    /* Mode brut ou compresse pour l'envoi. */
    mode_compression mode_compression;
} options_client;

typedef enum {
    options_client_ok,
    options_client_aide,
    options_client_erreur
} resultat_options_client;

/** Analyse les options CLI; les chaines pointent dans `argv`. */
resultat_options_client client_lire_options(
    int argc, char *argv[],
    configuration_client *configuration,
    options_client *options);
/** Affiche l'aide des options et actions du client. */
void client_afficher_aide(const char *nom_programme);
/** Lit un mot de passe sans l'afficher dans le terminal. */
int client_demander_mot_de_passe(char *buffer, size_t taille);
/** Connecte le client au serveur et authentifie la connexion. */
int client_connecter(const configuration_client *configuration);
/** Execute l'action contenue dans les options, CLI ou interactive. */
int client_executer(int socket_serveur, const options_client *options);
/** Ferme la connexion client. */
void client_deconnecter(int socket_serveur);

#endif
