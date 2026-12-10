#include <stdio.h>
#include <ncurses.h>
#include <string.h>

/*
Pour compiler :
gcc -o ui.exe ui.c -IC:/msys64/ucrt64/include/ncurses -lncursesw                                                                                                                     
./ui.exe 
*/

int main(){

    initscr(); //initialise ncurses
    cbreak(); //desactive le buffering de ligne
    noecho(); // empeche l'affichage des touches tappées
    keypad(stdscr, TRUE);

    /*Dimensions de la fenêtre*/
    int hauteur;
    if (LINES <= 30){
        hauteur = LINES - 5;
    }
    else if ((LINES > 30) && (LINES <= 30)){
        hauteur = 30;
    }
    else{
        hauteur = 30 + LINES/10;
    }

    int largeur;
    if (COLS <= 130){
        largeur = COLS - 10;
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
    box(win, 0, 0);
    curs_set(1);
    refresh();
    
    mvwprintw(win, 1, (largeur/2) - (strlen("Hello ncurses !")/2), "Hello ncurses !");
    wrefresh(win);

    int ch;
    int y = win_y + 1, x = win_x + 1;
    while ((ch = getch()) != '\n'){
        switch (ch){
            case KEY_UP: 
                y = (y > win_y + 1) ? y - 1 : y;
                break;
            case KEY_DOWN: 
                y = (y < win_y + hauteur - 2) ? y + 1 : y;
                break;
            case KEY_LEFT: 
                x = (x > win_x + 1) ? x - 1 : x;
                break;
            case KEY_RIGHT:
                x = (x < win_x + largeur - 2) ? x + 1 : x;
                break;
            default:
                break;
        }
        move(y, x);
        refresh();
    }

    getch(); //attend que une touche soit pressee
    endwin(); //restaure les paramètres du terminal

    return 0;
}