#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#include "compress.h"
#include "communication.h"
#include "action.h"

#define MIN_LEN_OCCUR 4 //nb occurence minimum pour que la compresion soit rentable
#define NB_OCCUR_MAX 255 // nb max qui peux etre écrit avec un octet (en 1 octet on peut max écrire 255 fois l'octet X dans un bloc)
#define FILE_FRACTION_SIZE COMPRESS_TAILLE_FRACTION
#define LEN_MAX_GROUPE 127 
/*
127 car on monopolise le 1er bit du premier octet d'un grp pour dire si c'est un grp d'octet brut ou d'un patern
*/



/* les données compressées seront écrit sous le forme d'un bloc (0xFF, taille_de_occurence, valeur_octet)
la taille d'un bloc fait 3 octets

0xFF : décrit le début d'un bloc
taille_de_occurence : le nb de fois que un octet est répété 
valeur_octet : la valeur qui est écrite taille_de_occurence fois de suite dans le fichier de base
*/

void ecrire_grp_brut(unsigned char *input,size_t indice_debut_grp_brut,size_t indice_fin_grp_brut,unsigned char *output,size_t *output_pos){
    while(indice_debut_grp_brut < indice_fin_grp_brut){
        size_t longeur = indice_fin_grp_brut - indice_debut_grp_brut;
        if(longeur > LEN_MAX_GROUPE){
            longeur = LEN_MAX_GROUPE;
        }

        output[*output_pos] = longeur - 1;
        (*output_pos)++;

        memcpy(output + *output_pos,input + indice_debut_grp_brut, longeur);
        *output_pos += longeur;

        indice_debut_grp_brut += longeur;
    }
}

size_t compress(unsigned char *input,size_t size_of_input,unsigned char *output){
    size_t i = 0;
    size_t output_pos = 0;
    size_t indice_debut_grp_brut = 0;
    while(i<size_of_input){
        size_t best_longeur = 0, best_distance = 0;
        for(size_t j = 0;j<i;j++){
            size_t l = 0; //l est la longeur du patern
            while((i + l < size_of_input) && (l < LEN_MAX_GROUPE) && (input[j + l]==input[i + l])){
                l++;
            }
            if((l >= MIN_LEN_OCCUR) && (l > best_longeur)){
                best_longeur = l;
                best_distance = i - j;
            }
        }
        
        if(best_longeur >= MIN_LEN_OCCUR){
            ecrire_grp_brut(input,indice_debut_grp_brut,i,output,&output_pos);

            //ecriture du patern
            output[output_pos] = 0x80 | best_longeur;
            output_pos++;
            // on découpe la distance en 2 octets pour arriver a plus de 1024 au lieu de 255 avec 1 octet
            uint8_t first_octet_distance = best_distance >> 8;// on garde les 8 bits de gauche de best_distance
            uint8_t second_octet_distance = best_distance & 0xFF;// on garde les 8 bits de droite de best_distance
           
            output[output_pos] = first_octet_distance;
            output_pos++;
            output[output_pos] = second_octet_distance;
            output_pos++;
            
            i += best_longeur;
            indice_debut_grp_brut = i;

        }else{
            i++;
        }
    }
    ecrire_grp_brut(input,indice_debut_grp_brut,i,output,&output_pos);
    return output_pos;
}

int compress_file_and_send(const char *path,int sock){//le chemin du fichier a compresser et a qui l'envoyer
    FILE *f = fopen(path,"rb");
    if(!f){
        perror("fopen");
        return -1;
    }

    unsigned char *buffer = malloc(FILE_FRACTION_SIZE);
    unsigned char *compress_buffer = malloc(FILE_FRACTION_SIZE + (FILE_FRACTION_SIZE/LEN_MAX_GROUPE+2)); //dans le pire des cas de compression -> pour ne pas avoir de buffer overflow
    if(buffer == NULL || compress_buffer == NULL){
        free(buffer);
        free(compress_buffer);
        fclose(f);
        return -1;
    }

    paquet packet;

    size_t nb_lu;
    while((nb_lu = fread(buffer,1,FILE_FRACTION_SIZE,f)) > 0){
        size_t size_compress_buffer = compress(buffer,nb_lu,compress_buffer);

        size_t n = 0;
        size_t taille_a_envoyer;
        while(n < size_compress_buffer){
            taille_a_envoyer = 1024;
            if(n+1024 > size_compress_buffer){
                taille_a_envoyer = size_compress_buffer - n;
            }
            packet.size = taille_a_envoyer;
            memcpy(packet.data,compress_buffer + n,taille_a_envoyer);

            if(envoyer_paquet(sock,&packet) < 0){
                free(buffer);
                free(compress_buffer);
                fclose(f);
                return -1;
            }
            n += taille_a_envoyer;
        }
        packet.size = 0;
        if(envoyer_paquet(sock,&packet) < 0){
            free(buffer);
            free(compress_buffer);
            fclose(f);
            return -1;
        }
    }
    if (ferror(f)) {
        perror("fread");
        free(buffer);
        free(compress_buffer);
        fclose(f);
        return -1;
    }
    packet.size = 0;
    if(envoyer_paquet(sock,&packet) < 0){
        free(buffer);
        free(compress_buffer);
        fclose(f);
        return -1;
    }
    
    free(buffer);
    free(compress_buffer);
    fclose(f);

    return 0;
}

//=====================================================================================================================

long decompress(const unsigned char *input, size_t size_of_input,unsigned char *output, size_t output_capacity) {
    size_t input_pos = 0;     
    size_t output_pos = 0;    

    while(input_pos < size_of_input){
        unsigned char debut_bloc = input[input_pos];
        input_pos++;

        if(debut_bloc & 0x80){
            size_t length = debut_bloc & 0x7F;
            if(input_pos + 2 > size_of_input){
                return -1;
            }
            size_t distance = ((size_t)input[input_pos] << 8) | input[input_pos + 1];
            input_pos += 2;

            if(distance == 0 || distance > output_pos){
                return -1;
            }
            if(output_pos + length > output_capacity){
                return -1;
            }

            for(size_t i = 0;i<length;i++){
                output[output_pos] = output[output_pos - distance];
                output_pos++;
            }
        }else{
            size_t count = (size_t)debut_bloc + 1;
            if(input_pos + count > size_of_input){
                return -1;
            }
            if (output_pos + count > output_capacity) {
                return -1;
            }
            memcpy(output + output_pos, input + input_pos, count);
            input_pos += count;
            output_pos += count;
        }
    }

    return (long)output_pos;
}

int receiv_and_decompress_file(int sock,char *path) {
    paquet packet;

    size_t max_compress_size = FILE_FRACTION_SIZE + FILE_FRACTION_SIZE / LEN_MAX_GROUPE + 2;
    unsigned char *compress_recu = malloc(max_compress_size);
    unsigned char *decompress_buffer = malloc(FILE_FRACTION_SIZE);
    if (compress_recu == NULL || decompress_buffer == NULL){
        free(compress_recu);
        free(decompress_buffer);
        return -1;
    }

    FILE *f = fopen(path, "wb");
    if (f == NULL) {
        perror("fopen");
        free(compress_recu);
        free(decompress_buffer);
        return -1;
    }

    while (1) {
        size_t nb_recu = 0;

        while (1) {
            if (recevoir_paquet(sock, &packet) < 0) {
                fclose(f);
                free(compress_recu);
                free(decompress_buffer);
                return -1;                   
            }
            if (packet.size == 0) {
                break;                             
            }
            if (nb_recu + packet.size > max_compress_size) {
                fclose(f);
                free(compress_recu);
                free(decompress_buffer);
                return -1;
            }

            memcpy(compress_recu + nb_recu, packet.data, packet.size);
            nb_recu += packet.size;
        }

        //si un bloc est vide -> fin du fichier
        if (nb_recu == 0) {
            break;
        }

        long size_decompress_buffer = decompress(compress_recu, nb_recu,decompress_buffer, FILE_FRACTION_SIZE);
        //size_decompress_buffer est le nb d'octet qui ont été décompressé dans decompress_buffer
        if (size_decompress_buffer < 0) {
            fclose(f);
            free(compress_recu);
            free(decompress_buffer);
            return -1;
        }
        if (fwrite(decompress_buffer, 1, size_decompress_buffer, f) != (size_t)size_decompress_buffer) {
            fclose(f);
            free(compress_recu);
            free(decompress_buffer);
            return -1;
        }
    }
    fclose(f);
    free(compress_recu);
    free(decompress_buffer);
    return 0;
}