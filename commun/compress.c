#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "compress.h"
#include "communication.h"


int compress_file(FILE *f,int sock){//le fichier a compresser et a qui l'envoyer
    paquet packet;
    int max_len_occur;
}