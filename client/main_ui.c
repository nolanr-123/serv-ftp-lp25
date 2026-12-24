#include <stdio.h>
#include <ncurses.h>
#include <stdlib.h>
#include <string.h>

/*
Pour compiler :
gcc -o main_ui.exe main_ui.c -IC:/msys64/ucrt64/include/ncurses -lncursesw                                                                                                                     
./main_ui.exe 
*/

void main_driver(){
    int ch;

    while((ch = getch()) != 'x'){
        switch (ch){
            case KEY_UP: 
                break;
            case KEY_DOWN: 
                break;
            case KEY_LEFT: 
                break;
            case KEY_RIGHT:
                break;
            default:
                break;
        }
        refresh();
    }
}

int main(){
    initscr(); //initialise ncurses
    cbreak(); //desactive le buffering de ligne
    noecho(); // empeche l'affichage des touches tappées
    start_color(); // Active la gestion des couleurs
    keypad(stdscr, TRUE);

    if (!has_colors()){
        endwin();
        printf("Votre terminal ne prends pas en charge les couleurs\n");
        return -1;
    }

    // Initialistation des couleurs
    init_pair(1, COLOR_MAGENTA, COLOR_BLACK); //texte violet, fond noir
    init_pair(2, COLOR_YELLOW, COLOR_BLACK); //texte jaune, fond noir
    init_pair(3, COLOR_CYAN, COLOR_BLACK); //texte cyan, fond noir
    init_pair(4, COLOR_GREEN, COLOR_BLACK);

    /*Dimensions de la fenêtre*/
    if (LINES < 26 || COLS < 120){
        printf("Veuillez redimmensionner le terminal (min.120*28)");
        return -1;
    }
    int hauteur, largeur;
    if (LINES <= 45){
        hauteur = 26;
    }
    else{
        hauteur = 26 + LINES/10;
    }

    if (COLS <= 140){
        largeur = 120;
    }
    else{
        largeur = 120 + COLS/5;
    }

    /*Position de la fenêtre*/
    int win_y = (LINES - hauteur) / 2;
    int win_x = (COLS - largeur) / 2;

    /*Creation de la fenêtre*/
    WINDOW *win = newwin(hauteur, largeur, win_y, win_x);
    if (!win){
        printf("Erreur de creation fenetre");
        return -1;
    };
    wattron(win, COLOR_PAIR(1) | A_BOLD); // Activer la paire de couleurs
    box(win, 0, 0);
    wattroff(win, COLOR_PAIR(1) | A_BOLD); // Activer la paire de couleurs

    WINDOW *win_local = derwin(win, hauteur - 12, largeur/2 - 4, 5, 2);
    if (!win_local){
        printf("Erreur de creation fenetre local");
        return -1;
    };
    wattron(win_local, COLOR_PAIR(3) | A_BOLD); // Activer la paire de couleurs
    box(win_local, 0, 0);
    wattroff(win_local, COLOR_PAIR(3) | A_BOLD);

    WINDOW *win_server = derwin(win, hauteur - 12, largeur/2 - 4, 5, largeur / 2 + 2);
    if (!win_server){
        printf("Erreur de creation fenetre server");
        return -1;
    };
    wattron(win_server, COLOR_PAIR(2) | A_BOLD); // Activer la paire de couleurs
    box(win_server, 0, 0);
    wattroff(win_server, COLOR_PAIR(2) | A_BOLD);

    
    char *localhost_title[] = {"   __   ____  ________   __   __ ______  __________",
                               "  / /  / __ \\/ ___/ _ | / /  / // / __ \\/ __/_  __/",
                               " / /__/ /_/ / /__/ __ |/ /__/ _  / /_/ /\\ \\  / /   ",
                               "/____/\\____/\\___/_/ |_/____/_//_/\\____/___/ /_/    "};
    
    char *server_title[] = {"   ___________ _   _________ ",
                            "  / __/ __/ _ \\ | / / __/ _ \\",
                            " _\\ \\/ _// , _/ |/ / _// , _/",
                            "/___/___/_/|_||___/___/_/|_| "};

    char *instructions[] = {"[FLECHES] bouger [ENTREE] ouvrir [ESPACE] choisir [TAB] changer de joueur",
                             "[U] envoyer [Z] envoyer compresse [D] telecharger [R] supprimer [Q] quitter"};
    
    wattron(win, COLOR_PAIR(3) | A_BOLD); // Activer la paire de couleurs
    for (int i = 1; i<=4; i++){
        mvwprintw(win, i, 3, localhost_title[i-1]);
    }
    wattroff(win, COLOR_PAIR(3) | A_BOLD);
    wattron(win, COLOR_PAIR(2) | A_BOLD); // Activer la paire de couleurs
    for (int i = 1; i<=4; i++){
        mvwprintw(win, i, (largeur - (strlen(server_title[i-1])) - 3), server_title[i-1]);
    }
    wattroff(win, COLOR_PAIR(2) | A_BOLD);

    wattron(win, COLOR_PAIR(1) | A_BOLD); // Activer la paire de couleurs
    for (int i = 1; i<=2; i++){
        mvwprintw(win, hauteur + i - 6,  ((largeur - (strlen(instructions[i-1]))) /2), instructions[i-1]);
    }
    wattroff(win, COLOR_PAIR(1) | A_BOLD);

    refresh();
    wrefresh(win);
    int taille_localfiles = 3;
    char *localfiles[3][2] = {{"[D] src/", "3"}, {"[F] test.txt", "3"}, {"[F] rapport.pdf", "3"}};

    int taille_serverfiles = 3;
    char *serverfiles[3][2] = {{"[D] ..", "2"}, {"[F] note.txt", "2"}, {"[D] dossier_test", "2"}};

    int active_window = 0;

    int highlight = 0;

    
    for (int i = 0; i < taille_localfiles; i++){
        if (i == highlight) wattron(win_local, A_REVERSE);
        wattron(win_local, COLOR_PAIR(atoi(localfiles[i][1])));
        mvwprintw(win_local, i+2, 3, localfiles[i][0]);
        wattroff(win_local, A_REVERSE | COLOR_PAIR(atoi(localfiles[i][1])));
    }
    for (int i = 0; i < taille_serverfiles; i++){
        wattron(win_server, COLOR_PAIR(atoi(serverfiles[i][1])));
        mvwprintw(win_server, i+2, 3, serverfiles[i][0]);
        wattroff(win_server, COLOR_PAIR(atoi(serverfiles[i][1])));
    }
    
    wrefresh(win);
    wrefresh(win_local);
    wrefresh(win_server);
    refresh();

    int ch;

    while((ch = getch()) != 'q'){

        switch (ch){
            case KEY_UP: 
                highlight--;
                if (highlight == -1) highlight = taille_localfiles - 1;
                break;
            case KEY_DOWN: 
                highlight++;
                if (highlight == 3) highlight = 0;
                break;
            case '\n' :
                // changement de dossier
                break;
            case '\t':
                if (active_window == 1){
                    active_window--;
                }
                else{
                    active_window++;
                }
                highlight = 0;
                break; 
            case ' ':
                if (active_window == 0){
                    if (strcmp(localfiles[highlight][1], "4") == 0) {
                        wattron(win_local, COLOR_PAIR(3));
                        localfiles[highlight][1] = "3";
                        mvwprintw(win_local, highlight + 2, 3, localfiles[highlight][0]);
                        wattroff(win_local, COLOR_PAIR(3));
                    }
                    else {
                        wattron(win_local, COLOR_PAIR(4));
                        localfiles[highlight][1] = "4";
                        mvwprintw(win_local, highlight + 2, 3, localfiles[highlight][0]);
                        wattroff(win_local, COLOR_PAIR(4));
                    }
                }
                else if (active_window == 1){
                    if (strcmp(serverfiles[highlight][1], "4") == 0) {
                        wattron(win_local, COLOR_PAIR(2));
                        serverfiles[highlight][1] = "2";
                        mvwprintw(win_server, highlight + 2, 3, serverfiles[highlight][0]);
                        wattroff(win_local, COLOR_PAIR(2));
                    }
                    else {
                        wattron(win_local, COLOR_PAIR(4));
                        serverfiles[highlight][1] = "4";
                        mvwprintw(win_server, highlight + 2, 3, serverfiles[highlight][0]);
                        wattroff(win_local, COLOR_PAIR(4));
                    }
                }
                break;
            default:
                break;
        }
        for (int i = 0; i<3; i++){
            if ((i == highlight) && (active_window == 0)) wattron(win_local, A_REVERSE);
            wattron(win_local, COLOR_PAIR(atoi(localfiles[i][1])));
            mvwprintw(win_local, i+2, 3, localfiles[i][0]);
            wattroff(win_local, A_REVERSE | COLOR_PAIR(atoi(localfiles[i][1])));

        }
        for (int i = 0; i < taille_serverfiles; i++){
            if ((i == highlight) && (active_window == 1)) wattron(win_server, A_REVERSE);
            wattron(win_server, COLOR_PAIR(atoi(serverfiles[i][1])));
            mvwprintw(win_server, i+2, 3, serverfiles[i][0]);
            wattroff(win_server, A_REVERSE | COLOR_PAIR(atoi(serverfiles[i][1])));
        }
        wrefresh(win_local);
        wrefresh(win_server);
        refresh();
    }

    delwin(win_server);
    delwin(win_local);
    delwin(win);
    endwin(); //restaure les paramètres du terminal

    return 0;
}