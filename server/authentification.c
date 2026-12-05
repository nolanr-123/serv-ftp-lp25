#include "authentification.h"

#include "../network/protocole.h"

#include <string.h>

/* Recoit le premier message client et le compare au mot de passe configure. */
bool authentification_verifier(int socket_client,
                               const char *mot_de_passe_attendu)
{
    message_protocole message;
    bool valide = false;

    if (mot_de_passe_attendu == NULL ||
        protocole_recevoir(socket_client, &message) != 0) {
        return false;
    }
    if (message.type == message_authentification &&
        message.taille_donnees == strlen(mot_de_passe_attendu) &&
        memcmp(message.donnees, mot_de_passe_attendu,
               message.taille_donnees) == 0) {
        valide = true;
    }
    protocole_liberer(&message);
    return valide;
}
