#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include <stdint.h>
#include <arpa/inet.h>

#include "communication.h"


int envoyer_tout(int sock,uint8_t *buf,size_t n) {
    const uint8_t *p = buf;
    int nb_env = 0;
    while (n) {
        ssize_t r = send(sock, p, n, 0);
        if (r <= 0) return -1;
        nb_env += r;
        p += r; 
        n -= r;
    }
    return nb_env;
}

int envoyer_paquet(int sock, paquet *packet){
    if (packet == NULL || packet->size > MAX_SIZE_PAQUET) {
        return -1;
    }

    uint16_t size_packet = htons(packet->size);
    if (envoyer_tout(sock, (uint8_t *)&size_packet, 2) < 0) {
        return -1;
    }
    if (packet->size > 0 &&
        envoyer_tout(sock, packet->data, packet->size) < 0) {
        return -1;
    }
    return 0;
}


int recevoir_tout(int sock,uint8_t *buffer,size_t n) {
    uint8_t *p = buffer;
    int nb_recu = 0;
    while (n > 0) {
        ssize_t r = recv(sock, p, n, 0); //ssize_t vaut -1,0,>0
        if (r <= 0) return -1;
        nb_recu += r;
        p += r;
        n -= r;
    }
    return nb_recu;
}


int recevoir_paquet(int sock,paquet *packet){
    uint16_t size_packet;
    if (packet == NULL ||
        recevoir_tout(sock, (uint8_t *)&size_packet, 2) < 0) {
        return -1;
    }
    packet->size = ntohs(size_packet); //ntohs permet de convertir un uint16 réseau en uint16 lisible sur la machine
    if (packet->size > MAX_SIZE_PAQUET) {
        return -1;
    }
    if (packet->size > 0 &&
        recevoir_tout(sock, packet->data, packet->size) < 0) {
        return -1;
    }
    return 0;
}
int connecter_tcp(const char *hote, uint16_t port) {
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

int ecouter_tcp(uint16_t port, int backlog) {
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
    adresse.sin_addr.s_addr = htonl(INADDR_ANY);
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

int accepter_tcp(int socket_serveur) {
    return accept(socket_serveur, NULL, NULL);
}

void fermer_socket(int socket) {
    if (socket >= 0) {
        close(socket);
    }
}