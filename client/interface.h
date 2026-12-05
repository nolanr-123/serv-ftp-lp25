#ifndef CLIENT_INTERFACE_H
#define CLIENT_INTERFACE_H

#include "../transfer/transfer.h"
#include "client.h"

#include <stddef.h>

typedef enum {
    /* Navigateur dans les fichiers locaux du client. */
    navigation_source_locale,
    /* Navigateur dans les fichiers exposes par le serveur. */
    navigation_serveur
} cote_navigation;

typedef enum {
    personnage_porteur,
    personnage_courseur
} personnage_transfert;

typedef enum {
    navigation_selection = 0,
    navigation_entrer = 1,
    navigation_selection_multiple = 2,
    navigation_saisir_chemin = 3,
    navigation_annuler = -1
} resultat_navigation;

typedef struct {
    /* Representation animee choisie selon le mode de transfert. */
    personnage_transfert personnage;
    /* Taille totale du transfert pour calculer la progression. */
    uint64_t taille_totale;
    /* Estimation du temps restant ou necessaire. */
    double duree_estimee_secondes;
    /* Debit estime utilise pour animer le personnage. */
    double vitesse_caracteres_seconde;
    /* Nombre de blocs graphiques affiches pendant le transfert. */
    size_t nombre_colis;
} animation_transfert;

/** Initialise ncurses et prepare les controles du terminal. */
int interface_initialiser(void);
/** Termine ncurses et restaure le terminal s'il etait actif. */
void interface_terminer(void);
/** Affiche le menu principal en mode plein ecran. */
action_client interface_selectionner_action(void);
/** Saisit interactivement un chemin local, absolu ou relatif. */
int interface_saisir_chemin_source(char *chemin, size_t taille);
/** Affiche un navigateur local ou distant et retourne le choix utilisateur. */
resultat_navigation interface_afficher_navigateur(
    cote_navigation cote, const char *chemin,
    char *const *elements, size_t nombre, size_t *selection);
/** Permet de cocher des entrees et retourne leurs indices dans un tableau alloue. */
int interface_selectionner_elements(char *const *elements, size_t nombre,
                                    size_t **indices,
                                    size_t *nombre_selectionnes);
/** Calcule la vitesse et le nombre de colis a partir du debit estime. */
int interface_preparer_animation(mode_compression mode,
                                 uint64_t taille_totale,
                                 double debit_octets_seconde,
                                 size_t distance_ecran,
                                 animation_transfert *animation);
/** Dessine l'animation correspondant au nombre d'octets transferes. */
void interface_animer_transfert(const animation_transfert *animation,
                                uint64_t octets_transferees);
/** Affiche la progression numerique du transfert dans ncurses. */
void interface_afficher_progression(uint64_t octets_transferees,
                                    uint64_t taille_totale,
                                    void *contexte);

#endif
