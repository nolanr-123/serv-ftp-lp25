#include "transfer.h"
#include "../network/communication.h"

#include <stdio.h>
#include <sys/stat.h>

int transfer_envoyer_chemin(
    int socket,
    const char *chemin_source,
    mode_compression mode,
    transfer_progression_fn progression,
    void *contexte) {
    FILE *fichier;
    struct stat informations;
    paquet bloc = {0};
    uint64_t octets_transferes = 0;
    size_t lus;

    if (socket < 0 || chemin_source == NULL || mode != transfert_brut) {
        return -1;
    }

    fichier = fopen(chemin_source, "rb");
    if (fichier == NULL) {
        perror("fopen");
        return -1;
    }
    if (fstat(fileno(fichier), &informations) != 0 ||
        !S_ISREG(informations.st_mode)) {
        fclose(fichier);
        fprintf(stderr, "Le chemin source doit etre un fichier regulier.\n");
        return -1;
    }

    if (progression != NULL) {
        progression(0, (uint64_t)informations.st_size, contexte);
    }

    while ((lus = fread(bloc.data, 1, TRANSFER_TAILLE_BLOC, fichier)) > 0) {
        bloc.size = (uint16_t)lus;
        if (communication_envoyer_paquet(socket, &bloc) != 0) {
            fclose(fichier);
            return -1;
        }
        octets_transferes += lus;
        if (progression != NULL) {
            progression(octets_transferes,
                        (uint64_t)informations.st_size,
                        contexte);
        }
    }

    if (ferror(fichier)) {
        perror("fread");
        fclose(fichier);
        return -1;
    }
    fclose(fichier);

    bloc.size = 0;
    return communication_envoyer_paquet(socket, &bloc);
}