#ifndef NETWORK_TCP_H
#define NETWORK_TCP_H

#include <stddef.h>
#include <stdint.h>

/** Resout l'adresse et cree une socket TCP en ecoute; l'appelant la ferme. */
int reseau_creer_serveur(const char *adresse, uint16_t port, int backlog);
/** Accepte une connexion sur la socket d'ecoute; retourne le socket client ou -1. */
int reseau_accepter(int socket_serveur);
/** Resout le nom d'hote et etablit une connexion TCP; retourne -1 en cas d'echec. */
int reseau_connecter(const char *hote, uint16_t port);
/** Envoie ou recoit exactement `taille` octets, sauf erreur. */
int reseau_envoyer_tout(int socket_fd, const void *donnees, size_t taille);
/** Recoit exactement `taille` octets ou retourne -1 si la connexion echoue. */
int reseau_recevoir_tout(int socket_fd, void *donnees, size_t taille);
/** Ferme le descripteur reseau lorsqu'il est valide. */
void reseau_fermer(int socket_fd);

#endif
