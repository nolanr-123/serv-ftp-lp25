#ifndef TRANSFER_TRANSFER_H
#define TRANSFER_TRANSFER_H

#include <stddef.h>
#include <stdint.h>

#define TRANSFER_TAILLE_BLOC 1024



typedef enum {
    transfert_brut,
    transfert_compresse
} mode_compression;



typedef void (*transfer_progression_fn)(
    uint64_t octets_transferes,
    uint64_t taille_totale,
    void *contexte);



int transfer_envoyer_chemin(
    int socket,
    const char *chemin_source,
    mode_compression mode,
    transfer_progression_fn progression,
    void *contexte);



int transfer_recevoir_chemin(
    int socket,
    const char *chemin_destination,
    mode_compression mode,
    transfer_progression_fn progression,
    void *contexte);




#endif