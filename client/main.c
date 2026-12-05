#include "client.h"

#include <stdio.h>

/* Point d'entree du client : configure, connecte puis execute l'action choisie. */
int main(int argc, char *argv[])
{
    configuration_client configuration;
    options_client options;
    resultat_options_client resultat;
    char mot_de_passe[256];
    int socket_serveur;
    int code_retour;

    resultat = client_lire_options(argc, argv, &configuration, &options);
    if (resultat == options_client_aide) {
        client_afficher_aide(argv[0]);
        return 0;
    }
    if (resultat != options_client_ok) {
        client_afficher_aide(argv[0]);
        return 2;
    }
    if (configuration.mot_de_passe == NULL) {
        if (client_demander_mot_de_passe(mot_de_passe,
                                         sizeof(mot_de_passe)) != 0) {
            fprintf(stderr, "Mot de passe invalide ou non disponible\n");
            return 2;
        }
        configuration.mot_de_passe = mot_de_passe;
    }

    socket_serveur = client_connecter(&configuration);
    if (socket_serveur < 0) {
        fprintf(stderr, "Connexion au serveur impossible\n");
        return 1;
    }
    code_retour = client_executer(socket_serveur, &options);
    client_deconnecter(socket_serveur);
    return code_retour == 0 ? 0 : 1;
}
