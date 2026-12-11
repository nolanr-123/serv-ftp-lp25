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


/*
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
*/

#define LEN_MAX_GROUPE 127 
/*
127 car on monopolise le 1er bit du premier octet d'un grp pour dire si c'est un grp d'octet brut ou d'un patern
*/

void ecrire_grp_brut(unsigned char *input,size_t *indice_debut_grp_brut,size_t *indice_fin_grp_brut,FILE *output){
    while(*indice_debut_grp_brut < *indice_fin_grp_brut){
        size_t longeur = *indice_fin_grp_brut - *indice_debut_grp_brut;
        if(longeur > LEN_MAX_GROUPE){
            longeur = LEN_MAX_GROUPE;
        }
        fputc(longeur,output);
        fwrite(input + *indice_debut_grp_brut,1,longeur,output);

        *indice_debut_grp_brut += longeur;
    }
    *indice_debut_grp_brut = -1; // sert a dire que on a traité le grp en cours et que il n'y en a plus
    *indice_fin_grp_brut = -1;
}

void compress(unsigned char *input,size_t size_of_input,FILE *output){
    int i = 0;
    size_t indice_debut_grp_brut = -1, indice_fin_grp_brut = -1;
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
        
        if((best_longeur == 0) && (indice_debut_grp_brut == -1)){
            indice_debut_grp_brut = i;
        }
        else if(best_longeur >= 4){
            //eciture du grp brut en attente si il existe
            indice_fin_grp_brut = i;
            if(indice_debut_grp_brut != -1){
                ecrire_grp_brut(input,&indice_debut_grp_brut,&indice_fin_grp_brut,output);
            }

            //ecriture du patern
            fputc(0x80 | best_longeur,output);
            // on découpe la distance en 2 octets pour arriver a plus de 1024 au lieu de 255 avec 1 octet
            uint8_t first_octet_distance = best_distance >> 8;// on garde les 8 bits de gauche de best_distance
            uint8_t second_octet_distance = best_distance & 0xFF;// on garde les 8 bits de droite de best_distance
            
            fputc(first_octet_distance,output);
            fputc(second_octet_distance,output);

            i += best_longeur;
            continue;
        }
        i++;
    }
    ecrire_grp_brut(input,&indice_debut_grp_brut,i,output);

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