#ifndef COMMUN_COMPRESS
#define COMMUN_COMPRESS

#include <stddef.h>

#define COMPRESS_TAILLE_FRACTION 65535
#define COMPRESS_TAILLE_BLOC_MAX \
    (COMPRESS_TAILLE_FRACTION + COMPRESS_TAILLE_FRACTION / 127 + 2)

size_t compress(
    unsigned char *input,
    size_t size_of_input,
    unsigned char *output);
long decompress(
    const unsigned char *input,
    size_t size_of_input,
    unsigned char *output,
    size_t output_capacity);
int compress_file_and_send(const char *path, int sock);

#endif