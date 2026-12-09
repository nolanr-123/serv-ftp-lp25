#ifndef CLIENT_CLIENT_H
#define CLIENT_CLIENT_H


#include "../transfer/transfer.h"

#include <stddef.h>
#include <stdint.h>

#define CLIENT_PORT_PAR_DEFAUT 2121

typedef struct {
    const char *hote;
    uint16_t port;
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
    action_client action;
    const char *chemin_source;
    const char *const *chemins_distants;
    size_t nombre_chemins_distants;
    mode_compression mode_compression;
} client_options;

typedef enum {
    options_client_ok,
    options_client_aide,
    options_client_erreur
} resultat_options_client;

resultat_options_client client_lire_options(
    int argc,
    char *argv[],
    configuration_client *configuration,
    client_options *options);



int client_lancer(const configuration_client *configuration, const client_options *options);



int client_interface_ncurses(int socket_serveur);
void client_afficher_aide(const char *nom_programme);

#endif
