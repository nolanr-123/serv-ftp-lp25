#include "communication.h"

#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int communication_connecter_tcp(const char *hote, uint16_t port) {
    struct addrinfo indications = {0};
    struct addrinfo *adresses;
    struct addrinfo *adresse;
    char service[6];
    int socket_client = -1;
    int derniere_erreur = ECONNREFUSED;

    if (hote == NULL || hote[0] == '\0' || port == 0) {
        errno = EINVAL;
        return -1;
    }

    indications.ai_family = AF_UNSPEC;
    indications.ai_socktype = SOCK_STREAM;
    snprintf(service, sizeof(service), "%u", (unsigned)port);

    if (getaddrinfo(hote, service, &indications, &adresses) != 0) {
        errno = EHOSTUNREACH;
        return -1;
    }

    for (adresse = adresses; adresse != NULL; adresse = adresse->ai_next) {
        int socket_temporaire = socket(
            adresse->ai_family,
            adresse->ai_socktype,
            adresse->ai_protocol);

        if (socket_temporaire < 0) {
            derniere_erreur = errno;
            continue;
        }

        if (connect(socket_temporaire, adresse->ai_addr,
                    adresse->ai_addrlen) == 0) {
            socket_client = socket_temporaire;
            break;
        }

        derniere_erreur = errno;
        close(socket_temporaire);
    }

    freeaddrinfo(adresses);
    if (socket_client < 0) {
        errno = derniere_erreur;
    }
    return socket_client;
}

int communication_ecouter_tcp(uint16_t port, int backlog) {
    struct sockaddr_in adresse = {0};
    int socket_serveur;
    int reutiliser = 1;

    if (port == 0 || backlog < 1) {
        errno = EINVAL;
        return -1;
    }

    socket_serveur = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_serveur < 0) {
        return -1;
    }

    if (setsockopt(socket_serveur, SOL_SOCKET, SO_REUSEADDR,
                   &reutiliser, sizeof(reutiliser)) < 0) {
        int erreur = errno;
        close(socket_serveur);
        errno = erreur;
        return -1;
    }

    adresse.sin_family = AF_INET;
    adresse.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    adresse.sin_port = htons(port);

    if (bind(socket_serveur, (struct sockaddr *)&adresse,
             sizeof(adresse)) < 0) {
        int erreur = errno;
        close(socket_serveur);
        errno = erreur;
        return -1;
    }

    if (listen(socket_serveur, backlog) < 0) {
        int erreur = errno;
        close(socket_serveur);
        errno = erreur;
        return -1;
    }

    return socket_serveur;
}

int communication_accepter_tcp(int socket_serveur) {
    return accept(socket_serveur, NULL, NULL);
}

void communication_fermer_socket(int socket) {
    if (socket >= 0) {
        close(socket);
    }
}

int communication_envoyer_tout(int socket, const void *donnees, size_t taille) {
    const uint8_t *buffer = donnees;
    size_t envoyes = 0;

    if (socket < 0 || (donnees == NULL && taille > 0)) {
        errno = EINVAL;
        return -1;
    }

    while (envoyes < taille) {
        ssize_t resultat = send(socket, buffer + envoyes, taille - envoyes,
                                MSG_NOSIGNAL);

        if (resultat < 0 && errno == EINTR) {
            continue;
        }
        if (resultat <= 0) {
            return -1;
        }
        envoyes += (size_t)resultat;
    }

    return 0;
}

int communication_recevoir_tout(int socket, void *donnees, size_t taille) {
    uint8_t *buffer = donnees;
    size_t recus = 0;

    if (socket < 0 || (donnees == NULL && taille > 0)) {
        errno = EINVAL;
        return -1;
    }

    while (recus < taille) {
        ssize_t resultat = recv(socket, buffer + recus, taille - recus, 0);

        if (resultat < 0 && errno == EINTR) {
            continue;
        }
        if (resultat <= 0) {
            return -1;
        }
        recus += (size_t)resultat;
    }

    return 0;
}

int communication_envoyer_paquet(int socket, const paquet *message) {
    uint16_t taille_reseau;

    if (message == NULL || message->size > MAX_SIZE) {
        errno = EINVAL;
        return -1;
    }

    taille_reseau = htons(message->size);
    if (communication_envoyer_tout(socket, &taille_reseau,
                                   sizeof(taille_reseau)) != 0) {
        return -1;
    }

    return communication_envoyer_tout(socket, message->data, message->size);
}

int communication_recevoir_paquet(int socket, paquet *message) {
    uint16_t taille_reseau;

    if (message == NULL) {
        errno = EINVAL;
        return -1;
    }

    if (communication_recevoir_tout(socket, &taille_reseau,
                                    sizeof(taille_reseau)) != 0) {
        return -1;
    }

    message->size = ntohs(taille_reseau);
    if (message->size > MAX_SIZE) {
        errno = EMSGSIZE;
        return -1;
    }

    return communication_recevoir_tout(socket, message->data, message->size);
}
