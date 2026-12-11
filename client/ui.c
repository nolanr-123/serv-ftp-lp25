#include <stdio.h>
#include <ncurses.h>
#include <form.h>
#include <string.h>

/*
Pour compiler :
gcc -o ui.exe ui.c -IC:/msys64/ucrt64/include/ncurses -lformw -lncursesw                                                                                                                     
./ui.exe 
*/

void menu_driver(FORM *form, WINDOW *win_form){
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
}

int main(){
    initscr(); //initialise ncurses
    cbreak(); //desactive le buffering de ligne
    noecho(); // empeche l'affichage des touches tappées
    start_color(); // Active la gestion des couleurs
    keypad(stdscr, TRUE);

    char server[256]; // Adresse du serveur FTP
    uint16_t port;    // Port du serveur FTP
    char password[256]; // Mot de passe de connexion
    char source[1024];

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

    WINDOW *win_form = derwin(win, 6, largeur-20, 15, 10);
    if (!win_form){
        printf("Erreur de creation fenetre form");
        return -1;
    };

    char *title[] = {" ________ _________  ________        ___       ________    _______  ________       ",     
                     "|\\   ____\\\\___   ___\\\\   __  \\      |\\  \\     |\\   __  \\  /  ___  \\|\\   ____\\      ",
                     "\\ \\  \\__/\\|___ \\  \\_\\ \\  \\|\\  \\     \\ \\  \\    \\ \\  \\|\\  \\/__/|_/  /\\ \\  \\___|_     ",
                     " \\ \\   __\\    \\ \\  \\ \\ \\   ____\\     \\ \\  \\    \\ \\   ____\\__|//  / /\\ \\_____  \\    ",
                     "  \\ \\  \\_|     \\ \\  \\ \\ \\  \\___|      \\ \\  \\____\\ \\  \\___|   /  /_/__\\|____|\\  \\   ",
                     "   \\ \\__\\       \\ \\__\\ \\ \\__\\          \\ \\_______\\ \\__\\     |\\________\\____\\_\\  \\  ",
                     "    \\|__|        \\|__|  \\|__|           \\|_______|\\|__|      \\|_______|\\_________\\ ",
                     "                                                                       \\|_________| "};

    char *subtitle[] = {"    _ _     _____ ___    _   _  _ ___ ___ ___ ___ _____   ___  ___   ___ ___ ___ _  _ ___ ___ ___  ___     _ _   ",
                        "  _| | |_  |_   _| _ \\  /_\\ | \\| / __| __| __| _ \\_   _| |   \\| __| | __|_ _/ __| || |_ _| __| _ \\/ __|  _| | |_ ",
                        " |_  .  _|   | | |   / / _ \\| .` \\__ \\ _|| _||   / | |   | |) | _|  | _| | | (__| __ || || _||   /\\__ \\ |_  .  _|",
                        " |_     _|   |_| |_|_\\/_/ \\_\\_|\\_|___/_| |___|_|_\\ |_|   |___/|___| |_| |___\\___|_||_|___|___|_|_\\|___/ |_     _|",
                        "   |_|_|                                                                                                  |_|_|  ",};
    
    char *message[] = {"   ___  ___  ____________  _____  _______________    __________    _____________   ___  ______",
                       "  / _ \\/ _ \\/ __/ __/ __/ / __/ |/ /_  __/ __/ _ \\  /_  __/ __ \\  / __/_  __/ _ | / _ \\/_  __/",
                       " / ___/ , _/ _/_\\ \\_\\ \\  / _//    / / / / _// , _/   / / / /_/ / _\\ \\  / / / __ |/ , _/ / /   ",
                       "/_/  /_/|_/___/___/___/ /___/_/|_/ /_/ /___/_/|_|   /_/  \\____/ /___/ /_/ /_/ |_/_/|_| /_/    "};    
    
    wattron(win, COLOR_PAIR(2) | A_BOLD); // Activer la paire de couleurs
    for (int i = 1; i<=8; i++){
        mvwprintw(win, i, (largeur - (strlen(title[i-1])))/2, title[i-1]);
    }
    wattron(win, A_BOLD);
    for (int i = 1; i<=5; i++){
        mvwprintw(win, 9 + i, (largeur - strlen(subtitle[i-1]))/2, subtitle[i-1]);
    }
    wattroff(win, COLOR_PAIR(2)); // Desactiver la paire de couleurs

    wattron(win, COLOR_PAIR(1) |A_BOLD); // Activer la paire de couleurs
    for (int i = 4; i>=1; i--){
        mvwprintw(win, hauteur -i -1, (largeur - strlen(message[4-i]))/2, message[4-i]);
    }
    wattroff(win, COLOR_PAIR(1) | A_BOLD); // Desactiver la paire de couleurs
    
    
    FIELD *fields[5];
    FORM *form;
    wattron(win_form, COLOR_PAIR(3)); // Activer la paire de couleurs
    int form_x = getmaxx(win_form);

    fields[0] = new_field(1, 20, 0, form_x /2, 0, 0);
    fields[1] = new_field(1, 6, 1, form_x /2, 0, 0);
    fields[2] = new_field(1, 20, 2, form_x /2, 0, 0);
    fields[3] = new_field(1, 20, 3, form_x /2, 0, 0);
    fields[4] = NULL;

    set_field_opts(fields[0], O_VISIBLE | O_ACTIVE | O_PUBLIC | O_EDIT);
	set_field_opts(fields[1], O_VISIBLE | O_ACTIVE | O_PUBLIC | O_EDIT);
	set_field_opts(fields[2], O_VISIBLE | O_ACTIVE | O_PUBLIC | O_EDIT);
	set_field_opts(fields[3], O_VISIBLE | O_ACTIVE | O_EDIT);

    set_field_fore(fields[0], COLOR_PAIR(3));
    set_field_fore(fields[1], COLOR_PAIR(3));
    set_field_fore(fields[2], COLOR_PAIR(3));
    set_field_fore(fields[3], COLOR_PAIR(3));
    set_field_back(fields[0], A_UNDERLINE);
    set_field_back(fields[1], A_UNDERLINE);
    set_field_back(fields[2], A_UNDERLINE);
    set_field_back(fields[3], A_UNDERLINE);

    form = new_form(fields);
    set_form_win(form, win_form);
    WINDOW *win_subform = derwin(win_form, 4, largeur-22, 1, 1);
    set_form_sub(form, win_subform);
    post_form(form);

    wattron(win_form, COLOR_PAIR(3) | A_BOLD); // Activer la paire de couleurs
    mvwprintw(win_form, 1, (form_x/2 - strlen("SERVEUR        : ")-1) , "SERVEUR        : ");
    mvwprintw(win_form, 2, (form_x/2 - strlen("PORT           : ")-1) , "PORT           : ");
    mvwprintw(win_form, 3, (form_x/2 - strlen("SOURCE         : ")-1), "SOURCE         : ");
    mvwprintw(win_form, 4, (form_x/2 - strlen("MOT DE PASSE   : ")-1), "MOT DE PASSE   : ");
    wattroff(win_form, COLOR_PAIR(3) | A_BOLD); // Desactiver la paire de couleurs

    refresh();
    wrefresh(win);
    wrefresh(win_form);
                                                                
    menu_driver(form, win_form);
    
    refresh();
    wrefresh(win);
    wrefresh(win_form);

    unpost_form(form);
	free_form(form);
	free_field(fields[0]);
	free_field(fields[1]);
	free_field(fields[2]);
	free_field(fields[3]);
	delwin(win_subform);
	delwin(win_form);
    delwin(win);
    getch();
    endwin(); //restaure les paramètres du terminal

    return 0;
}