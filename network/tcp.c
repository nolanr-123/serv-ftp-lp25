#include "tcp.h"

#include <errno.h>
#include <netdb.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

/* Resout l'adresse et cree une socket TCP en ecoute. */
int reseau_creer_serveur(const char *adresse, uint16_t port, int backlog)
{
    struct addrinfo hints;
    struct addrinfo *resultats = NULL;
    struct addrinfo *adresse_courante;
    char service[6];
    int socket_serveur = -1;

    snprintf(service, sizeof(service), "%u", (unsigned int)port);
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    if (getaddrinfo(adresse, service, &hints, &resultats) != 0) {
        return -1;
    }

    for (adresse_courante=resultats;
         adresse_courante!=NULL;
         adresse_courante=adresse_courante->ai_next) {
        int actif = 1;

        socket_serveur = socket(adresse_courante->ai_family,
                                adresse_courante->ai_socktype,
                                adresse_courante->ai_protocol);
        if (socket_serveur == -1) {
            continue;
        }

        (void)setsockopt(socket_serveur, SOL_SOCKET, SO_REUSEADDR,
                         &actif, sizeof(actif));
        if (bind(socket_serveur, adresse_courante->ai_addr,
                 adresse_courante->ai_addrlen) == 0 &&
            listen(socket_serveur, backlog) == 0) {
            break;
        }

        close(socket_serveur);
        socket_serveur = -1;
    }

    freeaddrinfo(resultats);
    return socket_serveur;
}

/* Accepte une connexion entrante et retente si accept est interrompu. */
int reseau_accepter(int socket_serveur)
{
    int socket_client;

    do {
        socket_client = accept(socket_serveur, NULL, NULL);
    } while (socket_client == -1 && errno == EINTR);

    return socket_client;
}

/* Resout l'hote et essaie les adresses obtenues jusqu'a connexion reussie. */
int reseau_connecter(const char *hote, uint16_t port)
{
    struct addrinfo hints;
    struct addrinfo *resultats = NULL;
    struct addrinfo *adresse_courante;
    char service[6];
    int socket_client = -1;

    if (hote == NULL || hote[0] == '\0') {
        return -1;
    }

    snprintf(service, sizeof(service), "%u", (unsigned int)port);
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    if (getaddrinfo(hote, service, &hints, &resultats) != 0) {
        return -1;
    }

    for (adresse_courante=resultats;
         adresse_courante!=NULL;
         adresse_courante=adresse_courante->ai_next) {
        socket_client = socket(adresse_courante->ai_family,
                               adresse_courante->ai_socktype,
                               adresse_courante->ai_protocol);
        if (socket_client == -1) {
            continue;
        }
        if (connect(socket_client, adresse_courante->ai_addr,
                    adresse_courante->ai_addrlen) == 0) {
            break;
        }
        close(socket_client);
        socket_client = -1;
    }

    freeaddrinfo(resultats);
    return socket_client;
}

/* Envoie tous les octets demandes, meme si send ne transmet qu'une partie. */
int reseau_envoyer_tout(int socket_fd, const void *donnees, size_t taille)
{
    const unsigned char *curseur = donnees;

    while (taille > 0) {
        ssize_t envoyes = send(socket_fd, curseur, taille, MSG_NOSIGNAL);
        if (envoyes < 0 && errno == EINTR) {
            continue;
        }
        if (envoyes <= 0) {
            return -1;
        }
        curseur += (size_t)envoyes;
        taille -= (size_t)envoyes;
    }
    return 0;
}

/* Recoit exactement la taille demandee, meme si recv retourne partiellement. */
int reseau_recevoir_tout(int socket_fd, void *donnees, size_t taille)
{
    unsigned char *curseur = donnees;

    while (taille > 0) {
        ssize_t recus = recv(socket_fd, curseur, taille, 0);
        if (recus < 0 && errno == EINTR) {
            continue;
        }
        if (recus <= 0) {
            return -1;
        }
        curseur += (size_t)recus;
        taille -= (size_t)recus;
    }
    return 0;
}

/* Ferme un descripteur reseau valide et ignore les descripteurs negatifs. */
void reseau_fermer(int socket_fd)
{
    if (socket_fd >= 0) {
        close(socket_fd);
    }
}
