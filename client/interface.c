#include "interface.h"

#include <math.h>
#include <ncurses.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static int interface_active;

/* Initialise ncurses et configure le terminal pour le menu interactif. */
int interface_initialiser(void)
{
    if (initscr() == NULL) {
        return -1;
    }
    if (LINES < 8 || COLS < 30) {
        endwin();
        return -1;
    }
    interface_active = 1;
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    return 0;
}

/* Restaure les reglages du terminal et ferme ncurses si l'interface est active. */
void interface_terminer(void)
{
    if (interface_active) {
        curs_set(1);
        endwin();
        interface_active = 0;
    }
}

/* Affiche le menu principal et retourne l'action choisie au clavier. */
action_client interface_selectionner_action(void)
{
    static const char *const choix[] = {
        "Envoyer un fichier/dossier (brut)",
        "Envoyer un fichier/dossier (compresse)",
        "Telecharger depuis le serveur",
        "Supprimer sur le serveur",
        "Lister le serveur",
        "Quitter"
    };
    static const action_client actions[] = {
        action_envoyer,
        action_envoyer_compresse,
        action_telecharger,
        action_supprimer,
        action_lister,
        action_quitter
    };
    const size_t nombre = sizeof(choix) / sizeof(choix[0]);
    size_t selection = 0;
    int touche;

    while (1) {
        size_t index;
        erase();
        mvprintw(1, 2, "Transfert de fichiers - utilisez les fleches et Entree");
        for (index=0; index<nombre; ++index) {
            if (index == selection) {
                attron(A_REVERSE);
            }
            mvprintw((int)index + 3, 4, "%s", choix[index]);
            if (index == selection) {
                attroff(A_REVERSE);
            }
        }
        refresh();
        touche = getch();
        if (touche == KEY_UP && selection > 0) {
            --selection;
        } else if (touche == KEY_DOWN && selection + 1 < nombre) {
            ++selection;
        } else if (touche == '\n' || touche == KEY_ENTER) {
            return actions[selection];
        } else if (touche == 'q' || touche == 27) {
            return action_quitter;
        }
    }
}

/* Demande un chemin local libre, notamment un chemin absolu, a l'utilisateur. */
int interface_saisir_chemin_source(char *chemin, size_t taille)
{
    int resultat;

    if (!interface_active || chemin == NULL || taille < 2 ||
        taille > (size_t)INT32_MAX) {
        return -1;
    }
    erase();
    mvprintw(1, 2, "Chemin du fichier ou dossier (q pour annuler) :");
    echo();
    curs_set(1);
    resultat = getnstr(chemin, (int)taille - 1);
    noecho();
    curs_set(0);
    if (resultat == ERR || strcmp(chemin, "q") == 0) {
        return -1;
    }
    return chemin[0] == '\0' ? -1 : 0;
}

/* Detecte le "/" suffixe que le navigateur ajoute aux noms de dossiers. */
static int est_repertoire_affiche(const char *nom)
{
    size_t longueur = strlen(nom);
    return longueur > 0 && nom[longueur - 1] == '/';
}

/* Affiche les entrees d'un dossier et retourne l'action de navigation choisie. */
resultat_navigation interface_afficher_navigateur(
    cote_navigation cote, const char *chemin,
    char *const *elements, size_t nombre, size_t *selection)
{
    size_t courant = 0;
    size_t debut = 0;
    size_t visibles = LINES > 3 ? (size_t)LINES - 3 : 1;
    int touche;

    if (!interface_active || chemin == NULL || selection == NULL) {
        return navigation_annuler;
    }
    while (1) {
        size_t index;
        size_t fin;

        if (courant < debut) {
            debut = courant;
        } else if (courant >= debut + visibles) {
            debut = courant - visibles + 1;
        }
        fin = debut + visibles;
        if (fin > nombre) {
            fin = nombre;
        }
        erase();
        mvprintw(0, 0, "%s : %s",
                 cote == navigation_serveur ? "Serveur" : "Source locale",
                 chemin);
        mvprintw(1, 0, "Fleches: choisir | Entree: ouvrir | s: choisir | m: multi");
        if (cote == navigation_source_locale) {
            mvprintw(2, 0, "p: saisir un chemin | q: retour");
        } else {
            mvprintw(2, 0, "q: retour");
        }
        for (index=debut; index<fin; ++index) {
            if (index == courant) {
                attron(A_REVERSE);
            }
            mvprintw((int)(index - debut) + 4, 2, "%s", elements[index]);
            if (index == courant) {
                attroff(A_REVERSE);
            }
        }
        if (nombre == 0) {
            mvprintw(4, 2, "(repertoire vide)");
        }
        refresh();
        touche = getch();
        if (touche == KEY_UP && courant > 0) {
            --courant;
        } else if (touche == KEY_DOWN && courant + 1 < nombre) {
            ++courant;
        } else if ((touche == '\n' || touche == KEY_ENTER) &&
                   nombre > 0 && est_repertoire_affiche(elements[courant])) {
            *selection = courant;
            return navigation_entrer;
        } else if ((touche == '\n' || touche == KEY_ENTER || touche == 's') &&
                   nombre > 0) {
            *selection = courant;
            return navigation_selection;
        } else if (touche == 'm') {
            return navigation_selection_multiple;
        } else if (touche == 'p' &&
                   cote == navigation_source_locale) {
            return navigation_saisir_chemin;
        } else if (touche == 'q' || touche == 27) {
            return navigation_annuler;
        }
    }
}

/* Permet de cocher plusieurs entrees et retourne leurs indices dans le tableau. */
int interface_selectionner_elements(char *const *elements, size_t nombre,
                                    size_t **indices,
                                    size_t *nombre_selectionnes)
{
    unsigned char *marques;
    size_t courant = 0;
    size_t debut = 0;
    size_t visibles = LINES > 2 ? (size_t)LINES - 2 : 1;
    int touche;

    if (!interface_active || indices == NULL || nombre_selectionnes == NULL) {
        return -1;
    }
    *indices = NULL;
    *nombre_selectionnes = 0;
    marques = calloc(nombre == 0 ? 1 : nombre, sizeof(*marques));
    if (marques == NULL) {
        return -1;
    }
    while (1) {
        size_t index;
        size_t fin;

        if (courant < debut) {
            debut = courant;
        } else if (courant >= debut + visibles) {
            debut = courant - visibles + 1;
        }
        fin = debut + visibles;
        if (fin > nombre) {
            fin = nombre;
        }
        erase();
        mvprintw(0, 0, "Espace: cocher | Entree: valider | q: annuler");
        for (index=debut; index<fin; ++index) {
            if (index == courant) {
                attron(A_REVERSE);
            }
            mvprintw((int)(index - debut) + 2, 2, "%c %s",
                     marques[index] ? '*' : ' ', elements[index]);
            if (index == courant) {
                attroff(A_REVERSE);
            }
        }
        refresh();
        touche = getch();
        if (touche == KEY_UP && courant > 0) {
            --courant;
        } else if (touche == KEY_DOWN && courant + 1 < nombre) {
            ++courant;
        } else if (touche == ' ' && nombre > 0) {
            marques[courant] = !marques[courant];
        } else if (touche == 'q' || touche == 27) {
            free(marques);
            return -1;
        } else if (touche == '\n' || touche == KEY_ENTER) {
            size_t compte = 0;
            size_t destination = 0;

            for (index=0; index<nombre; ++index) {
                compte += marques[index] != 0;
            }
            *indices = malloc((compte == 0 ? 1 : compte) *
                              sizeof(**indices));
            if (*indices == NULL) {
                free(marques);
                return -1;
            }
            for (index=0; index<nombre; ++index) {
                if (marques[index]) {
                    (*indices)[destination++] = index;
                }
            }
            *nombre_selectionnes = compte;
            free(marques);
            return 0;
        }
    }
}

/* Calcule le personnage, le debit visuel et les colis a partir du transfert. */
int interface_preparer_animation(mode_compression mode,
                                 uint64_t taille_totale,
                                 double debit_octets_seconde,
                                 size_t distance_ecran,
                                 animation_transfert *animation)
{
    uint64_t colis;

    if (animation == NULL || !isfinite(debit_octets_seconde) ||
        debit_octets_seconde <= 0.0 ||
        (mode != transfert_brut && mode != transfert_compresse)) {
        return -1;
    }
    animation->personnage = mode == transfert_brut
        ? personnage_porteur : personnage_courseur;
    animation->taille_totale = taille_totale;
    animation->duree_estimee_secondes =
        taille_totale == 0 ? 0.1 : (double)taille_totale / debit_octets_seconde;
    if (animation->duree_estimee_secondes < 0.001) {
        animation->duree_estimee_secondes = 0.001;
    }
    animation->vitesse_caracteres_seconde =
        (double)distance_ecran / animation->duree_estimee_secondes;
    {
        double volume_estime = debit_octets_seconde *
                               animation->duree_estimee_secondes;
        if (volume_estime > (double)taille_totale) {
            volume_estime = (double)taille_totale;
        }
        colis = volume_estime >= 8.0 * 65536.0
            ? 8 : (uint64_t)ceil(volume_estime / 65536.0);
    }
    if (colis == 0) {
        colis = 1;
    }
    animation->nombre_colis = colis > 8 ? 8 : (size_t)colis;
    return 0;
}

/* Dessine le trajet anime en fonction du nombre d'octets deja transferes. */
void interface_animer_transfert(const animation_transfert *animation,
                                uint64_t octets_transferees)
{
    size_t distance;
    size_t position;
    double progression;
    int ligne;
    size_t colis;
    size_t colis_affiches;

    if (!interface_active || animation == NULL || COLS < 12 || LINES < 5) {
        return;
    }
    distance = (size_t)(COLS - 8);
    progression = animation->taille_totale == 0 ? 1.0 :
        (double)octets_transferees / (double)animation->taille_totale;
    if (progression > 1.0) {
        progression = 1.0;
    }
    if (animation->personnage == personnage_courseur && progression < 1.0) {
        double phase = fmod(progression * (double)animation->nombre_colis, 2.0);
        if (phase > 1.0) {
            phase = 2.0 - phase;
        }
        position = (size_t)(phase * (double)distance);
    } else {
        position = (size_t)(progression * (double)distance);
    }
    if (position > distance) {
        position = distance;
    }
    ligne = LINES - 3;
    mvprintw(0, 0, "Vitesse estimee : %.1f caracteres/s | Colis : %zu",
             animation->vitesse_caracteres_seconde,
             animation->nombre_colis);
    mvhline(ligne, 2, ' ', COLS - 4);
    mvaddch(ligne, 2, 'A');
    mvaddch(ligne, (int)distance + 4, 'B');
    colis_affiches = (size_t)(COLS - 4) / 2;
    if (colis_affiches > animation->nombre_colis) {
        colis_affiches = animation->nombre_colis;
    }
    for (colis=0; colis<colis_affiches; ++colis) {
        mvaddstr(ligne - 1, (int)(colis * 2) + 2, "[]");
    }
    mvaddch(ligne, (int)position + 3,
            animation->personnage == personnage_porteur ? 'P' : '>');
    refresh();
}

/* Affiche le pourcentage et les compteurs du transfert dans le terminal. */
void interface_afficher_progression(uint64_t octets_transferees,
                                    uint64_t taille_totale,
                                    void *contexte)
{
    double progression = taille_totale == 0 ? 1.0 :
        (double)octets_transferees / (double)taille_totale;
    (void)contexte;

    if (!interface_active) {
        return;
    }
    if (progression > 1.0) {
        progression = 1.0;
    }
    mvprintw(1, 0, "Transfert : %3.0f%% (%llu / %llu octets)",
             progression * 100.0,
             (unsigned long long)octets_transferees,
             (unsigned long long)taille_totale);
    refresh();
}
