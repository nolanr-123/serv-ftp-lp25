#include "server.h"

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    configuration_serveur configuration;
    resultat_options_serveur resultat =
        serveur_lire_options(argc, argv, &configuration);

    if (resultat == options_serveur_aide) {
        serveur_afficher_aide(argv[0]);
        return EXIT_SUCCESS;
    }
    if (resultat != options_serveur_ok) {
        fprintf(stderr, "Options du serveur invalides.\n");
        serveur_afficher_aide(argv[0]);
        return EXIT_FAILURE;
    }

    if (serveur_lancer(&configuration) != 0) {
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
