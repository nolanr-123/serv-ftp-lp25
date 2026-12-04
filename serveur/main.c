#include <stdio.h>
#include <stdlib.h>
#include <getopt.h>
#include <unistd.h>
#include <errno.h>
//#include <sys/socket.h>

#include "../commun/opt.h"
#include "../commun/action.h"
#include "../commun/communication.h"

int main(int argc,char *argv[]){

    int opt;
    while (opt = getopt_long(argc,argv,"hP:p:r:m",options_serveur,NULL) != -1){
        switch (opt)
        {
        case 'h':
            printf("syntaxe s'éxécution:\n-P/--port: pour spécifier le port d'écoute (optionnel)\n-p/--password: pour spécifier le mdp éxigé\n-r/--root: pour spécifier le rep racine\n-m/--multi: lance le mode a plusieurs connexions simultanée\n");
            break;
        case 'P':
            //port = optarg
            printf("Le port d'écoute est %d\n",optarg);
            break;
        case 'p':
            //mdp = optarg
            break;
        case 'r':
            //racine = optarg
            printf("La racine servi est %s\n",optarg);
            break;
        case 'm':
            //initialisation du mode multi
            printf("Le mode multi est activé\n");
            break;
        default:
            break;
        }
    
    }

    //initialisation du serveur

    //socket / port / mdp / racine et tt le bazard
 
    //
    
    //boucle ou on recoit les commandes du client

    
    paquet_action request;
    //recvfrom(&request);
    
    switch (request.action){
    case UPL: { // le client demande un Upload 
        FILE *f_UPL = fopen(request.chemin,"wb");
        if(!f_UPL){
            perror("Erreur d'ouverture du fichier");
            break;
        }
        paquet packet_UPL;
        while(recv_paquet(sock,&packet_UPL) >= 0){//tant que l'on recoit des paquets

            if(request.compress == 1){//compress == true
                //décompresse, on appelle la fonction qui décompresse
            }
            fwrite(packet_UPL.data,sizeof(uint8_t),packet_UPL.size,f_UPL);
        }
        fclose(f_UPL);

        break;
    }
    case DL :{ // le client demande un Download
        FILE *f_DL = fopen(request.chemin,"rb");
        if(!f_DL){
            perror("Erreur d'ouverture du fichier");
            break;
        }
        paquet packet_DL;
        size_t nb_lu;
        while((nb_lu = fread(&packet_DL.data,sizeof(uint8_t),MAX_SIZE,f_DL)) > 0){
            packet_DL.size = (uint16_t)nb_lu;
            if(request.compress == 1){//compress == true
                //compresse, on appelle la fonction qui compresse
            }
            send_paquet(sock,&packet_DL);
        }
        packet_DL.size = 0; // envoie d'un paquet vide pour monter la fin de l'envoie du fichier
        send_paquet(sock,&packet_DL);
        fclose(f_DL);
        break;
    }
    case MDP:{
        //on fait un fichier avec le mdp écrit, on lit ce fichier avec fread et on envoie le buffer
        break;
    }
    case RM:{
        int succes = rmdir(request.chemin);
        if(succes == -1){
            perror("erreur de suppression");
        }
        break;
    }
    case INT:{
        //mode interactif a lancé
        break;
    }
    default:{
        break;
    }
    }
    
    
    return 0;
}