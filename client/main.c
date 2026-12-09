#include "client.h"

#include <stdio.h>

int main(int argc, char *argv[]) {
    configuration_client configuration;
    client_options options;
    resultat_options_client resultat =
        client_lire_options(argc, argv, &configuration, &options);

    if (resultat == options_client_aide) {
        client_afficher_aide(argv[0]);
        return 0;
    }
    if (resultat != options_client_ok) {
        fprintf(stderr, "Options client invalides.\n");
        client_afficher_aide(argv[0]);
        return 1;
    }

    if (client_lancer(&configuration, &options) != 0) {
        return 1;
    }
    return 0;
}
