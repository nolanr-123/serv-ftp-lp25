#include "server.h"

#include <stdio.h>

/* Point d'entree du serveur : analyse les options puis demarre l'ecoute TCP. */
int main(int argc, char *argv[])
{
    configuration_serveur configuration;
    resultat_options_serveur resultat;

    resultat = serveur_lire_options(argc, argv, &configuration);
    if (resultat == options_serveur_aide) {
        serveur_afficher_aide(argv[0]);
        return 0;
    }
    if (resultat != options_serveur_ok) {
        serveur_afficher_aide(argv[0]);
        return 2;
    }
    if (serveur_lancer(&configuration) != 0) {
        fprintf(stderr, "Impossible de demarrer ou maintenir le serveur\n");
        return 1;
    }
    return 0;
}
