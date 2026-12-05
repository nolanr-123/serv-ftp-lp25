#ifndef SERVER_AUTHENTIFICATION_H
#define SERVER_AUTHENTIFICATION_H

#include <stdbool.h>

/** Lit le premier message du client et compare son contenu au mot de passe attendu. */
bool authentification_verifier(int socket_client,
                               const char *mot_de_passe_attendu);

#endif
