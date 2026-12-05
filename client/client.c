#include "client.h"

#include "interface.h"

#include "../network/protocole.h"
#include "../network/tcp.h"
#include "../transfer/transfer.h"

#include <dirent.h>
#include <errno.h>
#include <getopt.h>
#include <limits.h>
#include <ncurses.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

typedef struct {
    /* Mode utilise pour choisir l'animation brute ou compressee. */
    mode_compression mode;
    /* Horodatage du debut pour calculer la vitesse estimee. */
    struct timespec debut;
    /* Parametres graphiques calcules pour l'animation ncurses. */
    animation_transfert animation;
    /* Indique si la progression doit etre affichee dans ncurses. */
    bool interface_active;
} contexte_progression;

/* Recoit une reponse serveur, affiche son erreur et copie son contenu utile. */
static int recevoir_reponse(int socket_fd, unsigned char **donnees,
                            size_t *taille)
{
    message_protocole message;
    int succes;

    if (protocole_recevoir(socket_fd, &message) != 0) {
        return -1;
    }
    if (message.type != message_reponse || message.taille_donnees < 1) {
        protocole_liberer(&message);
        return -1;
    }
    succes = ((unsigned char *)message.donnees)[0] == 0;
    if (!succes) {
        fprintf(stderr, "%.*s\n",
                (int)(message.taille_donnees - 1),
                (char *)message.donnees + 1);
        protocole_liberer(&message);
        return -1;
    }
    *taille = message.taille_donnees - 1;
    *donnees = NULL;
    if (*taille > 0) {
        *donnees = malloc(*taille);
        if (*donnees == NULL) {
            protocole_liberer(&message);
            return -1;
        }
        memcpy(*donnees, (unsigned char *)message.donnees + 1, *taille);
    }
    protocole_liberer(&message);
    return 0;
}

/* Envoie une commande ou un chemin texte sous le type de message indique. */
static int envoyer_requete_texte(int socket_fd, type_message type,
                                 const char *texte)
{
    size_t taille;

    if (texte == NULL) {
        return -1;
    }
    taille = strlen(texte);
    if (taille == 0 || taille > PROTOCOLE_TAILLE_MAX_MESSAGE) {
        return -1;
    }
    return protocole_envoyer(socket_fd, type, texte, (uint32_t)taille);
}

/* Ouvre la connexion TCP, envoie le mot de passe puis valide la reponse. */
int client_connecter(const configuration_client *configuration)
{
    int socket_serveur;
    unsigned char *reponse = NULL;
    size_t taille_reponse = 0;

    if (configuration == NULL || configuration->mot_de_passe == NULL) {
        return -1;
    }
    socket_serveur = reseau_connecter(configuration->hote,
                                      configuration->port);
    if (socket_serveur < 0) {
        return -1;
    }
    if (protocole_envoyer(socket_serveur, message_authentification,
                          configuration->mot_de_passe,
                          (uint32_t)strlen(configuration->mot_de_passe)) != 0 ||
        recevoir_reponse(socket_serveur, &reponse, &taille_reponse) != 0) {
        free(reponse);
        reseau_fermer(socket_serveur);
        return -1;
    }
    free(reponse);
    return socket_serveur;
}

/* Ferme la socket associee a la connexion cliente. */
void client_deconnecter(int socket_serveur)
{
    reseau_fermer(socket_serveur);
}

/* Affiche les options CLI et les modes disponibles du client. */
void client_afficher_aide(const char *nom_programme)
{
    printf("Usage: %s -s SERVEUR [-P PORT] [-p MOT_DE_PASSE] -f CHEMIN ACTION\n"
           "  -h, --help       Affiche cette aide\n"
           "  -s, --server     Adresse IP ou nom DNS (defaut: 127.0.0.1)\n"
           "  -P, --port       Port TCP (defaut: %u)\n"
           "  -p, --password   Mot de passe (demande s'il est omis)\n"
           "  -f, --source     Fichier/dossier source ou destination locale\n"
           "  -u, --upload     Envoi brut de -f\n"
           "  -z, --compress   Envoi compresse de -f\n"
           "  -d, --download   Telecharge les chemins distants donnes apres les options\n"
           "  -r, --remove     Supprime les chemins distants donnes apres les options\n"
           "  -i, --interactive Lance le menu ncurses (mode par defaut)\n",
           nom_programme, CLIENT_PORT_PAR_DEFAUT);
}

/* Enregistre une action CLI et refuse d'en definir une seconde. */
static int definir_action(options_client *options, bool *action_fournie,
                          action_client action, mode_compression compression)
{
    if (*action_fournie) {
        return -1;
    }
    *action_fournie = true;
    options->action = action;
    options->mode_compression = compression;
    return 0;
}

/* Analyse les arguments CLI et remplit les configurations client et action. */
resultat_options_client client_lire_options(
    int argc, char *argv[], configuration_client *configuration,
    options_client *options)
{
    static const struct option options_longues[] = {
        {"help", no_argument, NULL, 'h'},
        {"server", required_argument, NULL, 's'},
        {"port", required_argument, NULL, 'P'},
        {"password", required_argument, NULL, 'p'},
        {"source", required_argument, NULL, 'f'},
        {"upload", no_argument, NULL, 'u'},
        {"compress", no_argument, NULL, 'z'},
        {"download", no_argument, NULL, 'd'},
        {"remove", no_argument, NULL, 'r'},
        {"interactive", no_argument, NULL, 'i'},
        {NULL, 0, NULL, 0}
    };
    bool action_fournie = false;
    int option;

    if (configuration == NULL || options == NULL) {
        return options_client_erreur;
    }
    configuration->hote = "127.0.0.1";
    configuration->port = CLIENT_PORT_PAR_DEFAUT;
    configuration->mot_de_passe = NULL;
    options->action = action_interactif;
    options->chemin_source = NULL;
    options->chemins_distants = NULL;
    options->nombre_chemins_distants = 0;
    options->mode_compression = transfert_brut;

    optind = 1;
    while ((option = getopt_long(argc, argv, "hs:P:p:f:uzdri",
                                 options_longues, NULL)) != -1) {
        switch (option) {
        case 'h':
            return options_client_aide;
        case 's':
            if (optarg[0] == '\0') {
                return options_client_erreur;
            }
            configuration->hote = optarg;
            break;
        case 'P': {
            char *fin;
            unsigned long port;
            errno = 0;
            port = strtoul(optarg, &fin, 10);
            if (*optarg == '\0' || *fin != '\0' || errno != 0 ||
                port == 0 || port > 65535) {
                return options_client_erreur;
            }
            configuration->port = (uint16_t)port;
            break;
        }
        case 'p':
            if (optarg[0] == '\0') {
                return options_client_erreur;
            }
            configuration->mot_de_passe = optarg;
            break;
        case 'f':
            options->chemin_source = optarg;
            break;
        case 'u':
            if (definir_action(options, &action_fournie,
                               action_envoyer, transfert_brut) != 0) {
                return options_client_erreur;
            }
            break;
        case 'z':
            if (definir_action(options, &action_fournie,
                               action_envoyer, transfert_compresse) != 0) {
                return options_client_erreur;
            }
            break;
        case 'd':
            if (definir_action(options, &action_fournie,
                               action_telecharger, transfert_brut) != 0) {
                return options_client_erreur;
            }
            break;
        case 'r':
            if (definir_action(options, &action_fournie,
                               action_supprimer, transfert_brut) != 0) {
                return options_client_erreur;
            }
            break;
        case 'i':
            if (definir_action(options, &action_fournie,
                               action_interactif, transfert_brut) != 0) {
                return options_client_erreur;
            }
            break;
        default:
            return options_client_erreur;
        }
    }

    if (!action_fournie) {
        options->action = action_interactif;
    }
    if (options->action == action_telecharger ||
        options->action == action_supprimer) {
        options->chemins_distants = (const char *const *)&argv[optind];
        options->nombre_chemins_distants = (size_t)(argc - optind);
    } else if (optind != argc) {
        return options_client_erreur;
    }
    if (options->action == action_envoyer &&
        (options->chemin_source == NULL ||
         options->chemin_source[0] == '\0')) {
        return options_client_erreur;
    }
    if (options->action == action_telecharger &&
        (options->chemin_source == NULL ||
         options->chemin_source[0] == '\0' ||
         options->nombre_chemins_distants == 0)) {
        return options_client_erreur;
    }
    if (options->action == action_supprimer &&
        options->nombre_chemins_distants == 0) {
        return options_client_erreur;
    }
    return options_client_ok;
}

/* Lit le mot de passe au terminal sans afficher les caracteres saisis. */
int client_demander_mot_de_passe(char *buffer, size_t taille)
{
    struct termios avant;
    struct termios apres;
    size_t longueur;

    if (buffer == NULL || taille < 2 || taille > INT_MAX ||
        tcgetattr(STDIN_FILENO, &avant) != 0) {
        return -1;
    }
    apres = avant;
    apres.c_lflag &= (tcflag_t)~ECHO;
    fputs("Mot de passe : ", stderr);
    fflush(stderr);
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &apres) != 0) {
        return -1;
    }
    if (fgets(buffer, (int)taille, stdin) == NULL) {
        if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &avant) != 0) {
            fprintf(stderr, "Impossible de restaurer le terminal\n");
        }
        fputc('\n', stderr);
        return -1;
    }
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &avant) != 0) {
        fprintf(stderr, "Impossible de restaurer le terminal\n");
        fputc('\n', stderr);
        return -1;
    }
    fputc('\n', stderr);
    longueur = strlen(buffer);
    if (longueur > 0 && buffer[longueur - 1] == '\n') {
        buffer[longueur - 1] = '\0';
    } else if (!feof(stdin)) {
        int caractere;
        while ((caractere = getchar()) != '\n' && caractere != EOF) {
        }
        return -1;
    }
    return buffer[0] == '\0' ? -1 : 0;
}

/* Libere les chaines et le tableau d'une liste allouee dynamiquement. */
static void liberer_liste(char **elements, size_t nombre)
{
    size_t index;
    for (index=0; index<nombre; ++index) {
        free(elements[index]);
    }
    free(elements);
}

/* Convertit la reponse serveur (chaines terminees par NUL) en tableau de noms. */
static int analyser_liste(const unsigned char *donnees, size_t taille,
                          char ***elements, size_t *nombre)
{
    size_t index = 0;
    size_t compte = 0;
    char **liste;

    while (index < taille) {
        const unsigned char *fin = memchr(donnees + index, '\0', taille - index);
        if (fin == NULL) {
            return -1;
        }
        ++compte;
        index = (size_t)(fin - donnees) + 1;
    }
    liste = calloc(compte == 0 ? 1 : compte, sizeof(*liste));
    if (liste == NULL) {
        return -1;
    }
    index = 0;
    compte = 0;
    while (index < taille) {
        size_t longueur = strlen((const char *)donnees + index);
        liste[compte] = strdup((const char *)donnees + index);
        if (liste[compte] == NULL) {
            liberer_liste(liste, compte);
            return -1;
        }
        ++compte;
        index += longueur + 1;
    }
    *elements = liste;
    *nombre = compte;
    return 0;
}

/* Demande le contenu d'un dossier distant et decode la liste renvoyee. */
static int client_lister_serveur(int socket_fd, const char *chemin,
                                 char ***elements, size_t *nombre)
{
    unsigned char *donnees = NULL;
    size_t taille = 0;
    int resultat;

    if (envoyer_requete_texte(socket_fd, message_lister, chemin) != 0 ||
        recevoir_reponse(socket_fd, &donnees, &taille) != 0) {
        return -1;
    }
    resultat = analyser_liste(donnees, taille, elements, nombre);
    free(donnees);
    return resultat;
}

/* Ajoute un nom copie a une liste, avec "/" final pour les dossiers. */
static int ajouter_element(char ***elements, size_t *nombre,
                           const char *nom, bool repertoire)
{
    size_t longueur = strlen(nom);
    char *copie = malloc(longueur + (repertoire ? 2 : 1));
    char **nouvelle_liste;

    if (copie == NULL) {
        return -1;
    }
    memcpy(copie, nom, longueur);
    if (repertoire) {
        copie[longueur++] = '/';
    }
    copie[longueur] = '\0';
    nouvelle_liste = realloc(*elements,
                             (*nombre + 1) * sizeof(**elements));
    if (nouvelle_liste == NULL) {
        free(copie);
        return -1;
    }
    *elements = nouvelle_liste;
    (*elements)[(*nombre)++] = copie;
    return 0;
}

/* Liste les entrees locales d'un dossier et ajoute ".." hors de la racine courante. */
static int client_lister_local(const char *chemin,
                               char ***elements, size_t *nombre)
{
    DIR *repertoire = opendir(chemin);
    struct dirent *entree;

    if (repertoire == NULL) {
        return -1;
    }
    *elements = NULL;
    *nombre = 0;
    if (strcmp(chemin, ".") != 0 &&
        ajouter_element(elements, nombre, "..", true) != 0) {
        closedir(repertoire);
        return -1;
    }
    while ((entree = readdir(repertoire)) != NULL) {
        char chemin_entree[PATH_MAX];
        struct stat informations;
        int longueur;

        if (strcmp(entree->d_name, ".") == 0 ||
            strcmp(entree->d_name, "..") == 0) {
            continue;
        }
        longueur = snprintf(chemin_entree, sizeof(chemin_entree), "%s/%s",
                            chemin, entree->d_name);
        if (longueur < 0 || (size_t)longueur >= sizeof(chemin_entree) ||
            lstat(chemin_entree, &informations) != 0) {
            closedir(repertoire);
            liberer_liste(*elements, *nombre);
            *elements = NULL;
            *nombre = 0;
            return -1;
        }
        if (S_ISLNK(informations.st_mode)) {
            continue;
        }
        if (ajouter_element(elements, nombre, entree->d_name,
                            S_ISDIR(informations.st_mode)) != 0) {
            closedir(repertoire);
            liberer_liste(*elements, *nombre);
            *elements = NULL;
            *nombre = 0;
            return -1;
        }
    }
    closedir(repertoire);
    return 0;
}

/* Remplace le chemin courant par son dossier parent, ou "." si necessaire. */
static void remonter_repertoire(char *chemin)
{
    char *separateur;
    size_t longueur = strlen(chemin);

    while (longueur > 1 && chemin[longueur - 1] == '/') {
        chemin[--longueur] = '\0';
    }
    separateur = strrchr(chemin, '/');
    if (separateur == NULL) {
        strcpy(chemin, ".");
    } else if (separateur == chemin) {
        separateur[1] = '\0';
    } else {
        *separateur = '\0';
    }
}

/* Alloue le chemin forme par un dossier de base et un nom d'entree. */
static char *joindre_chemin_client(const char *base, const char *nom)
{
    size_t longueur_base = strcmp(base, ".") == 0 ? 0 : strlen(base);
    size_t longueur_nom = strlen(nom);
    bool separateur = longueur_base > 0;
    char *resultat = malloc(longueur_base + longueur_nom +
                            (separateur ? 2 : 1));

    if (resultat == NULL) {
        return NULL;
    }
    if (longueur_base > 0) {
        memcpy(resultat, base, longueur_base);
        resultat[longueur_base++] = '/';
    }
    memcpy(resultat + longueur_base, nom, longueur_nom + 1);
    return resultat;
}

/* Retire le "/" utilise uniquement pour distinguer visuellement un dossier. */
static void enlever_barre_finale(char *nom)
{
    size_t longueur = strlen(nom);
    if (longueur > 0 && nom[longueur - 1] == '/') {
        nom[longueur - 1] = '\0';
    }
}

/* Ajoute le chemin complet d'une entree distante selectionnee. */
static int ajouter_chemin_selection(char ***chemins, size_t *nombre,
                                    const char *repertoire,
                                    const char *nom_affiche)
{
    char *nom = strdup(nom_affiche);
    char *chemin;
    char **nouveaux_chemins;

    if (nom == NULL) {
        return -1;
    }
    enlever_barre_finale(nom);
    if (strcmp(nom, "..") == 0) {
        free(nom);
        return 0;
    }
    chemin = joindre_chemin_client(repertoire, nom);
    free(nom);
    if (chemin == NULL) {
        return -1;
    }
    nouveaux_chemins = realloc(*chemins,
                               (*nombre + 1) * sizeof(**chemins));
    if (nouveaux_chemins == NULL) {
        free(chemin);
        return -1;
    }
    *chemins = nouveaux_chemins;
    (*chemins)[(*nombre)++] = chemin;
    return 0;
}

/* Navigue dans les dossiers distants et retourne les chemins choisis. */
static int choisir_chemins_serveur(int socket_fd, char ***chemins,
                                   size_t *nombre_chemins)
{
    char repertoire[PATH_MAX] = ".";

    *chemins = NULL;
    *nombre_chemins = 0;
    for (;;) {
        char **elements = NULL;
        size_t nombre = 0;
        size_t selection = 0;
        resultat_navigation resultat;

        if (client_lister_serveur(socket_fd, repertoire,
                                  &elements, &nombre) != 0) {
            return -1;
        }
        if (strcmp(repertoire, ".") != 0 &&
            ajouter_element(&elements, &nombre, "..", true) != 0) {
            liberer_liste(elements, nombre);
            return -1;
        }
        resultat = interface_afficher_navigateur(
            navigation_serveur, repertoire, elements, nombre, &selection);
        if (resultat == navigation_annuler) {
            liberer_liste(elements, nombre);
            return 0;
        }
        if (resultat == navigation_entrer) {
            char *nom = strdup(elements[selection]);
            char *nouveau_chemin;

            liberer_liste(elements, nombre);
            if (nom == NULL) {
                return -1;
            }
            enlever_barre_finale(nom);
            if (strcmp(nom, "..") == 0) {
                remonter_repertoire(repertoire);
                free(nom);
                continue;
            }
            nouveau_chemin = joindre_chemin_client(repertoire, nom);
            free(nom);
            if (nouveau_chemin == NULL ||
                strlen(nouveau_chemin) >= sizeof(repertoire)) {
                free(nouveau_chemin);
                return -1;
            }
            strcpy(repertoire, nouveau_chemin);
            free(nouveau_chemin);
            continue;
        }
        if (resultat == navigation_selection_multiple) {
            size_t *indices = NULL;
            size_t nombre_selectionnes = 0;
            size_t index;
            int code = 0;

            if (interface_selectionner_elements(
                    elements, nombre, &indices,
                    &nombre_selectionnes) != 0) {
                liberer_liste(elements, nombre);
                return 0;
            }
            for (index=0; index<nombre_selectionnes; ++index) {
                if (ajouter_chemin_selection(
                        chemins, nombre_chemins, repertoire,
                        elements[indices[index]]) != 0) {
                    code = -1;
                    break;
                }
            }
            free(indices);
            liberer_liste(elements, nombre);
            return code;
        }
        if (ajouter_chemin_selection(
                chemins, nombre_chemins, repertoire,
                elements[selection]) != 0) {
            liberer_liste(elements, nombre);
            return -1;
        }
        liberer_liste(elements, nombre);
        return 0;
    }
}

/* Met a jour l'animation ncurses ou la progression texte du transfert. */
static void progression_transfert(uint64_t octets, uint64_t total,
                                 void *donnees)
{
    contexte_progression *contexte = donnees;
    struct timespec maintenant;
    double duree;
    double debit;

    if (!contexte->interface_active) {
        double pourcentage = total == 0 ? 100.0 :
            100.0 * (double)octets / (double)total;
        fprintf(stderr, "\rTransfert : %3.0f%%", pourcentage);
        if (octets >= total) {
            fputc('\n', stderr);
        }
        return;
    }

    (void)clock_gettime(CLOCK_MONOTONIC, &maintenant);
    duree = (double)(maintenant.tv_sec - contexte->debut.tv_sec) +
            (double)(maintenant.tv_nsec - contexte->debut.tv_nsec) / 1e9;
    if (duree < 0.05) {
        duree = 0.05;
    }
    debit = (double)(octets == 0 ? 1 : octets) / duree;
    if (interface_preparer_animation(contexte->mode, total, debit, 40,
                                     &contexte->animation) == 0) {
        interface_animer_transfert(&contexte->animation, octets);
    }
    interface_afficher_progression(octets, total, NULL);
}

/* Verifie la source locale puis negocie et envoie son contenu au serveur. */
static int client_envoyer_fichier(int socket_fd, const char *chemin,
                                  mode_compression mode,
                                  contexte_progression *progression)
{
    unsigned char *reponse = NULL;
    size_t taille_reponse = 0;
    struct timespec debut;
    struct stat informations;
    int resultat;

    if (lstat(chemin, &informations) != 0 ||
        S_ISLNK(informations.st_mode) ||
        (!S_ISREG(informations.st_mode) && !S_ISDIR(informations.st_mode)) ||
        access(chemin, R_OK) != 0 ||
        protocole_envoyer(socket_fd, message_envoyer, NULL, 0) != 0 ||
        recevoir_reponse(socket_fd, &reponse, &taille_reponse) != 0) {
        free(reponse);
        return -1;
    }
    free(reponse);
    progression->mode = mode;
    (void)clock_gettime(CLOCK_MONOTONIC, &debut);
    progression->debut = debut;
    resultat = transfert_envoyer(socket_fd, chemin, mode,
                                 progression_transfert, progression);
    if (resultat != 0 ||
        recevoir_reponse(socket_fd, &reponse, &taille_reponse) != 0) {
        free(reponse);
        return -1;
    }
    free(reponse);
    return 0;
}

/* Pilote le navigateur local pour envoyer un ou plusieurs fichiers choisis. */
static int client_envoyer_interactif(int socket_fd, mode_compression mode,
                                     contexte_progression *progression)
{
    char repertoire[PATH_MAX] = ".";

    for (;;) {
        char **elements = NULL;
        size_t nombre = 0;
        size_t selection = 0;
        resultat_navigation navigation;

        if (client_lister_local(repertoire, &elements, &nombre) != 0) {
            return -1;
        }
        navigation = interface_afficher_navigateur(
            navigation_source_locale, repertoire, elements, nombre,
            &selection);
        if (navigation == navigation_annuler) {
            liberer_liste(elements, nombre);
            return 0;
        }
        if (navigation == navigation_saisir_chemin) {
            char chemin[PATH_MAX];
            int resultat;

            liberer_liste(elements, nombre);
            if (interface_saisir_chemin_source(chemin,
                                               sizeof(chemin)) != 0) {
                return 0;
            }
            resultat = client_envoyer_fichier(socket_fd, chemin, mode,
                                              progression);
            return resultat;
        }
        if (navigation == navigation_entrer) {
            char *nom = strdup(elements[selection]);
            char *nouveau_chemin;

            liberer_liste(elements, nombre);
            if (nom == NULL) {
                return -1;
            }
            enlever_barre_finale(nom);
            if (strcmp(nom, "..") == 0) {
                remonter_repertoire(repertoire);
                free(nom);
                continue;
            }
            nouveau_chemin = joindre_chemin_client(repertoire, nom);
            free(nom);
            if (nouveau_chemin == NULL ||
                strlen(nouveau_chemin) >= sizeof(repertoire)) {
                free(nouveau_chemin);
                return -1;
            }
            strcpy(repertoire, nouveau_chemin);
            free(nouveau_chemin);
            continue;
        }
        if (navigation == navigation_selection_multiple) {
            size_t *indices = NULL;
            size_t nombre_selectionnes = 0;
            size_t index;
            int resultat = 0;

            if (interface_selectionner_elements(
                    elements, nombre, &indices,
                    &nombre_selectionnes) != 0) {
                liberer_liste(elements, nombre);
                return 0;
            }
            for (index=0; index<nombre_selectionnes; ++index) {
                char *nom = strdup(elements[indices[index]]);
                char *chemin;

                if (nom == NULL) {
                    resultat = -1;
                    break;
                }
                enlever_barre_finale(nom);
                if (strcmp(nom, "..") == 0) {
                    free(nom);
                    continue;
                }
                chemin = joindre_chemin_client(repertoire, nom);
                free(nom);
                if (chemin == NULL ||
                    client_envoyer_fichier(socket_fd, chemin, mode,
                                           progression) != 0) {
                    free(chemin);
                    resultat = -1;
                    break;
                }
                free(chemin);
            }
            free(indices);
            liberer_liste(elements, nombre);
            return resultat;
        }

        {
            char *nom = strdup(elements[selection]);
            char *chemin;
            int resultat;

            liberer_liste(elements, nombre);
            if (nom == NULL) {
                return -1;
            }
            enlever_barre_finale(nom);
            if (strcmp(nom, "..") == 0) {
                remonter_repertoire(repertoire);
                free(nom);
                continue;
            }
            chemin = joindre_chemin_client(repertoire, nom);
            free(nom);
            if (chemin == NULL) {
                return -1;
            }
            resultat = client_envoyer_fichier(socket_fd, chemin, mode,
                                              progression);
            free(chemin);
            return resultat;
        }
    }
}

/* Demande un fichier distant puis le recoit dans la destination locale. */
static int client_telecharger(int socket_fd, const char *chemin_distant,
                              const char *destination,
                              contexte_progression *progression)
{
    unsigned char *reponse = NULL;
    size_t taille_reponse = 0;
    struct timespec debut;

    if (envoyer_requete_texte(socket_fd, message_telecharger,
                              chemin_distant) != 0 ||
        recevoir_reponse(socket_fd, &reponse, &taille_reponse) != 0) {
        free(reponse);
        return -1;
    }
    free(reponse);
    progression->mode = transfert_brut;
    (void)clock_gettime(CLOCK_MONOTONIC, &debut);
    progression->debut = debut;
    return transfert_recevoir(socket_fd, destination,
                              progression_transfert, progression);
}

/* Demande au serveur de supprimer le chemin distant indique. */
static int client_supprimer(int socket_fd, const char *chemin)
{
    unsigned char *reponse = NULL;
    size_t taille_reponse = 0;
    int resultat;

    if (envoyer_requete_texte(socket_fd, message_supprimer, chemin) != 0) {
        return -1;
    }
    resultat = recevoir_reponse(socket_fd, &reponse, &taille_reponse);
    free(reponse);
    return resultat;
}

/* Affiche et parcourt les dossiers distants sans telecharger leurs fichiers. */
static int client_lister_interactif(int socket_fd)
{
    char repertoire[PATH_MAX] = ".";

    for (;;) {
        char **elements = NULL;
        size_t nombre = 0;
        size_t selection = 0;
        resultat_navigation resultat;
        char *nom;
        char *nouveau_chemin;

        if (client_lister_serveur(socket_fd, repertoire,
                                  &elements, &nombre) != 0) {
            return -1;
        }
        if (strcmp(repertoire, ".") != 0 &&
            ajouter_element(&elements, &nombre, "..", true) != 0) {
            liberer_liste(elements, nombre);
            return -1;
        }
        resultat = interface_afficher_navigateur(
            navigation_serveur, repertoire, elements, nombre, &selection);
        if (resultat == navigation_annuler) {
            liberer_liste(elements, nombre);
            return 0;
        }
        if (resultat == navigation_selection_multiple || nombre == 0) {
            liberer_liste(elements, nombre);
            continue;
        }
        nom = strdup(elements[selection]);
        liberer_liste(elements, nombre);
        if (nom == NULL) {
            return -1;
        }
        if (resultat != navigation_entrer) {
            free(nom);
            continue;
        }
        enlever_barre_finale(nom);
        if (strcmp(nom, "..") == 0) {
            remonter_repertoire(repertoire);
            free(nom);
            continue;
        }
        nouveau_chemin = joindre_chemin_client(repertoire, nom);
        free(nom);
        if (nouveau_chemin == NULL ||
            strlen(nouveau_chemin) >= sizeof(repertoire)) {
            free(nouveau_chemin);
            return -1;
        }
        strcpy(repertoire, nouveau_chemin);
        free(nouveau_chemin);
    }
}

/* Execute le menu interactif et distribue les actions choisies. */
static int client_interactif(int socket_fd, bool ui_active)
{
    if (!ui_active) {
        return -1;
    }
    for (;;) {
        action_client action = interface_selectionner_action();
        int resultat = 0;

        if (action == action_quitter) {
            return 0;
        }
        if (action == action_lister) {
            resultat = client_lister_interactif(socket_fd);
            if (resultat != 0) {
                return -1;
            }
            continue;
        }
        if (action == action_envoyer ||
            action == action_envoyer_compresse) {
            contexte_progression progression;
            mode_compression mode = action == action_envoyer_compresse
                ? transfert_compresse : transfert_brut;

            memset(&progression, 0, sizeof(progression));
            progression.interface_active = true;
            resultat = client_envoyer_interactif(socket_fd, mode,
                                                 &progression);
        } else if (action == action_telecharger) {
            char destination[PATH_MAX];
            char **chemins = NULL;
            size_t nombre_chemins = 0;
            size_t index;
            contexte_progression progression;

            if (choisir_chemins_serveur(socket_fd, &chemins,
                                        &nombre_chemins) == 0 &&
                nombre_chemins > 0 &&
                interface_saisir_chemin_source(destination,
                                               sizeof(destination)) == 0) {
                struct stat informations_destination;

                if (nombre_chemins > 1 &&
                    (stat(destination, &informations_destination) != 0 ||
                     !S_ISDIR(informations_destination.st_mode))) {
                    resultat = -1;
                }
                memset(&progression, 0, sizeof(progression));
                progression.interface_active = true;
                for (index=0;
                     resultat==0 && index<nombre_chemins; ++index) {
                    if (client_telecharger(socket_fd, chemins[index],
                                           destination, &progression) != 0) {
                        resultat = -1;
                        break;
                    }
                }
            }
            liberer_liste(chemins, nombre_chemins);
        } else if (action == action_supprimer) {
            char **chemins = NULL;
            size_t nombre_chemins = 0;
            size_t index;

            if (choisir_chemins_serveur(socket_fd, &chemins,
                                        &nombre_chemins) == 0) {
                for (index=0; index<nombre_chemins; ++index) {
                    if (client_supprimer(socket_fd, chemins[index]) != 0) {
                        resultat = -1;
                        break;
                    }
                }
            }
            liberer_liste(chemins, nombre_chemins);
        }
        if (resultat != 0) {
            mvprintw(LINES - 1, 0, "Operation echouee. Appuyez sur une touche.");
            refresh();
            (void)getch();
            return -1;
        }
    }
}

/* Lance l'action configuree, en mode interactif ou depuis les options CLI. */
int client_executer(int socket_serveur, const options_client *options)
{
    int ui_active = 0;
    int resultat = 0;
    const char *terminal = getenv("TERM");

    if (options == NULL) {
        return -1;
    }
    if (isatty(STDIN_FILENO) && isatty(STDOUT_FILENO) &&
        terminal != NULL && terminal[0] != '\0') {
        ui_active = interface_initialiser() == 0;
    }
    if (options->action == action_interactif) {
        if (!ui_active) {
            fprintf(stderr, "Impossible d'initialiser ncurses\n");
            resultat = -1;
        } else {
            resultat = client_interactif(socket_serveur, true);
        }
    } else {
        size_t index;
        contexte_progression progression;

        memset(&progression, 0, sizeof(progression));
        progression.interface_active = ui_active != 0;
        if (options->action == action_envoyer) {
            resultat = client_envoyer_fichier(socket_serveur,
                                              options->chemin_source,
                                              options->mode_compression,
                                              &progression);
        } else if (options->action == action_telecharger) {
            struct stat informations_destination;

            if (options->nombre_chemins_distants > 1 &&
                (stat(options->chemin_source,
                      &informations_destination) != 0 ||
                 !S_ISDIR(informations_destination.st_mode))) {
                fprintf(stderr, "La destination doit etre un dossier existant "
                                "pour plusieurs telechargements\n");
                resultat = -1;
            }
            for (index=0; index<options->nombre_chemins_distants; ++index) {
                if (resultat != 0) {
                    break;
                }
                if (client_telecharger(socket_serveur,
                        options->chemins_distants[index],
                        options->chemin_source, &progression) != 0) {
                    resultat = -1;
                    break;
                }
            }
        } else if (options->action == action_supprimer) {
            for (index=0; index<options->nombre_chemins_distants; ++index) {
                if (client_supprimer(socket_serveur,
                        options->chemins_distants[index]) != 0) {
                    resultat = -1;
                    break;
                }
            }
        } else {
            resultat = -1;
        }
    }

    interface_terminer();
    if (resultat != 0) {
        fprintf(stderr, "Echec de l'operation client\n");
    }
    return resultat;
}
