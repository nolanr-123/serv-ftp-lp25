#include "protocole.h"

#include "tcp.h"

#include <arpa/inet.h>
#include <stdlib.h>

/* Encode puis envoie l'entete type/taille et le contenu du message. */
int protocole_envoyer(int socket_fd, type_message type,
                      const void *donnees, uint32_t taille_donnees)
{
    uint32_t entete[2];

    if (taille_donnees > PROTOCOLE_TAILLE_MAX_MESSAGE ||
        (taille_donnees > 0 && donnees == NULL)) {
        return -1;
    }

    entete[0] = htonl((uint32_t)type);
    entete[1] = htonl(taille_donnees);
    if (reseau_envoyer_tout(socket_fd, entete, sizeof(entete)) != 0) {
        return -1;
    }
    if (taille_donnees > 0 &&
        reseau_envoyer_tout(socket_fd, donnees, taille_donnees) != 0) {
        return -1;
    }
    return 0;
}

/* Lit l'entete, valide la taille, puis alloue et recoit le contenu. */
int protocole_recevoir(int socket_fd, message_protocole *message)
{
    uint32_t entete[2];
    uint32_t taille;

    if (message == NULL) {
        return -1;
    }
    message->donnees = NULL;
    message->taille_donnees = 0;

    if (reseau_recevoir_tout(socket_fd, entete, sizeof(entete)) != 0) {
        return -1;
    }
    taille = ntohl(entete[1]);
    if (taille > PROTOCOLE_TAILLE_MAX_MESSAGE) {
        return -1;
    }

    message->type = (type_message)ntohl(entete[0]);
    message->taille_donnees = taille;
    if (taille == 0) {
        return 0;
    }

    message->donnees = malloc(taille);
    if (message->donnees == NULL ||
        reseau_recevoir_tout(socket_fd, message->donnees, taille) != 0) {
        free(message->donnees);
        message->donnees = NULL;
        message->taille_donnees = 0;
        return -1;
    }
    return 0;
}

/* Libere le contenu recu et remet le message a son etat vide. */
void protocole_liberer(message_protocole *message)
{
    if (message != NULL) {
        free(message->donnees);
        message->donnees = NULL;
        message->taille_donnees = 0;
    }
}
