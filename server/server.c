#include "server.h"

#include "authentification.h"
#include "droits.h"
#include "fichiers.h"

#include "../network/protocole.h"
#include "../network/tcp.h"
#include "../transfer/transfer.h"

#include <getopt.h>
#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define SERVEUR_TAILLE_CHEMIN 4096

typedef struct {
    /* Socket unique alloue au thread client. */
    int socket_client;
    /* Copie locale de la configuration pour une utilisation thread-safe. */
    configuration_serveur configuration;
} arguments_client;

/* Encadre une reponse avec un indicateur de succes puis l'envoie au client. */
static int envoyer_reponse(int socket_fd, int succes,
                           const void *donnees, size_t taille)
{
    unsigned char *charge;
    int resultat;

    if (taille >= PROTOCOLE_TAILLE_MAX_MESSAGE) {
        return -1;
    }
    charge = malloc(taille + 1);
    if (charge == NULL) {
        return -1;
    }
    charge[0] = succes ? 0 : 1;
    if (taille > 0) {
        memcpy(charge + 1, donnees, taille);
    }
    resultat = protocole_envoyer(socket_fd, message_reponse, charge,
                                 (uint32_t)(taille + 1));
    free(charge);
    return resultat;
}

/* Copie et termine un chemin recu apres validation de sa taille et de son contenu. */
static int lire_chemin(const message_protocole *message, char *chemin,
                       size_t taille)
{
    if (message->taille_donnees == 0 ||
        message->taille_donnees >= taille ||
        memchr(message->donnees, '\0', message->taille_donnees) != NULL) {
        return -1;
    }
    memcpy(chemin, message->donnees, message->taille_donnees);
    chemin[message->taille_donnees] = '\0';
    return 0;
}

/* Construit un chemin existant et confirme qu'il reste dans la racine serveur. */
static int resoudre_chemin(const char *racine, const char *relatif,
                           char *chemin, size_t taille)
{
    int longueur;
    struct stat informations;
    char resolu[SERVEUR_TAILLE_CHEMIN];
    const char *segment;
    const char *curseur;

    if (relatif == NULL || relatif[0] == '\0' ||
        relatif[0] == '/' || strchr(relatif, '\\') != NULL) {
        return -1;
    }
    segment = relatif;
    for (curseur=relatif; ; ++curseur) {
        if (*curseur == '/' || *curseur == '\0') {
            size_t longueur_segment = (size_t)(curseur - segment);
            if (longueur_segment == 2 && segment[0] == '.' &&
                segment[1] == '.') {
                return -1;
            }
            if (*curseur == '\0') {
                break;
            }
            segment = curseur + 1;
        }
    }

    longueur = snprintf(chemin, taille, "%s/%s", racine, relatif);
    if (longueur < 0 || (size_t)longueur >= taille ||
        lstat(chemin, &informations) != 0 ||
        S_ISLNK(informations.st_mode) ||
        !fichiers_est_dans_racine(racine, chemin) ||
        realpath(chemin, resolu) == NULL ||
        strlen(resolu) >= taille) {
        return -1;
    }
    strcpy(chemin, resolu);
    return 0;
}

/* Valide les droits et renvoie la liste des entrees du dossier demande. */
static int traiter_lister(int socket_fd, const char *racine,
                          const message_protocole *requete)
{
    char relatif[SERVEUR_TAILLE_CHEMIN];
    char chemin[SERVEUR_TAILLE_CHEMIN];
    char **elements = NULL;
    size_t nombre = 0;
    size_t taille = 0;
    size_t index;
    unsigned char *charge;
    int resultat;

    if (lire_chemin(requete, relatif, sizeof(relatif)) != 0 ||
        resoudre_chemin(racine, relatif, chemin, sizeof(chemin)) != 0 ||
        !droits_autoriser(chemin, droit_lecture) ||
        fichiers_lister(chemin, &elements, &nombre) != 0) {
        return envoyer_reponse(socket_fd, 0, "Listing impossible",
                               sizeof("Listing impossible") - 1);
    }
    for (index=0; index<nombre; ++index) {
        size_t longueur = strlen(elements[index]) + 1;
        if (taille > PROTOCOLE_TAILLE_MAX_MESSAGE - longueur - 1) {
            fichiers_liberer_liste(elements, nombre);
            return envoyer_reponse(socket_fd, 0, "Listing trop volumineux",
                                   sizeof("Listing trop volumineux") - 1);
        }
        taille += longueur;
    }
    charge = malloc(taille == 0 ? 1 : taille);
    if (charge == NULL) {
        fichiers_liberer_liste(elements, nombre);
        return envoyer_reponse(socket_fd, 0, "Memoire insuffisante",
                               sizeof("Memoire insuffisante") - 1);
    }
    taille = 0;
    for (index=0; index<nombre; ++index) {
        size_t longueur = strlen(elements[index]) + 1;
        memcpy(charge + taille, elements[index], longueur);
        taille += longueur;
    }
    resultat = envoyer_reponse(socket_fd, 1, charge, taille);
    free(charge);
    fichiers_liberer_liste(elements, nombre);
    return resultat;
}

/* Valide l'acces en lecture puis envoie le fichier distant au client. */
static int traiter_telechargement(int socket_fd, const char *racine,
                                  const message_protocole *requete)
{
    char relatif[SERVEUR_TAILLE_CHEMIN];
    char chemin[SERVEUR_TAILLE_CHEMIN];

    if (lire_chemin(requete, relatif, sizeof(relatif)) != 0 ||
        resoudre_chemin(racine, relatif, chemin, sizeof(chemin)) != 0 ||
        !droits_autoriser(chemin, droit_lecture)) {
        return envoyer_reponse(socket_fd, 0, "Element inaccessible",
                               sizeof("Element inaccessible") - 1);
    }
    if (envoyer_reponse(socket_fd, 1, NULL, 0) != 0) {
        return -1;
    }
    return transfert_envoyer(socket_fd, chemin, transfert_brut, NULL, NULL);
}

/* Valide la racine et les droits avant de supprimer l'entree distante. */
static int traiter_suppression(int socket_fd, const char *racine,
                               const message_protocole *requete)
{
    char relatif[SERVEUR_TAILLE_CHEMIN];
    char chemin[SERVEUR_TAILLE_CHEMIN];

    if (lire_chemin(requete, relatif, sizeof(relatif)) != 0 ||
        resoudre_chemin(racine, relatif, chemin, sizeof(chemin)) != 0 ||
        strcmp(chemin, racine) == 0 ||
        !droits_autoriser(chemin, droit_suppression) ||
        fichiers_supprimer(chemin) != 0) {
        return envoyer_reponse(socket_fd, 0, "Suppression refusee",
                               sizeof("Suppression refusee") - 1);
    }
    return envoyer_reponse(socket_fd, 1, "Element supprime",
                           sizeof("Element supprime") - 1);
}

/* Authentifie un client et traite ses commandes jusqu'a la fermeture du socket. */
int serveur_traiter_client(int socket_client,
                           const configuration_serveur *configuration)
{
    message_protocole requete;
    int resultat = 0;

    if (!authentification_verifier(socket_client,
                                   configuration->mot_de_passe)) {
        (void)envoyer_reponse(socket_client, 0, "Mot de passe incorrect",
                              sizeof("Mot de passe incorrect") - 1);
        return -1;
    }
    if (envoyer_reponse(socket_client, 1, "Connexion acceptee",
                        sizeof("Connexion acceptee") - 1) != 0) {
        return -1;
    }

    for (;;) {
        if (protocole_recevoir(socket_client, &requete) != 0) {
            break;
        }
        switch (requete.type) {
        case message_lister:
            resultat = traiter_lister(socket_client,
                                      configuration->repertoire_racine,
                                      &requete);
            break;
        case message_envoyer:
            if (requete.taille_donnees != 0 ||
                !droits_autoriser(configuration->repertoire_racine,
                                  droit_ecriture)) {
                resultat = envoyer_reponse(socket_client, 0, "Envoi refuse",
                                           sizeof("Envoi refuse") - 1);
            } else if (envoyer_reponse(socket_client, 1, NULL, 0) != 0) {
                resultat = -1;
            } else if (transfert_recevoir(
                           socket_client,
                           configuration->repertoire_racine, NULL, NULL) != 0) {
                (void)envoyer_reponse(socket_client, 0,
                                      "Reception du transfert impossible",
                                      sizeof("Reception du transfert impossible") - 1);
                resultat = -1;
            } else {
                resultat = envoyer_reponse(socket_client, 1, NULL, 0);
            }
            break;
        case message_telecharger:
            resultat = traiter_telechargement(socket_client,
                                              configuration->repertoire_racine,
                                              &requete);
            break;
        case message_supprimer:
            resultat = traiter_suppression(socket_client,
                                           configuration->repertoire_racine,
                                           &requete);
            break;
        default:
            resultat = envoyer_reponse(socket_client, 0, "Requete inconnue",
                                       sizeof("Requete inconnue") - 1);
            break;
        }
        protocole_liberer(&requete);
        if (resultat != 0) {
            break;
        }
    }
    return resultat;
}

/* Point d'entree d'un thread dedie a une connexion en mode multi-client. */
static void *traiter_client_thread(void *donnees)
{
    arguments_client *arguments = donnees;
    int socket_client = arguments->socket_client;
    configuration_serveur configuration = arguments->configuration;

    free(arguments);
    (void)serveur_traiter_client(socket_client, &configuration);
    reseau_fermer(socket_client);
    return NULL;
}

/* Prepare la racine et la socket, puis accepte les connexions clientes. */
int serveur_lancer(const configuration_serveur *configuration)
{
    configuration_serveur configuration_locale;
    char racine_reelle[SERVEUR_TAILLE_CHEMIN];
    struct stat informations_racine;
    int socket_serveur;

    if (configuration == NULL || configuration->mot_de_passe == NULL ||
        configuration->mot_de_passe[0] == '\0' ||
        configuration->repertoire_racine == NULL) {
        return -1;
    }
    if (mkdir(configuration->repertoire_racine, 0755) != 0 &&
        errno != EEXIST) {
        return -1;
    }
    if (realpath(configuration->repertoire_racine, racine_reelle) == NULL ||
        stat(racine_reelle, &informations_racine) != 0 ||
        !S_ISDIR(informations_racine.st_mode)) {
        return -1;
    }
    configuration_locale = *configuration;
    configuration_locale.repertoire_racine = strdup(racine_reelle);
    if (configuration_locale.repertoire_racine == NULL) {
        return -1;
    }

    socket_serveur = reseau_creer_serveur(NULL, configuration->port, 16);
    if (socket_serveur < 0) {
        free((void *)configuration_locale.repertoire_racine);
        return -1;
    }
    fprintf(stderr, "Serveur en ecoute sur le port %u\n",
            (unsigned int)configuration->port);

    for (;;) {
        int socket_client = reseau_accepter(socket_serveur);
        if (socket_client < 0) {
            if (errno == EINTR) {
                continue;
            }
            break;
        }
        if (configuration->mode == serveur_connexion_unique) {
            (void)serveur_traiter_client(socket_client, &configuration_locale);
            reseau_fermer(socket_client);
        } else {
            arguments_client *arguments = malloc(sizeof(*arguments));
            pthread_t thread;

            if (arguments == NULL) {
                reseau_fermer(socket_client);
                continue;
            }
            arguments->socket_client = socket_client;
            arguments->configuration = configuration_locale;
            if (pthread_create(&thread, NULL, traiter_client_thread,
                               arguments) != 0) {
                free(arguments);
                reseau_fermer(socket_client);
                continue;
            }
            pthread_detach(thread);
        }
    }

    reseau_fermer(socket_serveur);
    free((void *)configuration_locale.repertoire_racine);
    return -1;
}

/* Affiche les options CLI du serveur et leurs valeurs par defaut. */
void serveur_afficher_aide(const char *nom_programme)
{
    printf("Usage: %s -p MOT_DE_PASSE [-r RACINE] [-P PORT] [-m]\n"
           "  -h, --help       Affiche cette aide\n"
           "  -P, --port       Port TCP (defaut: %u)\n"
           "  -p, --password   Mot de passe exige\n"
           "  -r, --root       Repertoire racine servi (defaut: ./ftp_root)\n"
           "  -m, --multi      Accepte plusieurs clients simultanement\n",
           nom_programme, SERVER_PORT_PAR_DEFAUT);
}

/* Analyse les options CLI et remplit la configuration du serveur. */
resultat_options_serveur serveur_lire_options(
    int argc, char *argv[], configuration_serveur *configuration)
{
    static const struct option options[] = {
        {"help", no_argument, NULL, 'h'},
        {"port", required_argument, NULL, 'P'},
        {"password", required_argument, NULL, 'p'},
        {"root", required_argument, NULL, 'r'},
        {"multi", no_argument, NULL, 'm'},
        {NULL, 0, NULL, 0}
    };
    bool mot_de_passe_fourni = false;
    int option;

    if (configuration == NULL) {
        return options_serveur_erreur;
    }
    configuration->port = SERVER_PORT_PAR_DEFAUT;
    configuration->repertoire_racine = "ftp_root";
    configuration->mot_de_passe = NULL;
    configuration->mode = serveur_connexion_unique;
    optind = 1;
    while ((option = getopt_long(argc, argv, "hP:p:r:m", options, NULL)) != -1) {
        switch (option) {
        case 'h':
            return options_serveur_aide;
        case 'P': {
            char *fin;
            unsigned long port;
            errno = 0;
            port = strtoul(optarg, &fin, 10);
            if (*optarg == '\0' || *fin != '\0' || errno != 0 ||
                port == 0 || port > 65535) {
                return options_serveur_erreur;
            }
            configuration->port = (uint16_t)port;
            break;
        }
        case 'p':
            if (optarg[0] == '\0') {
                return options_serveur_erreur;
            }
            configuration->mot_de_passe = optarg;
            mot_de_passe_fourni = true;
            break;
        case 'r':
            if (optarg[0] == '\0') {
                return options_serveur_erreur;
            }
            configuration->repertoire_racine = optarg;
            break;
        case 'm':
            configuration->mode = serveur_connexions_multiples;
            break;
        default:
            return options_serveur_erreur;
        }
    }
    if (optind != argc || !mot_de_passe_fourni) {
        return options_serveur_erreur;
    }
    return options_serveur_ok;
}
