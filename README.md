# serveur-FTP-LP25

## Compilation (Linux)

Cette version permet de compiler les exécutables et d'afficher leur aide.
Les connexions réseau, l'interface interactive et les transferts ne sont pas
implémentés; les commandes correspondantes signalent donc cette limite.

Depuis la racine du projet, compiler les deux exécutables:

```sh
make
```

Cela crée `client-bin` et `serveur-bin`. Afficher l'aide ou supprimer les exécutables:

```sh
./client-bin --help
./serveur-bin --help
make clean
```