#ifndef NETWORK_PROTOCOLE_H
#define NETWORK_PROTOCOLE_H

#include <stdint.h>

#define PROTOCOLE_TAILLE_MAX_MESSAGE (1024U * 1024U)

typedef enum {
    message_authentification = 1,
    message_reponse,
    message_lister,
    message_envoyer,
    message_telecharger,
    message_supprimer,
    message_transfert_entree,
    message_transfert_bloc,
    message_transfert_fin_entree,
    message_transfert_termine
} type_message;

typedef struct {
    type_message type;
    uint32_t taille_donnees;
    void *donnees;
} message_protocole;

/**
 * Envoie un message avec son en-tete binaire sur le socket.
 *
 * @return 0 en cas de succes, -1 si l'envoi echoue ou si le message est invalide.
 */
int protocole_envoyer(int socket_fd, type_message type,
                      const void *donnees, uint32_t taille_donnees);

/**
 * Recoit un message et alloue son contenu dans `message->donnees`.
 *
 * Le contenu doit etre libere avec protocole_liberer().
 *
 * @return 0 en cas de succes, -1 si la reception echoue ou si le message est invalide.
 */
int protocole_recevoir(int socket_fd, message_protocole *message);
/** Libere les donnees recues et reinitialise le message. */
void protocole_liberer(message_protocole *message);

#endif
