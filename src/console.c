/*
 * console.c
 * Implementation de la couche console (voir console.h).
 */
#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L   /* pour nanosleep et select */
#endif
#include <stdio.h>
#include <stdlib.h>
#include "console.h"

#ifdef _WIN32
/* ======================= Version Windows ======================= */
#include <windows.h>
#include <conio.h>

void initialiserConsole(void)
{
    CONSOLE_CURSOR_INFO info;
    GetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info);
    info.bVisible = FALSE;              /* cache le curseur clignotant */
    SetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info);
}

void restaurerConsole(void)
{
    CONSOLE_CURSOR_INFO info;
    couleurParDefaut();
    GetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info);
    info.bVisible = TRUE;
    SetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info);
}

void effacerEcran(void)
{
    system("cls");
}

void allerA(int ligne, int colonne)
{
    COORD coord;
    coord.X = (SHORT)colonne;
    coord.Y = (SHORT)ligne;
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
}

void changerCouleur(int couleur)
{
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), (WORD)couleur);
}

void couleurParDefaut(void)
{
    changerCouleur(COULEUR_GRIS_CLAIR);
}

void attendreMs(int ms)
{
    Sleep(ms);
}

int toucheAppuyee(void)
{
    return _kbhit();
}

int lireTouche(void)
{
    return _getch();
}

#else
/* ==================== Version Linux / macOS ==================== */
#include <termios.h>
#include <unistd.h>
#include <sys/select.h>
#include <time.h>

static struct termios ancienTerminal;

void initialiserConsole(void)
{
    struct termios t;
    tcgetattr(STDIN_FILENO, &ancienTerminal);
    t = ancienTerminal;
    t.c_lflag &= ~(ICANON | ECHO);      /* lecture touche par touche */
    tcsetattr(STDIN_FILENO, TCSANOW, &t);
    printf("\033[?25l");                /* cache le curseur */
    fflush(stdout);
}

void restaurerConsole(void)
{
    couleurParDefaut();
    printf("\033[?25h");
    fflush(stdout);
    tcsetattr(STDIN_FILENO, TCSANOW, &ancienTerminal);
}

void effacerEcran(void)
{
    printf("\033[2J\033[H");
    fflush(stdout);
}

void allerA(int ligne, int colonne)
{
    printf("\033[%d;%dH", ligne + 1, colonne + 1);
}

void changerCouleur(int couleur)
{
    /* correspondance couleur Windows -> code ANSI */
    static const int ansi[16] = { 30, 34, 32, 36, 31, 35, 33, 37,
                                  90, 94, 92, 96, 91, 95, 93, 97 };
    printf("\033[%dm", ansi[couleur & 15]);
}

void couleurParDefaut(void)
{
    printf("\033[0m");
}

void attendreMs(int ms)
{
    struct timespec d;
    fflush(stdout);
    d.tv_sec = ms / 1000;
    d.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&d, NULL);
}

int toucheAppuyee(void)
{
    struct timeval tv = { 0, 0 };
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    return select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) > 0;
}

int lireTouche(void)
{
    unsigned char c;
    if (read(STDIN_FILENO, &c, 1) != 1)
        return 0;
    return c;
}
#endif
