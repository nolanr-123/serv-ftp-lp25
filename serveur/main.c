#include <stdio.h>
#include <stdlib.h>
#include <getopt.h>
#include "../commun/opt.h"
#include "../commun/action.h"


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
    case UPL:       

        FILE *f = fopen(request.chemin,"wb");
        char buffer[1028];
        while(recvfrom(&buffer)!=NULL){//tant que l'on recoit des paquets

            if(request.compress == 1){//compress == true
                //décompresse, on appelle la fonction qui décompresse
            }
            //enlever les headers du paquet si il y en a 
            fwrite(buffer,sizeof(buffer),1,f);
        }
        fclose(f);

        break;

    case DL :
        break;
    case MDP:
        break;
    case RM:
        break;
    case INT:
        break;
    default:
        break;
    }
    /*
    while(demande){

    }*/
    
    return 0;
}