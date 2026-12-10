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

/* les données compressées seront écrit sous le forme d'un bloc (0xFF, taille_de_occurence, valeur_octet)
la taille d'un bloc fait 3 octets

0xFF : décrit le début d'un bloc
taille_de_occurence : le nb de fois que un octet est répété 
valeur_octet : la valeur qui est écrite taille_de_occurence fois de suite dans le fichier de base
*/

void compress(unsigned char *input,size_t size_of_input,FILE *output){
    int i = 0; 
    while (i<size_of_input){
        size_t nb_occur_en_cours = 1;// compte le nb de fois que l'on voit l'occurence input[i] de suite
        while ((i + nb_occur_en_cours < size_of_input) && (nb_occur_en_cours < NB_OCCUR_MAX) && (input[i] == input[i+nb_occur_en_cours] ) ){
            nb_occur_en_cours++;
        }
        if(nb_occur_en_cours >= MIN_LEN_OCCUR){
            fputc(0xFF,output);
            fputc(nb_occur_en_cours,output);
            fputc(input[i],output);
        }else{
            for(int j = 0; j< nb_occur_en_cours;j++){
                if(input[i] == 0xFF){
                    fputc(0xFF,output);
                    fputc(0,output);
                }else{
                    fputc(input[i],output);
                }
            }
        }
        i += nb_occur_en_cours;
    }    
}

int add_bin_extension(char *path, size_t size_max){
    size_t size_path = strlen(path);
    if(size_path + 5 > size_max){// 4 pour .bin  et 1 pour \0
        return -1;
    }
    strcat(path,".bin");
    return 0;
}


int compress_file_and_send(char *path,int sock){//le chemin du fichier a compresser et a qui l'envoyer
    FILE *f = fopen(path,"rb");
    if(!f){
        perror("fopen");
        return -1;
    }

    fseek(f,0,SEEK_END);
    long size_of_file = ftell(f);
    rewind(f);

    unsigned char *data = malloc(size_of_file + 1);
    if(data == NULL){
        return -1;
    }
    fread(data,1,size_of_file,f);
    fclose(f);

    char compress_path[ACTION_CHEMIN_MAX];
    int deja_ecrit = snprintf(compress_path, sizeof(compress_path), "%s", path);
    if (deja_ecrit < 0 || (size_t)deja_ecrit >= sizeof(compress_path)) {
        return -1;
    }
    if (add_bin_extension(compress_path, sizeof(compress_path)) < 0) {
        return -1;
    }

    FILE *output = fopen(compress_path,"wb");
    if(!output){
        perror("fopen");
        return -1;
    }

    compress(data,size_of_file,output);

    fclose(output);

    FILE *output_en_lecture = fopen(path,"rb");
    if(!output_en_lecture){
        perror("fopen");
        return -1;
    }

    paquet packet;
    size_t n;
    while((n = fread(packet.data,1,MAX_SIZE_PAQUET,output_en_lecture)) > 0){
        packet.size = n;
        if(envoyer_paquet(sock, &packet) < 0){
            return -1; 
        }
    }
    packet.size = 0;
    envoyer_paquet(sock, &packet);
    fclose(output_en_lecture);
    free(data);
    if(remove(compress_path)!=0){
        return -1;
    }

    return 0;
}