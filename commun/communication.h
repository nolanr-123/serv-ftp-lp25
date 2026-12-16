#ifndef COMMUN_COMMUNICATION_H
#define COMMUN_COMMUNICATION_H

#include <sys/socket.h>
#include <stdint.h>
#include <arpa/inet.h>
#include <stddef.h>

#define MAX_SIZE_PAQUET 1024

//Pas utilisé pour l'instant

typedef struct{
    uint16_t size;
    uint8_t data[MAX_SIZE_PAQUET];
}paquet;
//cest les fraction de fichiers 

int envoyer_tout(int sock, uint8_t *buf, size_t n);
/* Les fonctions paquet renvoient 0 en cas de succes et -1 en cas d'erreur. */
int envoyer_paquet(int sock, paquet *packet);
int recevoir_tout(int sock, uint8_t *buffer, size_t n);
int recevoir_paquet(int sock, paquet *packet);
int connecter_tcp(const char *hote, uint16_t port);
int ecouter_tcp(uint16_t port, int backlog);
int accepter_tcp(int socket_serveur);
void fermer_socket(int socket);


#endif