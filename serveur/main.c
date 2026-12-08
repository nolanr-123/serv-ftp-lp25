#include "server.h"

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    configuration_serveur config;
    resultat_options_serveur res =
        serveur_lire_options(argc, argv, &config);

    if (res == options_serveur_aide) {
        serveur_afficher_aide(argv[0]);
        return EXIT_SUCCESS;
    }
    if (res == options_serveur_erreur) {
        fprintf(stderr, "Erreur dans les options de la ligne de commande.\n");
        serveur_afficher_aide(argv[0]);
        return EXIT_FAILURE;
    }

    /* La boucle d'ecoute et le traitement des clients ne sont pas implementes. */
    (void)config;
    fprintf(stderr, "Le serveur est compile, mais le service FTP n'est pas encore implemente.\n");
    return EXIT_FAILURE;
}