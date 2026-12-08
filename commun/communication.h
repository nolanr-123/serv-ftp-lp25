#ifndef communication.h
#include <sys/socket.h>
#include <stdint.h>
#include <arpa/inet.h>

#define MAX_SIZE 1024

//Pas utilisé pour l'instant

typedef struct{
    uint16_t size;
    uint8_t data[MAX_SIZE];
}paquet;
//cest les fraction de fichiers 

static int send_all(int sock,uint8_t *buf,size_t n) {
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

static send_paquet(int sock, paquet *packet){
    uint16_t size_packet = htons(packet->size);
    if(send_all(sock,(uint8_t*)&size_packet,2) < 0){return -1;}
    if(packet->size > 0){
        int nb_env = send_all(sock,packet->data,packet->size);
        return nb_env;
    }else{
        return 0;
    }
}


static int recv_all(int sock,uint8_t *buffer,size_t n) {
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


static int recv_paquet(int sock,paquet *packet){
    uint16_t size_packet;
    if(recv_all(sock,(uint8_t*)&size_packet,2)<0){return -1;};
    packet->size = ntohs(size_packet); //ntohs permet de convertir un uint16 réseau en uint16 lisible sur la machine
    if((packet->size)> MAX_SIZE){return -1;}
    int nb_recu = recv_all(sock,packet->data,size_packet);
    return nb_recu;
}

#endif