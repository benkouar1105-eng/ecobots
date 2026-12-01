/*
 * console.h
 * Petite couche d'acces a la console : curseur, couleurs, pause, clavier.
 *
 * Sous Windows, elle s'appuie sur <windows.h> et <conio.h> (kbhit/getch).
 * Sous Linux/macOS, elle utilise les sequences ANSI et termios, ce qui
 * permet de compiler et tester le projet sur n'importe quelle machine.
 *
 * Si l'enseignant impose le module "affichage_console.h" fourni en cours,
 * il suffit de reecrire console.c avec ses fonctions : affichage.c et
 * main.c n'ont pas a changer.
 */
#ifndef CONSOLE_H
#define CONSOLE_H

/* Couleurs (numerotation de la console Windows) */
#define COULEUR_NOIR          0
#define COULEUR_BLEU          1
#define COULEUR_VERT_FONCE    2
#define COULEUR_CYAN_FONCE    3
#define COULEUR_ROUGE_FONCE   4
#define COULEUR_MAGENTA       5
#define COULEUR_JAUNE_FONCE   6
#define COULEUR_GRIS_CLAIR    7
#define COULEUR_GRIS          8
#define COULEUR_BLEU_CLAIR    9
#define COULEUR_VERT         10
#define COULEUR_CYAN         11
#define COULEUR_ROUGE        12
#define COULEUR_ROSE         13
#define COULEUR_JAUNE        14
#define COULEUR_BLANC        15

void initialiserConsole(void);     /* a appeler une fois au debut   */
void restaurerConsole(void);       /* a appeler une fois a la fin   */
void effacerEcran(void);
void allerA(int ligne, int colonne);
void changerCouleur(int couleur);
void couleurParDefaut(void);
void attendreMs(int ms);

int  toucheAppuyee(void);          /* equivalent de kbhit()         */
int  lireTouche(void);             /* equivalent de getch()         */

#endif
