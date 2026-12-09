# serveur-FTP-LP25

## Compilation (Linux)

Le serveur écoute sur `127.0.0.1`. Il authentifie le mot de passe puis reçoit
un fichier dans son dossier racine (`ftp_root` par défaut). Le client envoie
un fichier indiqué en ligne de commande. Les téléchargements, les répertoires
et la compression ne sont pas disponibles.

Depuis la racine du projet, compiler les deux exécutables:

```sh
make
```

Cela crée `client_app` et `serveur_app`. Afficher l'aide ou supprimer les exécutables:

```sh
./client_app --help
./serveur_app --help
make clean
```

Lancer le serveur localement:

```sh
./serveur_app --password MOT_DE_PASSE
```

Envoyer un fichier depuis la ligne de commande:

```sh
./client_app --password=MOT_DE_PASSE --upload ./fichier.txt
```
