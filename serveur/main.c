#include <stdio.h>
#include <stdlib.h>
#include <getopt.h>
#include <unistd.h>
#include <errno.h>
//#include <sys/socket.h>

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
        FILE *f_UPL = fopen(request.chemin,"wb");
        if(!f_UPL){
            perror("Erreur d'ouverture du fichier");
        }
        char buffer_UPL[1028];
        while(recvfrom(&buffer_UPL)!=NULL){//tant que l'on recoit des paquets

            if(request.compress == 1){//compress == true
                //décompresse, on appelle la fonction qui décompresse
            }
            //enlever les headers du paquet si il y en a 
            fwrite(buffer_UPL,sizeof(buffer_UPL),1,f_UPL);
        }
        fclose(f_UPL);

        break;

    case DL :
        FILE *f_DL = fopen(request.chemin,"wb");
        if(!f_DL){
            perror("Erreur d'ouverture du fichier");
        }
        char buffer_DL[1024];
        while(fread(&buffer_DL,sizeof(buffer_DL),1,f_DL) > 0){
            if(request.compress == 1){//compress == true
                //compresse, on appelle la fonction qui compresse
            }
            send(buffer_DL);
        }
        fclose(f_DL);
        break;
    case MDP:
        //on fait un fichier avec le mdp écrit, on lit ce fichier avec fread et on envoie le buffer
        break;
    case RM:
        int succes = rmdir(request.chemin);
        if(succes == -1){
            perror("erreur de suppression");
        }
        break;
    case INT:
        //mode interactif a lancé
        break;
    default:
        break;
    }
    /*
    while(demande){

    }*/
    
    return 0;
}