#include <stdio.h>
#include <ncurses.h>
#include <form.h>
#include <string.h>

/*
Pour compiler :
gcc -o ui.exe ui.c -IC:/msys64/ucrt64/include/ncurses -lformw -lncursesw                                                                                                                     
./ui.exe 
*/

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

    /*Dimensions de la fenêtre*/
    int hauteur;
    if (LINES <= 30){
        hauteur = LINES - 2;
    }
    else if ((LINES > 30) && (LINES <= 30)){
        hauteur = 30;
    }
    else{
        hauteur = 30 + LINES/10;
    }

    int largeur;
    if (COLS <= 130){
        largeur = COLS - 5;
    }
    else if ((COLS > 130) && (COLS <= 180)){
        largeur = 130;
    }
    else{
        largeur = 130 + COLS/5;
    }

    /*Position de la fenêtre*/
    int win_y = (LINES - hauteur) / 2;
    int win_x = (COLS - largeur) / 2;

    /*Creation de la fenêtre*/
    WINDOW *win = newwin(hauteur, largeur, win_y, win_x);
    wattron(win, COLOR_PAIR(1)); // Activer la paire de couleurs
    box(win, 0, 0);
    wattroff(win, COLOR_PAIR(1)); // Activer la paire de couleurs

    WINDOW *win_form = derwin(win, hauteur-20, largeur-20, 15, 5);
    if (!win_form) printf("Erreur de creation fenetre form");
    box(win_form, 0, 0);

    char *title[] = {" ________ _________  ________        ___       ________    _______  ________       ",     
                     " |\\   ____\\\\___   ___\\\\   __  \\      |\\  \\     |\\   __  \\  /  ___  \\|\\   ____\\      ",
                     "\\ \\  \\__/\\|___ \\  \\_\\ \\  \\|\\  \\     \\ \\  \\    \\ \\  \\|\\  \\/__/|_/  /\\ \\  \\___|_     ",
                     " \\ \\   __\\    \\ \\  \\ \\ \\   ____\\     \\ \\  \\    \\ \\   ____\\__|//  / /\\ \\_____  \\    ",
                     "  \\ \\  \\_|     \\ \\  \\ \\ \\  \\___|      \\ \\  \\____\\ \\  \\___|   /  /_/__\\|____|\\  \\   ",
                     "   \\ \\__\\       \\ \\__\\ \\ \\__\\          \\ \\_______\\ \\__\\     |\\________\\____\\_\\  \\  ",
                     "    \\|__|        \\|__|  \\|__|           \\|_______|\\|__|      \\|_______|\\_________\\ ",
                     "                                                                       \\|_________| "};

    wattron(win, COLOR_PAIR(1)); // Activer la paire de couleurs
    for (int i = 1; i<=8; i++){
        mvwprintw(win, i, (largeur/2) - (strlen(title[i-1])/2), title[i-1]);
    }
    wattroff(win, COLOR_PAIR(1)); // Desactiver la paire de couleurs
    wattron(win, COLOR_PAIR(2)); // Activer la paire de couleurs
    mvwprintw(win, 10, (largeur/2) - (strlen("# TRANSFERT DE FICHIERS #")/2), "# TRANSFERT DE FICHIERS #");
    wattroff(win, COLOR_PAIR(2)); // Desactiver la paire de couleurs
    
    FIELD *fields[5];
    FORM *form;

    fields[0] = new_field(1, 20, 0, 17, 0, 0);
    fields[1] = new_field(1, 6, 1, 17, 0, 0);
    fields[2] = new_field(1, 20, 2, 17, 0, 0);
    fields[3] = new_field(1, 20, 3, 17, 0, 0);
    fields[4] = NULL;

    set_field_opts(fields[0], O_VISIBLE | O_ACTIVE | O_PUBLIC | O_EDIT);
	set_field_opts(fields[1], O_VISIBLE | O_ACTIVE | O_PUBLIC | O_EDIT);
	set_field_opts(fields[2], O_VISIBLE | O_ACTIVE | O_PUBLIC | O_EDIT);
	set_field_opts(fields[3], O_VISIBLE | O_ACTIVE | O_EDIT);

    set_field_back(fields[0], A_REVERSE);
    set_field_back(fields[1], A_REVERSE);
    set_field_back(fields[2], A_REVERSE);
    set_field_back(fields[3], A_REVERSE);

    form = new_form(fields);
    set_form_win(form, win_form);
    WINDOW *win_subform = derwin(win_form, hauteur-22, largeur-22, 1, 1);
    set_form_sub(form, win_subform);
    post_form(form);

    wattron(win_form, COLOR_PAIR(3)); // Activer la paire de couleurs
    mvwprintw(win_form, 1, 1, "SERVEUR : ");
    mvwprintw(win_form, 2, 1, "PORT : ");
    mvwprintw(win_form, 3, 1, "SOURCE : ");
    mvwprintw(win_form, 4, 1, "MOT DE PASSE : ");
    wattroff(win_form, COLOR_PAIR(3)); // Desactiver la paire de couleurs

    refresh();
    wrefresh(win);
    wrefresh(win_form);
                                                                
    int ch;

    while((ch = getch()) != 'x'){
        switch (ch){
            /*case KEY_ENTER:
                // Or the current field buffer won't be sync with what is displayed
                form_driver(form, REQ_VALIDATION);

                for (int i = 0; fields[i]; i++) {
                    printw("%s", field_buffer(fields[i], 0));
                }
                break;*/
            case KEY_UP: 
                form_driver(form, REQ_PREV_FIELD);
			    form_driver(form, REQ_END_LINE);
                break;
            case KEY_DOWN: 
                form_driver(form, REQ_NEXT_FIELD);
			    form_driver(form, REQ_END_LINE);
                break;
            case KEY_LEFT: 
                form_driver(form, REQ_PREV_CHAR);
                break;
            case KEY_RIGHT:
                form_driver(form, REQ_NEXT_CHAR);
                break;
            // Delete the char before cursor
            case KEY_BACKSPACE:
            case 127:
                form_driver(form, REQ_DEL_PREV);
                break;
            // Delete the char under the cursor
            case KEY_DC:
                form_driver(form, REQ_DEL_CHAR);
                break;
            default:
                form_driver(form,ch);
                break;
        }
        wrefresh(win_form);
    }
    refresh();
    wrefresh(win);
    wrefresh(win_form);

    getch(); //attend que une touche soit pressee
    endwin(); //restaure les paramètres du terminal

    return 0;
}