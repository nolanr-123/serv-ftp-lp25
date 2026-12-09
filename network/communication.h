#ifndef COMMUN_COMMUNICATION_H
#define COMMUN_COMMUNICATION_H

#include <stddef.h>
#include <stdint.h>

#define MAX_SIZE 1024

typedef struct {
    uint16_t size;
    uint8_t data[MAX_SIZE];
} paquet;

int communication_connecter_tcp(const char *hote, uint16_t port);
int communication_ecouter_tcp(uint16_t port, int backlog);
int communication_accepter_tcp(int socket_serveur);
void communication_fermer_socket(int socket);
int communication_envoyer_tout(int socket, const void *donnees, size_t taille);
int communication_recevoir_tout(int socket, void *donnees, size_t taille);
int communication_envoyer_paquet(int socket, const paquet *message);
int communication_recevoir_paquet(int socket, paquet *message);

#endif
