#include <stdio.h>
#include <stdlib.h>
#include <getopt.h>
#include <string.h>
#include <sys/socket.h>	
#include <arpa/inet.h>	

#include "client.h"
#include "../commun/communication.h"
#include "../commun/action.h"


#define VAL_MAX_UNSIGNED_SHORT 65535


int main(int argc, char *argv[]) {
	int opt = 0;
	client_config configuration_client ={.server=NULL, .port=2121, .password=NULL, .source=NULL, .action=NO_ACTIONS, .compress=false};

	while((opt = getopt_long(argc, argv, "hs:P:p::f:uzd:r:i", my_options, NULL)) != -1) {
		switch (opt) {
			case 'h':
				printf("Le programme (client) est piloté par des options en ligne de commande.\n"
                    "On attend au minimum :la spécification du mot de passe de connexion,\n"
                    "le chemin du fichier ou dossier source (utilisé pour l'envoi ou le téléchargement),\n"
                    "le mode de transfert (brut, téléchargement/suppression, compressé).\n\n"
                    "Liste des options (client)\n "
                    "\t-h, --help : affiche l'aide du programme ainsi que la syntaxe d'exécution.\n"
                    "\t-s, --server : spécifie l'adresse (IP ou nom DNS) du serveur FTP auquel se connecter.\n"
                    "\t-P, --port : spécifie le port TCP du serveur. En l'absence de cette option, un port par défaut est utilisé (ex. 2121).\n"
                    "\t-p, --password : spécifie le mot de passe de connexion. S'il n'est pas fourni, il est demandé interactivement.\n"
                    "\t-f, --source : spécifie le chemin du fichier ou dossier source (utilisé pour l'envoi ou comme destination de téléchargement).\n"
                    "\t-u, --upload : envoie l'élément source vers le serveur\n"
                    "\t-z, --compress : envoie l'élément source vers le serveur en le compressant au préalable.\n"
                    "\t-d, --download : télécharge un ou plusieurs éléments depuis le serveur.\n"
                    "\t-r, --remove : supprime un ou plusieurs éléments sur le serveur.\n"
                    "\t-i, --interactive : lance l'interface interactive après connexion.\n"
                );
				break;
				
			case 's':
				strcpy(configuration_client.server, optarg);
				break;
				
			case 'P': 
				char *end_port_ptr;
				unsigned long port = strtoul(optarg,&end_port_ptr,10);

				if (optarg == end_port_ptr || *end_port_ptr != '\0' || port > VAL_MAX_UNSIGNED_SHORT) {
					printf("Erreur : numéro de port invalide.\n");
					return -1;
				}
				configuration_client.port = (unsigned short)port;
				break;
            case 'p':
				strcpy(configuration_client.password,optarg);
				break;
				
			case 'f':
				strcpy(configuration_client.source,optarg);
				break;
				
			case 'u':
				if (configuration_client.action != NO_ACTIONS){
					printf("usage %s : L'option -u , --upload ne peut pas être utilisée avec une autre option de mode\n", argv[0]);
					break;
				}
				configuration_client.action = UPLOAD;
				break;
            case 'z':
				configuration_client.compress = true;
				break;
				
			case 'd':
				if (configuration_client.action != NO_ACTIONS){
					printf("usage %s : L'option -d , --download ne peut pas être utilisée avec une autre option de mode\n", argv[0]);
					break;
				}
				configuration_client.action = DOWNLOAD;
				break;
				
			case 'r':
				if (configuration_client.action != NO_ACTIONS){
					printf("usage %s : L'option -r , --remove ne peut pas être utilisée avec une autre option de mode\n", argv[0]);
					break;
				}
				configuration_client.action = REMOVE;
				break;
                
            case 'i':
				if (configuration_client.action != NO_ACTIONS){
					printf("usage %s : L'option -i , --interactive ne peut pas être utilisée avec une autre option de mode\n<<", argv[0]);
					break;
				}
				configuration_client.action = INTERACTIVE;
			break;
		}
	}

	if(configuration_client.password == NULL){
		printf("Vous n'avez pas entré de mot de passe\nVeuillez le renseignez ci dessous :\n");
		scanf("%s",configuration_client);
	}

	int sock;
	struct sockaddr_in adresse_server;

	sock = socket(AF_INET , SOCK_STREAM , 0);
	if(sock == -1){
		printf("Could not create socket\n");
		return -1;
	}

	if(configuration_client.server == NULL){
		printf("Vous n'avez pas entrez l'adresse IP du serveur\n");
		return -1;
	}
	
	memset(&adresse_server, 0, sizeof(adresse_server));
	adresse_server.sin_family = AF_INET;
	adresse_server.sin_addr.s_addr = inet_addr(configuration_client.server);
	adresse_server.sin_port = htons(configuration_client.port);

	if (connect(sock , (struct sockaddr *)&adresse_server , sizeof(adresse_server)) < 0){
		printf("connect failed\n");
		return 1;
	}
	printf("Vous êtes connectez a l'adresse %s sur le port %d",configuration_client.server,configuration_client.port);

	switch(configuration_client.action){
		case NO_ACTIONS:
			goto INTERACTIVE_MOD;

		case UPLOAD:
			if(configuration_client.source == NULL){
				printf("Il manque une source\n");
				return -1;
			}
			FILE *f_UPLOAD = fopen(configuration_client.source,"rb");
			if(!f_UPLOAD){
				return -1;
			}
			if(configuration_client.compress == true){
				if(compress_file_and_send(configuration_client.source,sock) < 0){
					fclose(f_UPLOAD);
					return -1;
				}
			}else{
				uint16_t nb_lu;
				uint8_t buffer_UPLOAD[MAX_SIZE-1];
				while((nb_lu = fread(buffer_UPLOAD,1,MAX_SIZE-1,f_UPLOAD))>0){
					paquet packet_UPLOAD;
					packet_UPLOAD.size = nb_lu + 1;
					packet_UPLOAD.data[0] = UPL;
					memcpy(packet_UPLOAD.data + 1,buffer_UPLOAD,nb_lu);

					if(envoyer_paquet(sock,&packet_UPLOAD) < 0){
						printf("erreur d'envoie\n");
						fclose(f_UPLOAD);
						return -1;
					}
				}
				if(ferror(f_UPLOAD)){
					printf("erreur de lecture\n");
					fclose(f_UPLOAD);
					return -1;
				}
				//envoie du paquet vide pour indiquer la fin
				paquet packet_UPLOAD_FIN;
				packet_UPLOAD_FIN.size = 0;
				if(envoyer_paquet(sock,&packet_UPLOAD_FIN) < 0){
						printf("erreur d'envoie\n");
						fclose(f_UPLOAD);
						return -1;
				}
			}
			fclose(f_UPLOAD);
			

		case DOWNLOAD:
			{
			paquet packet_DOWNLOAD;
			packet_DOWNLOAD.data[0] = DL;
			memcpy(packet_DOWNLOAD.data + 1,configuration_client.source,strlen(configuration_client.source));
			packet_DOWNLOAD.size = strlen(configuration_client.source) + 1;

			if(envoyer_paquet(sock,&packet_DOWNLOAD) < 0){
				printf("erreur d'envoie\n");
				return -1;
			}

			char path_to_DL[1024];
			printf("Où voulez vous télécharger ce fichier ?\n");
			scanf("%s",path_to_DL);

			FILE *f_DOWNLOAD = fopen(path_to_DL,"wb");
			if(!f_DOWNLOAD){
				printf("erreur d'ouverture\n");
				return -1;
			}

			while(1){			
				paquet packet_recu;
				if(recevoir_paquet(sock,&packet_recu) < 0){
					printf("erreur de recu\n");
					fclose(f_DOWNLOAD);
					return -1;
				}
				if(packet_recu.size == 0){
					break;
				}

				fwrite(packet_recu.data,1,packet_recu.size,f_DOWNLOAD);
			}
			fclose(f_DOWNLOAD);
		}

		case INTERACTIVE:
			goto INTERACTIVE_MOD;

		case REMOVE:
			{
			paquet packet_REMOVE;
			packet_REMOVE.data[0] = RM;
			memcpy(packet_REMOVE.data + 1,configuration_client.source,strlen(configuration_client.source));
			packet_REMOVE.size = strlen(configuration_client.source) + 1;

			if(envoyer_paquet(sock,&packet_REMOVE) < 0){
				printf("erreur d'envoie\n");
				return -1;
			}
			}


		INTERACTIVE_MOD : 
			/*instruction pour laner le mode interactif*/
	}
	return 0;
}