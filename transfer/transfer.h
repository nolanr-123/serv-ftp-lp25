#ifndef TRANSFER_TRANSFER_H
#define TRANSFER_TRANSFER_H

#include <stdint.h>

typedef enum {
    transfert_brut,
    transfert_compresse
} mode_compression;

typedef void (*rappel_progression)(uint64_t octets_transferees,
                                  uint64_t taille_totale,
                                  void *contexte);

/**
 * Envoie un fichier ou un repertoire recursivement.
 *
 * Le mode compresse les donnees de chaque fichier avec zlib; les compteurs
 * de progression representent les octets non compresses.
 *
 * @return 0 en cas de succes, -1 si une entree ou le transfert echoue.
 */
int transfert_envoyer(int socket_fd, const char *chemin,
                      mode_compression mode, rappel_progression progression,
                      void *contexte);

/**
 * Recoit un transfert dans `destination`, qui peut etre un fichier ou un dossier.
 *
 * @return 0 en cas de succes, -1 si le protocole ou l'ecriture echoue.
 */
int transfert_recevoir(int socket_fd, const char *destination,
                       rappel_progression progression, void *contexte);

#endif
