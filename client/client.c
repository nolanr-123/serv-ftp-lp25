#include <stdio.h>
#include <getopt.h>
#include <string.h>
#include "client.h"

int main(int argc, char *argv[]) {
	int opt = 0;
	client_config configuration_client ={.server=NULL, .port=2121, .password=NULL, .source=NULL, .action=NO_ACTIONS};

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
				unsigned long port = strtoul(optarg);
				
				break;
            case 'p':
				/* Do something with 'p'*/
				break;
				
			case 'f':
				/* Do something with 'f'*/
				break;
				
			case 'u':
				if (configuration_client.action != NO_ACTIONS){
					printf("usage %s : L'option -u , --upload ne peut pas être utilisée avec une autre option de mode\n", argv[0]);
					break;
				}
				configuration_client.action = UPLOAD;
				break;
            case 'z':
				if (configuration_client.action != NO_ACTIONS){
					printf("usage %s : L'option -z , --compress ne peut pas être utilisée avec une autre option de mode\n", argv[0]);
					break;
				}
				configuration_client.action = COMPRESS;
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



	return 0;
}