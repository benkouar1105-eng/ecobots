/*
 * affichage.c
 * Module affichage : dessine la reserve, le panneau d'informations
 * et le bilan. Ne modifie jamais la simulation.
 */
#include <stdio.h>
#include "affichage.h"
#include "console.h"

/* Position de la grille et du panneau a l'ecran */
#define ECRAN_LIGNE_GRILLE    2   /* ligne ecran de la case (0, 0)   */
#define ECRAN_COLONNE_GRILLE  2   /* colonne ecran de la case (0, 0) */
#define ECRAN_COLONNE_INFOS  (ECRAN_COLONNE_GRILLE + LARGEUR + 4)

/* Affiche un caractere dans une couleur donnee. */
static void afficherCaractere(char car, int couleur)
{
    changerCouleur(couleur);
    putchar(car);
}

/* Affiche un obstacle selon son aspect. */
static void afficherObstacle(TypeDecor decor)
{
    switch (decor) {
        case DECOR_EAU:      afficherCaractere('~', COULEUR_BLEU);       break;
        case DECOR_ROCHER:   afficherCaractere('^', COULEUR_GRIS_CLAIR); break;
        case DECOR_BARRIERE: afficherCaractere('=', COULEUR_JAUNE_FONCE); break;
        default:             afficherCaractere('#', COULEUR_VERT_FONCE); break;
    }
}

/* Ecran d'accueil : choix du type de carte (la saisie est faite dans main). */
void afficherMenu(void)
{
    effacerEcran();
    changerCouleur(COULEUR_VERT);
    printf("\n   ===============================================\n");
    printf("     EcoBots - protection d'une reserve naturelle\n");
    printf("   ===============================================\n\n");
    couleurParDefaut();
    printf("   Un drone detecte les dechets, un robot les ramasse\n");
    printf("   et les rapporte au centre de collecte.\n\n");
    printf("   Objectif : collecter %d dechets en moins de %d tours.\n\n",
           OBJECTIF_COLLECTE, TOURS_MAX);
    printf("   Choix de la reserve :\n");
    printf("     1 - carte fixe\n");
    printf("     2 - carte generee aleatoirement\n");
    printf("     X - quitter\n\n");
    printf("   Votre choix : ");
    fflush(stdout);
}

/* Dessine une seule fois le cadre et le titre autour de la grille. */
void afficherCadre(void)
{
    int l, c;

    effacerEcran();
    changerCouleur(COULEUR_VERT);
    allerA(0, ECRAN_COLONNE_GRILLE);
    printf("EcoBots - reserve naturelle");

    changerCouleur(COULEUR_GRIS);
    allerA(ECRAN_LIGNE_GRILLE - 1, ECRAN_COLONNE_GRILLE - 1);
    putchar('+');
    for (c = 0; c < LARGEUR; c++) putchar('-');
    putchar('+');
    for (l = 0; l < HAUTEUR; l++) {
        allerA(ECRAN_LIGNE_GRILLE + l, ECRAN_COLONNE_GRILLE - 1);
        putchar('|');
        allerA(ECRAN_LIGNE_GRILLE + l, ECRAN_COLONNE_GRILLE + LARGEUR);
        putchar('|');
    }
    allerA(ECRAN_LIGNE_GRILLE + HAUTEUR, ECRAN_COLONNE_GRILLE - 1);
    putchar('+');
    for (c = 0; c < LARGEUR; c++) putchar('-');
    putchar('+');
    couleurParDefaut();
}

/* Dessine la grille : drone prioritaire sur le robot, robot prioritaire
 * sur le contenu de la case. Seuls les dechets detectes sont visibles. */
void afficherReserve(const Simulation *sim)
{
    int l, c;

    for (l = 0; l < HAUTEUR; l++) {
        allerA(ECRAN_LIGNE_GRILLE + l, ECRAN_COLONNE_GRILLE);
        for (c = 0; c < LARGEUR; c++) {
            if (l == sim->drone.pos.ligne && c == sim->drone.pos.colonne) {
                afficherCaractere('D', COULEUR_CYAN);
            } else if (l == sim->robot.pos.ligne
                       && c == sim->robot.pos.colonne) {
                afficherCaractere('R', COULEUR_JAUNE);
            } else {
                switch (sim->grille[l][c]) {
                    case OBSTACLE:
                        afficherObstacle(sim->decor[l][c]);
                        break;
                    case CENTRE:
                        afficherCaractere('C', COULEUR_ROUGE);
                        break;
                    case STATION:
                        afficherCaractere('S', COULEUR_BLEU_CLAIR);
                        break;
                    case DECHET:
                        if (sim->connu[l][c])
                            afficherCaractere('*', COULEUR_BLANC);
                        else
                            afficherCaractere('.', COULEUR_GRIS);
                        break;
                    default:
                        afficherCaractere('.', COULEUR_GRIS);
                        break;
                }
            }
        }
    }
    couleurParDefaut();
}

/* Affiche une jauge de batterie, en rouge sous le seuil d'alerte. */
static void afficherBatterie(int ligne, const char *nom, int niveau, int retourAuto)
{
    int batterie = pourcentageBatterie(niveau);
    int i, nbBarres = batterie / 10;

    allerA(ligne, ECRAN_COLONNE_INFOS);
    couleurParDefaut();
    printf("%-7s [", nom);
    changerCouleur(batterie < SEUIL_ALERTE ? COULEUR_ROUGE : COULEUR_VERT);
    for (i = 0; i < 10; i++)
        putchar(i < nbBarres ? '|' : ' ');
    couleurParDefaut();
    printf("] %3d%%", batterie);
    if (retourAuto) {
        changerCouleur(COULEUR_CYAN);
        printf(" AUTO  ");
        couleurParDefaut();
    } else if (batterie < SEUIL_ALERTE) {
        changerCouleur(COULEUR_ROUGE);
        printf(" ALERTE");
        couleurParDefaut();
    } else {
        printf("       ");
    }
}

/* Texte du dernier evenement de la simulation. */
static const char *texteEvenement(int evenement)
{
    switch (evenement) {
        case EVT_RAMASSAGE:     return "Dechet ramasse !";
        case EVT_ROBOT_PLEIN:   return "Robot plein : retour au centre";
        case EVT_DEPOT:         return "Chargement depose au centre";
        case EVT_BLOQUE:        return "Deplacement impossible";
        case EVT_BATTERIE_VIDE: return "Batterie vide : aller recharger";
        case EVT_RETOUR_AUTO:   return "Retour automatique a la recharge";
        case EVT_FIL:           return "Dechet attrape avec le fil !";
        case EVT_FIL_BLOQUE:    return "Fil disponible a 10 dechets";
        case EVT_FIL_ATTENTE:   return "Fil en cours de rechargement";
        case EVT_FIL_SANS_CIBLE:return "Aucun dechet repere pour le fil";
        default:                return "";
    }
}

/* Panneau d'informations a droite de la grille. */
void afficherInfos(const Simulation *sim)
{
    int x = ECRAN_COLONNE_INFOS;
    int y = ECRAN_LIGNE_GRILLE;

    couleurParDefaut();
    allerA(y,      x); printf("Tour              : %4d / %d", sim->nbTours, TOURS_MAX);
    allerA(y + 1,  x); printf("Dechets collectes : %3d / %d",
                              sim->nbCollectes, OBJECTIF_COLLECTE);
    allerA(y + 2,  x); printf("Dechets detectes  : %3d", sim->nbDetectes);
    allerA(y + 3,  x); printf("A ramasser        : %3d",
                              compterDechetsARamasser(sim));
    allerA(y + 4,  x); printf("Charge du robot   : %d / %d",
                              sim->robot.charge, CAPACITE_ROBOT);

    afficherBatterie(y + 6, "Drone", sim->drone.batterie, sim->drone.retourAuto);
    afficherBatterie(y + 7, "Robot", sim->robot.batterie, sim->robot.retourAuto);

    allerA(y + 8, x);
    if (!filDebloque(sim))
        printf("Fil (F) : bloque, %d/%d collectes  ", sim->nbCollectes, SEUIL_FIL);
    else if (sim->robot.attenteFil > 0)
        printf("Fil (F) : recharge %d.%d s           ",
               sim->robot.attenteFil / 10, sim->robot.attenteFil % 10);
    else
        printf("Fil (F) : pret                     ");

    allerA(y + 9,  x); changerCouleur(COULEUR_JAUNE);
    printf("%-34s", texteEvenement(sim->evenement));
    couleurParDefaut();

    allerA(y + 11, x); printf("Touches :");
    allerA(y + 12, x); printf("  Z Q S D : drone (haut/gauche/bas/droite)");
    allerA(y + 13, x); printf("  I J K L : robot (haut/gauche/bas/droite)");
    allerA(y + 14, x); printf("  F       : lancer le fil du robot");
    allerA(y + 15, x); printf("  X       : quitter");

    allerA(y + 17, x); printf("Legende :");
    allerA(y + 18, x);
    afficherCaractere('D', COULEUR_CYAN);       couleurParDefaut(); printf(" drone  ");
    afficherCaractere('R', COULEUR_JAUNE);      couleurParDefaut(); printf(" robot  ");
    afficherCaractere('*', COULEUR_BLANC);      couleurParDefaut(); printf(" dechet");
    allerA(y + 19, x);
    afficherCaractere('C', COULEUR_ROUGE);      couleurParDefaut(); printf(" centre ");
    afficherCaractere('S', COULEUR_BLEU_CLAIR); couleurParDefaut(); printf(" station ");
    afficherCaractere('#', COULEUR_VERT_FONCE); couleurParDefaut(); printf(" foret");
    allerA(y + 20, x);
    afficherCaractere('~', COULEUR_BLEU);       couleurParDefaut(); printf(" eau    ");
    afficherCaractere('^', COULEUR_GRIS_CLAIR); couleurParDefaut(); printf(" rochers ");
    afficherCaractere('=', COULEUR_JAUNE_FONCE); couleurParDefaut(); printf(" barriere");
    fflush(stdout);
}

/* Bilan affiche a la fin de la simulation. */
void afficherBilan(const Simulation *sim)
{
    allerA(ECRAN_LIGNE_GRILLE + HAUTEUR + 2, 0);
    changerCouleur(COULEUR_VERT);
    printf("  ===== Fin de la simulation =====\n");
    couleurParDefaut();
    switch (sim->raisonFin) {
        case FIN_OBJECTIF:
            printf("  Bravo : objectif de %d dechets atteint !\n",
                   OBJECTIF_COLLECTE);
            break;
        case FIN_TOURS:
            printf("  Temps ecoule : %d tours effectues.\n", TOURS_MAX);
            break;
        case FIN_PANNE:
            printf("  Le robot est en panne de batterie loin d'une station.\n");
            break;
        default:
            printf("  Simulation arretee par l'utilisateur.\n");
            break;
    }
    printf("  Tours joues            : %d\n", sim->nbTours);
    printf("  Dechets detectes       : %d\n", sim->nbDetectes);
    printf("  Dechets collectes      : %d\n", sim->nbCollectes);
    printf("  Dechets restants       : %d (dont %d dans le robot)\n",
           sim->nbPresents, sim->robot.charge);
    printf("  Deplacements du drone  : %d\n", sim->drone.nbDeplacements);
    printf("  Deplacements du robot  : %d\n", sim->robot.nbDeplacements);
    fflush(stdout);
}

/* Propose de rejouer apres le bilan. */
void afficherRejouer(void)
{
    changerCouleur(COULEUR_JAUNE);
    printf("\n  R : rejouer    autre touche : quitter\n");
    couleurParDefaut();
    fflush(stdout);
}

/* Pause entre deux tours. */
void attendre(int ms)
{
    attendreMs(ms);
}
