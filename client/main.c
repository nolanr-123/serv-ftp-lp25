#include <stdio.h>
#include <stdlib.h>
#include "client.h"

int main(int argc, char *argv[]) {
    configuration_client configuration;
    options_client options;
    resultat_options_client resultat;

    resultat = client_lire_options(argc, argv, &configuration, &options);
    if (resultat == options_client_aide) {
        client_afficher_aide(argv[0]);
        return EXIT_SUCCESS;
    }
    if (resultat != options_client_ok) {
        fprintf(stderr, "Options client invalides.\n");
        client_afficher_aide(argv[0]);
        return EXIT_FAILURE;
    }

    /* Connexion, interface interactive et transferts non implementes. */
    (void)configuration;
    (void)options;
    fprintf(stderr, "Le client est compile, mais ses fonctions de transfert "
                    "ne sont pas encore implementees.\n");
    return EXIT_FAILURE;
}