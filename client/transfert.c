#include <stdio.h>
#include <ncurses.h>
#include <stdlib.h>
#include <string.h>

void affiche_mario(WINDOW *win){
    char *mario_sprite1[] = {"	     ________        ",
                             "     _|        |____    ",
                             "    |_______________|   ",            
                             "   _|_   _|  | | |__    ",
                             "  | | | |_   |_|_   |_  ",
                             "  | |_|___|   _| |____| ",
                             "  |___|      |_______|  ",
                             "     _|____________|    ",
                             "   _|   | |   _|_____   ",
                             " _|     | |__| |     |_ ",
                             "|___   _|_    _|_   ___|",
                             "|   |_| |_|  |_| |_|   |",
                             "|    _|          |_    |",
                             "|___|      __      |___|",
                             "   _|_____|  |_____|_   ",
                             " _|     |       |    |_ ",
                             "|_______|       |______|"};
 
	char *mario_sprite1_mask[] = {"       RRRRRRRR         ",
                                  "     RR        RRRRR    ",
                                  "    RRRRRRRRRRRRRRRRR   ",
                                  "   YYW   YY  Y Y WWW    ",
                                  "  Y W W YY   YYYY   WW  ",
                                  "  Y WWWYYYY   YY YYYYWW ",
                                  "  YYYYW      YYYYYYYYY  ",
                                  "     YWWWWWWWWWWWWWW    ",
                                  "   YY   R R   RYYYYYY   ",
                                  " YY     R RRRR R     YY ",
                                  "YYYY   RRJ    JRR   YYYY",
                                  "W   YYR JJJ  JJJ RYY   W",
                                  "W    RR          RR    W",
                                  "WWWWR      RR      RWWWW",
                                  "   YRRRRRRR  RRRRRRRY   ",
                                  " YY     Y       Y    YY ",
                                  "YYYYYYYYY       YYYYYYYY"};

    char *mario_sprite2[] = {"	   __________",
                             "    _ _|          |___",
                             "    _| |________________|",
        "_|_   ____   _| |_| |___",
        "|   | |    | |_     ___  |_",
        "|_  |_| _  |___|   |_  |___|",
        "    |____|_|_________  |___|",
        "    _|  ___|_   _| |___|_",
        "    |  _|     | |___|     |",
        "    | |_|_    |           |",
        "    |_    |___|_         _|",
        "    |  _____  |_______|",
        "    |_|     |_      |",
        "    _   _|___    |_   _|",
        "| |_| |___|_____|_|",
        "|_        |_|   ",
        "    |_______|     "
    };
    char *mario_sprite2_mask[] = {
        "    RRRRRRRRRR",
        "    Y RR          RRRR",
        "    YY RRRRRRRRRRRRRRRRRR",
        "WYY   YYYY   YY YYY WWWW",
        "W   Y Y    Y YY     YYY  WW",
        "WW  YYY Y  YYYYY   YY  YWWWW",
        "    WWWWWYYYWWWWWWWWR  YYYYY",
        "    RR  WWWRW   RR RWWWWY",
        "    R  RW     W RRRRR     Y",
        "    R RRWW    W           Y",
        "    RR    WWWWWR         YY",
        "    R  RRRRR  RRRRRRRYY",
        "    RRR     RR      R",
        "    Y   YYRRR    RR   RR",
        "Y YYY RRRRRRYYYYRRR",
        "YY        RRR   ",
        "    YYYYYYYYY     ",
    };

    for (int i = 0; i < 17; i++){
        for (int j = 0; j<strlen(mario_sprite1[i]); j++){
            switch(mario_sprite1_mask[i][j]){
                case 'R':
                    wattron(win, COLOR_PAIR(6));
                    mvwaddch(win, 1+i, 5+j, mario_sprite1[i][j]);
                    wattroff(win, COLOR_PAIR(6));
                    break;
                case 'W':
                    wattron(win, COLOR_PAIR(5));
                    mvwaddch(win, 1+i, 5+j, mario_sprite1[i][j]);
                    wattroff(win, COLOR_PAIR(5));
                    break;
                case 'Y':
                    wattron(win, COLOR_PAIR(2));
                    mvwaddch(win, 1+i, 5+j, mario_sprite1[i][j]);
                    wattroff(win, COLOR_PAIR(2));
                    break;
                default:
                    mvwaddch(win, 1+i, 5+j, ' ');
            }
        }
    }
}


int main(){
    initscr(); //initialise ncurses
    cbreak(); //desactive le buffering de ligne
    noecho(); // empeche l'affichage des touches tappées
    start_color(); // Active la gestion des couleurs
    keypad(stdscr, TRUE);
    curs_set(0);
    nodelay(stdscr, TRUE);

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
    init_pair(5, COLOR_WHITE, COLOR_BLACK);
    init_pair(6, COLOR_RED, COLOR_BLACK);

    /*Dimensions de la fenêtre*/
    if (LINES < 26 || COLS < 120){
        printf("Veuillez redimmensionner le terminal (min.120*28)");
        endwin();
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
        endwin();
        return -1;
    };
    wattron(win, COLOR_PAIR(1) | A_BOLD); // Activer la paire de couleurs
    box(win, 0, 0);
    wattroff(win, COLOR_PAIR(1) | A_BOLD); // Activer la paire de couleurs

    WINDOW *loading_bar = derwin(win, 2, 57, hauteur - 3, (largeur - 57)/2);
    if (!loading_bar){
        printf("Erreur de creation fenetre");
        endwin();
        return -1;
    };
    int bytes_sent = 0;
    int total_bytes = 2563;
    double ratio = (double)bytes_sent / total_bytes;

    int bar_width = getmaxx(loading_bar) - 7;
    mvwaddch(loading_bar, 1, 0, '[');
    mvwaddch(loading_bar, 1,  getmaxx(loading_bar) - 6, ']');
    
    int loaded = ratio * bar_width;
    int progress = ratio * 100;

    mvwprintw(loading_bar, 1,  getmaxx(loading_bar) - 5, " %3d%%", progress);

    for (int i = 0; i < bar_width; i++){
        mvwaddch(loading_bar, 1, 1+i, '-');
    }
    mvwprintw(loading_bar, 0, (getmaxx(loading_bar) - strlen("Downloading ..."))/2, "Downloading ...");

    affiche_mario(win);

    refresh();
    wrefresh(win);
    wrefresh(loading_bar);

    

    int ch;

    while((ch = getch()) != 'q'){
        

        

        /*switch(ch){
            
        }*/

        for (int i = 0; i < bar_width; i++){
            if (i < loaded){
                mvwaddch(loading_bar, 1, 1+i, '#');
            }
            else{
                mvwaddch(loading_bar, 1, 1+i, '-');
            }
        }
        mvwprintw(loading_bar, 1,  getmaxx(loading_bar) - 5, " %3d%%", progress);

        if (ratio >= 1.0){
            mvwprintw(loading_bar, 0, (getmaxx(loading_bar) - strlen("Download complete !"))/2, "Download complete !");
            mvwprintw(loading_bar, 1,  getmaxx(loading_bar) - 5, " 100%%");
            wrefresh(loading_bar);
            napms(2000);
            break;
        }

        bytes_sent += 50;
        ratio = (double)bytes_sent / total_bytes;
        loaded = ratio * bar_width;
        progress = ratio * 100;

        napms(1000);
        refresh();
        wrefresh(win);
        wrefresh(loading_bar);
    }
    
    delwin(loading_bar);
    delwin(win);
    endwin(); //restaure les paramètres du terminal

    return 0;
}