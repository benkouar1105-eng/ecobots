/*
 * affichage_graphique.c
 * Affichage graphique d'EcoBots avec la bibliotheque raylib.
 *
 * Principe de raylib : a chaque image (60 par seconde), on efface l'ecran
 * puis on redessine tout entre BeginDrawing() et EndDrawing().
 * Ici, tout est dessine avec des formes simples (rectangles, cercles,
 * triangles, lignes) : aucune image externe n'est necessaire.
 *
 * On dessine d'abord sur un ecran "virtuel" (une RenderTexture2D) qui a
 * les memes proportions que la fenetre. La zone de jeu (ZONE_LARGEUR x
 * ZONE_HAUTEUR) est centree dessus avec une Camera2D, puis l'ecran
 * virtuel est agrandi pour remplir toute la fenetre, plein ecran compris.
 *
 * Ce module ne modifie jamais la simulation (const Simulation *).
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "raylib.h"
#include "affichage_graphique.h"

/* Position de la grille et du panneau dans la zone de jeu */
#define GRILLE_X     24
#define GRILLE_Y     84
#define PANNEAU_X   (GRILLE_X + LARGEUR * TAILLE_CASE + 24)
#define PANNEAU_Y    GRILLE_Y
#define PANNEAU_L   (ZONE_LARGEUR - PANNEAU_X - 24)
#define PANNEAU_H   (HAUTEUR * TAILLE_CASE)

/* Couleurs du jeu */
#define C_FOND        (Color){ 18, 28, 24, 255 }
#define C_HERBE       (Color){ 92, 164, 72, 255 }
#define C_SOUS_BOIS   (Color){ 52, 112, 50, 255 }
#define C_EAU         (Color){ 46, 116, 196, 255 }
#define C_EAU_CLAIRE  (Color){ 120, 180, 235, 255 }
#define C_SABLE       (Color){ 222, 204, 150, 255 }
#define C_BOIS        (Color){ 125, 82, 45, 255 }
#define C_BOIS_CLAIR  (Color){ 170, 120, 70, 255 }
#define C_ROCHE       (Color){ 128, 128, 134, 255 }
#define C_PANNEAU     (Color){ 24, 34, 44, 235 }
#define C_TEXTE       (Color){ 230, 236, 240, 255 }
#define C_TEXTE_DOUX  (Color){ 150, 165, 175, 255 }
#define C_ACCENT      (Color){ 96, 200, 120, 255 }
#define C_CYAN        (Color){ 60, 200, 230, 255 }
#define C_ORANGE      (Color){ 240, 170, 50, 255 }
#define C_ROUGE       (Color){ 235, 70, 60, 255 }

/* Effets visuels : petites particules et textes flottants */
#define NB_PARTICULES 160
#define NB_TEXTES      12

typedef struct {
    Vector2 pos, vitesse;
    float vie, vieMax, taille;
    Color couleur;
} Particule;

typedef struct {
    Vector2 pos;
    float vie;
    char texte[24];
    Color couleur;
} TexteFlottant;

/* Etat de l'affichage (uniquement de l'affichage, pas de la simulation) */
static RenderTexture2D ecran;              /* ecran virtuel                 */
static int ecranL = 0, ecranH = 0;         /* sa taille                     */
static float decalX = 0, decalY = 0;       /* position de la zone de jeu    */
static Vector2 droneAffiche, robotAffiche; /* positions lissees des engins  */
static int positionsInitialisees = 0;
static int skinDrone = 0, skinRobot = 0;
static Particule particules[NB_PARTICULES];
static TexteFlottant textes[NB_TEXTES];
static int ancienneCharge = 0, anciensCollectes = 0, anciensDetectes = 0;
static int choixClavier = 0;               /* bouton selectionne au clavier */

/* ------------------------------------------------------------------ */
/* Outils                                                               */
/* ------------------------------------------------------------------ */

/* Nombre pseudo-aleatoire fixe pour une case : donne un peu de variete
 * (teinte de l'herbe, forme des arbres) sans changer d'une image a
 * l'autre. */
static int hachage(int l, int c)
{
    unsigned int h = (unsigned int)(l * 73856093) ^ (unsigned int)(c * 19349663);
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    h ^= h >> 15;
    return (int)(h & 0x7fffffff);
}

/* Coin superieur gauche d'une case a l'ecran */
static float caseX(int c) { return (float)(GRILLE_X + c * TAILLE_CASE); }
static float caseY(int l) { return (float)(GRILLE_Y + l * TAILLE_CASE); }

/* Centre d'une case a l'ecran */
static Vector2 centreCase(Position p)
{
    Vector2 v;
    v.x = caseX(p.colonne) + TAILLE_CASE / 2.0f;
    v.y = caseY(p.ligne) + TAILLE_CASE / 2.0f;
    return v;
}

/* Teinte legerement modifiee d'une couleur */
static Color varier(Color base, int variation)
{
    Color r = base;
    int d = variation % 17 - 8;
    r.r = (unsigned char)(base.r + d < 0 ? 0 : (base.r + d > 255 ? 255 : base.r + d));
    r.g = (unsigned char)(base.g + d < 0 ? 0 : (base.g + d > 255 ? 255 : base.g + d));
    r.b = (unsigned char)(base.b + d < 0 ? 0 : (base.b + d > 255 ? 255 : base.b + d));
    return r;
}

/* Texte centre horizontalement autour de x */
static void texteCentre(const char *texte, int x, int y, int taille, Color couleur)
{
    DrawText(texte, x - MeasureText(texte, taille) / 2, y, taille, couleur);
}

/* Adapte la taille de l'ecran virtuel aux proportions de la fenetre :
 * la zone de jeu garde sa taille, on ajoute des marges sur les cotes ou
 * en haut et en bas. Ainsi l'image remplit toute la fenetre. */
static void ajusterEcran(void)
{
    int fl = GetScreenWidth(), fh = GetScreenHeight();
    int l = ZONE_LARGEUR, h = ZONE_HAUTEUR;

    if (fl <= 0 || fh <= 0)
        return;
    if ((float)fl / fh < (float)ZONE_LARGEUR / ZONE_HAUTEUR)
        h = ZONE_LARGEUR * fh / fl;        /* fenetre plus haute : marges en haut/bas */
    else
        l = ZONE_HAUTEUR * fl / fh;        /* fenetre plus large : marges a gauche/droite */

    if (l != ecranL || h != ecranH) {
        if (ecranL > 0)
            UnloadRenderTexture(ecran);
        ecran = LoadRenderTexture(l, h);
        SetTextureFilter(ecran.texture, TEXTURE_FILTER_BILINEAR);
        ecranL = l;
        ecranH = h;
    }
    decalX = (ecranL - ZONE_LARGEUR) / 2.0f;
    decalY = (ecranH - ZONE_HAUTEUR) / 2.0f;
}

/* Camera qui place la zone de jeu au centre de l'ecran virtuel */
static Camera2D cameraZone(void)
{
    Camera2D cam = { 0 };
    cam.offset = (Vector2){ decalX, decalY };
    cam.zoom = 1.0f;
    return cam;
}

/* Position de la souris dans la zone de jeu */
static Vector2 sourisZone(void)
{
    Vector2 s = GetMousePosition();
    float e = (float)GetScreenWidth() / ecranL;
    s.x = s.x / e - decalX;
    s.y = s.y / e - decalY;
    return s;
}

/* Copie l'ecran virtuel dans toute la fenetre */
static void afficherEcranVirtuel(void)
{
    Rectangle source = { 0, 0, (float)ecranL, -(float)ecranH };
    Rectangle dest = { 0, 0, (float)GetScreenWidth(), (float)GetScreenHeight() };

    BeginDrawing();
    ClearBackground(BLACK);
    DrawTexturePro(ecran.texture, source, dest, (Vector2){ 0, 0 }, 0.0f, WHITE);
    EndDrawing();
}

/* Fond des marges autour de la zone de jeu : prairie sombre */
static void dessinerFondMarges(void)
{
    int l, c;
    ClearBackground(C_FOND);
    for (l = 0; l < ecranH / 48 + 1; l++)
        for (c = 0; c < ecranL / 48 + 1; c++)
            DrawRectangle(c * 48, l * 48, 48, 48,
                          ((l + c) % 2) ? (Color){ 20, 32, 27, 255 } : (Color){ 17, 27, 23, 255 });
}

/* ------------------------------------------------------------------ */
/* Fenetre                                                              */
/* ------------------------------------------------------------------ */

void ouvrirFenetre(int pleinEcran)
{
    int moniteur, largeur, hauteur;
    float e;

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(ZONE_LARGEUR, ZONE_HAUTEUR, "EcoBots - protection d'une reserve naturelle");
    SetExitKey(KEY_NULL);          /* Echap est gere par le programme */
    SetTargetFPS(60);

    /* en fenetre : 85 % de l'ecran, centree */
    moniteur = GetCurrentMonitor();
    largeur = GetMonitorWidth(moniteur);
    hauteur = GetMonitorHeight(moniteur);
    if (largeur > 0 && hauteur > 0) {
        e = 0.85f * largeur / ZONE_LARGEUR;
        if (0.85f * hauteur / ZONE_HAUTEUR < e)
            e = 0.85f * hauteur / ZONE_HAUTEUR;
        SetWindowSize((int)(ZONE_LARGEUR * e), (int)(ZONE_HAUTEUR * e));
        SetWindowPosition((largeur - (int)(ZONE_LARGEUR * e)) / 2,
                          (hauteur - (int)(ZONE_HAUTEUR * e)) / 2);
    }
    if (pleinEcran)
        changerPleinEcran(1);
    ajusterEcran();
}

/* Plein ecran "sans bordure" : la fenetre prend tout l'ecran, sans
 * changer la resolution (plus fiable que le plein ecran exclusif). */
void changerPleinEcran(int pleinEcran)
{
    if (pleinEcran != IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE))
        ToggleBorderlessWindowed();
}

void fermerFenetre(void)
{
    if (ecranL > 0)
        UnloadRenderTexture(ecran);
    CloseWindow();
}

int fenetreFermee(void)
{
    return WindowShouldClose();
}

/* Remet l'affichage a zero avant une nouvelle partie */
void preparerPartie(const Reglages *reglages)
{
    int i;
    skinDrone = reglages->skinDrone;
    skinRobot = reglages->skinRobot;
    positionsInitialisees = 0;
    ancienneCharge = anciensCollectes = anciensDetectes = 0;
    for (i = 0; i < NB_PARTICULES; i++) particules[i].vie = 0;
    for (i = 0; i < NB_TEXTES; i++) textes[i].vie = 0;
}

/* ------------------------------------------------------------------ */
/* Dessin des cases                                                     */
/* ------------------------------------------------------------------ */

/* Herbe avec quelques brins */
static void dessinerHerbe(int l, int c)
{
    int h = hachage(l, c);
    float x = caseX(c), y = caseY(l);
    Color fonce = varier(C_HERBE, h);
    int i;

    DrawRectangle((int)x, (int)y, TAILLE_CASE, TAILLE_CASE, fonce);
    fonce.r -= 22; fonce.g -= 30; fonce.b -= 18;
    for (i = 0; i < 3; i++) {
        float bx = x + 4 + (h >> (i * 4)) % (TAILLE_CASE - 8);
        float by = y + 6 + (h >> (i * 5 + 2)) % (TAILLE_CASE - 10);
        DrawLineEx((Vector2){ bx, by + 5 }, (Vector2){ bx - 2, by }, 1.5f, fonce);
        DrawLineEx((Vector2){ bx, by + 5 }, (Vector2){ bx + 2, by + 1 }, 1.5f, fonce);
    }
    if (h % 23 == 0)   /* petite fleur de temps en temps */
        DrawCircle((int)x + 8 + h % 16, (int)y + 8 + (h >> 3) % 16, 2,
                   (h % 2) ? (Color){ 250, 230, 90, 255 } : RAYWHITE);
}

/* Arbre vu de dessus : ombre, feuillage, reflet */
static void dessinerArbre(int l, int c)
{
    int h = hachage(l, c);
    float cx = caseX(c) + TAILLE_CASE / 2.0f + (h % 7 - 3);
    float cy = caseY(l) + TAILLE_CASE / 2.0f + ((h >> 3) % 7 - 3);
    float r = 13.0f + (h >> 6) % 5;
    Color feuillage = varier((Color){ 38, 120, 52, 255 }, h >> 2);

    DrawRectangle((int)caseX(c), (int)caseY(l), TAILLE_CASE, TAILLE_CASE,
                  varier(C_SOUS_BOIS, h));
    DrawCircleV((Vector2){ cx + 4, cy + 5 }, r, Fade(BLACK, 0.30f));
    DrawCircleV((Vector2){ cx, cy }, r, ColorBrightness(feuillage, -0.25f));
    DrawCircleV((Vector2){ cx - 2, cy - 2 }, r - 3, feuillage);
    DrawCircleV((Vector2){ cx - 5, cy - 5 }, r / 2.5f, ColorBrightness(feuillage, 0.25f));
}

/* Retourne 1 si la case voisine (l, c) a le meme decor */
static int memeDecor(const Simulation *sim, int l, int c, TypeDecor d)
{
    return estDansGrille(l, c) && sim->grille[l][c] == OBSTACLE
           && sim->decor[l][c] == d;
}

/* Eau animee avec rives de sable */
static void dessinerEau(const Simulation *sim, int l, int c, float temps)
{
    int x = (int)caseX(c), y = (int)caseY(l);
    int i;

    DrawRectangle(x, y, TAILLE_CASE, TAILLE_CASE, C_EAU);
    /* vagues : petites lignes qui ondulent avec le temps */
    for (i = 0; i < 2; i++) {
        float phase = temps * 2.0f + c * 0.8f + l * 1.3f + i * 2.0f;
        float vx = x + 6 + 10 * i + 3 * sinf(phase);
        float vy = y + 9 + 12 * i;
        DrawLineEx((Vector2){ vx, vy }, (Vector2){ vx + 8, vy }, 2.0f,
                   Fade(C_EAU_CLAIRE, 0.45f + 0.25f * sinf(phase)));
    }
    /* rives : bande de sable du cote des cases qui ne sont pas de l'eau */
    if (!memeDecor(sim, l - 1, c, DECOR_EAU)) DrawRectangle(x, y, TAILLE_CASE, 4, C_SABLE);
    if (!memeDecor(sim, l + 1, c, DECOR_EAU)) DrawRectangle(x, y + TAILLE_CASE - 4, TAILLE_CASE, 4, C_SABLE);
    if (!memeDecor(sim, l, c - 1, DECOR_EAU)) DrawRectangle(x, y, 4, TAILLE_CASE, C_SABLE);
    if (!memeDecor(sim, l, c + 1, DECOR_EAU)) DrawRectangle(x + TAILLE_CASE - 4, y, 4, TAILLE_CASE, C_SABLE);
}

/* Rochers : deux ou trois blocs gris avec ombre et reflet */
static void dessinerRocher(int l, int c)
{
    int h = hachage(l, c);
    float x = caseX(c), y = caseY(l);
    int i, nb = 2 + h % 2;

    dessinerHerbe(l, c);
    for (i = 0; i < nb; i++) {
        float rx = x + 9 + (h >> (i * 3)) % 14;
        float ry = y + 10 + (h >> (i * 4 + 1)) % 12;
        float r = 6.0f + (h >> (i * 2 + 5)) % 5;
        Color roche = varier(C_ROCHE, h >> i);
        DrawCircleV((Vector2){ rx + 3, ry + 3 }, r, Fade(BLACK, 0.30f));
        DrawCircleV((Vector2){ rx, ry }, r, ColorBrightness(roche, -0.2f));
        DrawCircleV((Vector2){ rx - 1, ry - 1 }, r - 1.5f, roche);
        DrawCircleV((Vector2){ rx - r / 3, ry - r / 3 }, r / 3, ColorBrightness(roche, 0.35f));
    }
}

/* Barriere en bois : poteaux et deux traverses, orientee selon ses
 * voisines (horizontale ou verticale). */
static void dessinerBarriere(const Simulation *sim, int l, int c)
{
    float x = caseX(c), y = caseY(l);
    float m = TAILLE_CASE / 2.0f;
    int horizontal = memeDecor(sim, l, c - 1, DECOR_BARRIERE)
                     || memeDecor(sim, l, c + 1, DECOR_BARRIERE)
                     || !(memeDecor(sim, l - 1, c, DECOR_BARRIERE)
                          || memeDecor(sim, l + 1, c, DECOR_BARRIERE));

    dessinerHerbe(l, c);
    if (horizontal) {
        DrawRectangle((int)x, (int)(y + m - 5) + 3, TAILLE_CASE, 3, Fade(BLACK, 0.25f));
        DrawRectangle((int)x, (int)(y + m + 3) + 3, TAILLE_CASE, 3, Fade(BLACK, 0.25f));
        DrawRectangle((int)x, (int)(y + m - 6), TAILLE_CASE, 4, C_BOIS_CLAIR);
        DrawRectangle((int)x, (int)(y + m + 2), TAILLE_CASE, 4, C_BOIS_CLAIR);
        DrawRectangle((int)(x + 2), (int)(y + m - 9), 6, 18, C_BOIS);
        DrawRectangle((int)(x + TAILLE_CASE - 8), (int)(y + m - 9), 6, 18, C_BOIS);
    } else {
        DrawRectangle((int)(x + m - 5) + 3, (int)y, 3, TAILLE_CASE, Fade(BLACK, 0.25f));
        DrawRectangle((int)(x + m - 6), (int)y, 4, TAILLE_CASE, C_BOIS_CLAIR);
        DrawRectangle((int)(x + m + 2), (int)y, 4, TAILLE_CASE, C_BOIS_CLAIR);
        DrawRectangle((int)(x + m - 9), (int)(y + 2), 18, 6, C_BOIS);
        DrawRectangle((int)(x + m - 9), (int)(y + TAILLE_CASE - 8), 18, 6, C_BOIS);
    }
}

/* Centre de collecte : batiment avec toit et symbole de recyclage */
static void dessinerCentre(int l, int c, float temps)
{
    float x = caseX(c), y = caseY(l);
    Vector2 m = { x + TAILLE_CASE / 2.0f, y + TAILLE_CASE / 2.0f };

    DrawCircleV(m, 26 + 3 * sinf(temps * 3), Fade((Color){ 255, 90, 70, 255 }, 0.18f));
    DrawRectangle((int)x - 4, (int)y - 4, TAILLE_CASE + 8, TAILLE_CASE + 8, (Color){ 160, 160, 150, 255 });
    DrawRectangle((int)x + 1, (int)y + 1, TAILLE_CASE + 6, TAILLE_CASE + 6, Fade(BLACK, 0.3f));
    DrawRectangleRounded((Rectangle){ x - 1, y - 1, TAILLE_CASE + 2, TAILLE_CASE + 2 }, 0.2f, 6,
                         (Color){ 200, 70, 55, 255 });
    DrawRectangle((int)x + 3, (int)y + 3, TAILLE_CASE - 6, 6, (Color){ 230, 110, 90, 255 });
    /* trois fleches en triangle (symbole de recyclage simplifie) */
    DrawTriangle((Vector2){ m.x, m.y - 9 }, (Vector2){ m.x - 9, m.y + 7 },
                 (Vector2){ m.x + 9, m.y + 7 }, RAYWHITE);
    DrawTriangle((Vector2){ m.x, m.y - 3 }, (Vector2){ m.x - 4, m.y + 4 },
                 (Vector2){ m.x + 4, m.y + 4 }, (Color){ 200, 70, 55, 255 });
    texteCentre("CENTRE", (int)m.x, (int)y - 18, 10, RAYWHITE);
}

/* Station de recharge : socle sombre et eclair jaune qui pulse */
static void dessinerStation(int l, int c, float temps)
{
    float x = caseX(c), y = caseY(l);
    Vector2 m = { x + TAILLE_CASE / 2.0f, y + TAILLE_CASE / 2.0f };
    float pulse = 0.5f + 0.5f * sinf(temps * 4);

    dessinerHerbe(l, c);
    DrawCircleV(m, 18 + 2 * pulse, Fade((Color){ 255, 220, 60, 255 }, 0.15f + 0.15f * pulse));
    DrawRectangleRounded((Rectangle){ x + 3, y + 3, TAILLE_CASE - 6, TAILLE_CASE - 6 }, 0.3f, 6,
                         (Color){ 40, 48, 60, 255 });
    DrawRectangleRoundedLinesEx((Rectangle){ x + 3, y + 3, TAILLE_CASE - 6, TAILLE_CASE - 6 }, 0.3f, 6,
                                2.0f, (Color){ 255, 220, 60, 255 });
    /* eclair */
    DrawTriangle((Vector2){ m.x + 3, m.y - 10 }, (Vector2){ m.x - 6, m.y + 2 },
                 (Vector2){ m.x + 1, m.y + 2 }, (Color){ 255, 220, 60, 255 });
    DrawTriangle((Vector2){ m.x - 1, m.y - 2 }, (Vector2){ m.x - 3, m.y + 10 },
                 (Vector2){ m.x + 6, m.y - 2 }, (Color){ 255, 220, 60, 255 });
}

/* Dechet detecte : bouteille, canette ou sac, avec un cercle d'alerte */
static void dessinerDechet(int l, int c, float temps)
{
    int h = hachage(l, c);
    float x = caseX(c), y = caseY(l);
    Vector2 m = { x + TAILLE_CASE / 2.0f, y + TAILLE_CASE / 2.0f };
    float pulse = 0.5f + 0.5f * sinf(temps * 5 + h);

    dessinerHerbe(l, c);
    DrawRing(m, 11 + 2 * pulse, 13 + 2 * pulse, 0, 360, 24, Fade((Color){ 255, 70, 60, 255 }, 0.7f));
    DrawEllipse((int)m.x + 2, (int)m.y + 6, 8, 3, Fade(BLACK, 0.3f));
    switch (h % 3) {
        case 0:   /* bouteille en plastique */
            DrawRectangleRounded((Rectangle){ m.x - 3, m.y - 6, 7, 13 }, 0.5f, 4, (Color){ 90, 170, 230, 230 });
            DrawRectangle((int)m.x - 1, (int)m.y - 9, 3, 3, (Color){ 30, 90, 200, 255 });
            DrawRectangle((int)m.x - 2, (int)m.y - 3, 1, 7, Fade(WHITE, 0.6f));
            break;
        case 1:   /* canette */
            DrawRectangleRounded((Rectangle){ m.x - 4, m.y - 6, 8, 12 }, 0.3f, 4, (Color){ 210, 40, 40, 255 });
            DrawRectangle((int)m.x - 4, (int)m.y - 6, 8, 2, LIGHTGRAY);
            DrawRectangle((int)m.x - 4, (int)m.y - 1, 8, 2, RAYWHITE);
            break;
        default:  /* sac plastique */
            DrawCircleV((Vector2){ m.x, m.y + 1 }, 6, (Color){ 235, 235, 230, 255 });
            DrawCircleV((Vector2){ m.x - 2, m.y - 1 }, 3, WHITE);
            DrawTriangle((Vector2){ m.x, m.y - 9 }, (Vector2){ m.x - 3, m.y - 4 },
                         (Vector2){ m.x + 3, m.y - 4 }, (Color){ 215, 215, 210, 255 });
            break;
    }
}

/* ------------------------------------------------------------------ */
/* Dessin des engins (avec leurs skins)                                 */
/* ------------------------------------------------------------------ */

const char *nomSkinRobot(int skin)
{
    switch (skin) {
        case 1:  return "Commando";
        case 2:  return "Neon";
        default: return "Chantier";
    }
}

const char *nomSkinDrone(int skin)
{
    switch (skin) {
        case 1:  return "Furtif";
        case 2:  return "Abeille";
        default: return "Eclaireur";
    }
}

/* Robot de collecte vu de dessus : chenilles, carrosserie, benne.
 * echelle permet de le dessiner en grand dans les menus. */
static void dessinerRobotSkin(Vector2 p, int charge, float temps, int skin, float echelle)
{
    Color carrosserie, cabine, chenille, detail;
    float k = echelle, vibration = sinf(temps * 30) * 0.4f * k;
    int i;

    switch (skin) {
        case 1:  /* Commando : kaki, taches de camouflage */
            carrosserie = (Color){ 96, 112, 60, 255 };  cabine = (Color){ 40, 50, 30, 255 };
            chenille = (Color){ 30, 32, 28, 255 };      detail = (Color){ 70, 82, 44, 255 };
            break;
        case 2:  /* Neon : blanc, lumieres bleues */
            carrosserie = (Color){ 235, 240, 245, 255 }; cabine = (Color){ 20, 30, 50, 255 };
            chenille = (Color){ 40, 44, 60, 255 };       detail = C_CYAN;
            break;
        default: /* Chantier : jaune */
            carrosserie = (Color){ 240, 180, 30, 255 }; cabine = (Color){ 60, 90, 120, 255 };
            chenille = (Color){ 40, 40, 44, 255 };      detail = (Color){ 40, 40, 40, 255 };
            break;
    }

    if (skin == 2)   /* halo lumineux */
        DrawCircleV(p, 22 * k, Fade(C_CYAN, 0.15f + 0.08f * sinf(temps * 4)));
    DrawEllipse((int)(p.x + 3 * k), (int)(p.y + 5 * k), 15 * k, 13 * k, Fade(BLACK, 0.35f));
    /* chenilles */
    DrawRectangleRounded((Rectangle){ p.x - 14 * k, p.y - 12 * k, 6 * k, 24 * k }, 0.4f, 4, chenille);
    DrawRectangleRounded((Rectangle){ p.x + 8 * k, p.y - 12 * k, 6 * k, 24 * k }, 0.4f, 4, chenille);
    for (i = 0; i < 5; i++) {
        float y = p.y + (-10 + i * 5) * k + vibration;
        DrawLineEx((Vector2){ p.x - 14 * k, y }, (Vector2){ p.x - 8 * k, y }, k, (Color){ 90, 90, 95, 255 });
        DrawLineEx((Vector2){ p.x + 8 * k, y }, (Vector2){ p.x + 14 * k, y }, k, (Color){ 90, 90, 95, 255 });
    }
    /* carrosserie */
    DrawRectangleRounded((Rectangle){ p.x - 9 * k, p.y - 11 * k, 18 * k, 22 * k }, 0.35f, 6, carrosserie);
    if (skin == 1) {
        DrawCircleV((Vector2){ p.x - 4 * k, p.y - 2 * k }, 3 * k, detail);
        DrawCircleV((Vector2){ p.x + 4 * k, p.y + 6 * k }, 2.5f * k, detail);
    }
    if (skin == 0) {   /* bandes de chantier */
        for (i = 0; i < 3; i++)
            DrawLineEx((Vector2){ p.x - 8 * k + i * 6 * k, p.y + 10 * k },
                       (Vector2){ p.x - 4 * k + i * 6 * k, p.y + 6 * k }, 2 * k, detail);
    }
    DrawRectangleRounded((Rectangle){ p.x - 6 * k, p.y - 10 * k, 12 * k, 6 * k }, 0.4f, 4, cabine);
    DrawRectangle((int)(p.x - 5 * k), (int)(p.y - 9 * k), (int)(4 * k), (int)(2 * k), Fade(WHITE, 0.6f));
    if (skin == 2) {
        DrawRectangle((int)(p.x - 9 * k), (int)(p.y - 1 * k), (int)(18 * k), (int)(1.5f * k), C_CYAN);
    }
    /* benne : une case par dechet transporte */
    for (i = 0; i < CAPACITE_ROBOT; i++) {
        Color c = (i < charge) ? (Color){ 70, 200, 90, 255 } : (Color){ 60, 50, 30, 255 };
        DrawRectangle((int)(p.x + (-7 + i * 5) * k), (int)(p.y + 1 * k), (int)(4 * k), (int)(7 * k), c);
    }
}

/* Drone vu de dessus : ombre au sol, 4 bras, helices qui tournent */
static void dessinerDroneSkin(Vector2 p, float temps, int skin, float echelle)
{
    float k = echelle;
    float flottement = 2.0f * sinf(temps * 3) * k;
    Vector2 corps = { p.x, p.y - 6 * k + flottement };
    Color bras, coque, oeil;
    int i;

    switch (skin) {
        case 1:  bras = (Color){ 20, 20, 24, 255 }; coque = (Color){ 30, 30, 34, 255 }; oeil = C_ROUGE; break;
        case 2:  bras = (Color){ 40, 30, 10, 255 }; coque = (Color){ 250, 200, 40, 255 }; oeil = (Color){ 30, 20, 0, 255 }; break;
        default: bras = (Color){ 50, 55, 60, 255 }; coque = (Color){ 40, 44, 52, 255 }; oeil = C_CYAN; break;
    }

    DrawEllipse((int)(p.x + 6 * k), (int)(p.y + 8 * k), 13 * k, 6 * k, Fade(BLACK, 0.25f));
    for (i = 0; i < 4; i++) {
        float angle = PI / 4 + i * PI / 2;
        float a = temps * 25 + i;
        Vector2 bout = { corps.x + 12 * k * cosf(angle), corps.y + 12 * k * sinf(angle) };
        DrawLineEx(corps, bout, 3.0f * k, bras);
        if (skin == 2) {   /* ailes d'abeille translucides */
            DrawEllipse((int)bout.x, (int)bout.y, 8 * k, 5 * k,
                        Fade((Color){ 220, 240, 255, 255 }, 0.35f + 0.15f * sinf(temps * 40 + i)));
        } else {
            DrawCircleV(bout, 7 * k, Fade((Color){ 200, 220, 230, 255 }, 0.35f));
            DrawLineEx((Vector2){ bout.x - 7 * k * cosf(a), bout.y - 7 * k * sinf(a) },
                       (Vector2){ bout.x + 7 * k * cosf(a), bout.y + 7 * k * sinf(a) }, 2.0f * k,
                       (Color){ 230, 240, 245, 220 });
        }
        DrawCircleV(bout, 2 * k, (Color){ 30, 30, 30, 255 });
    }
    if (skin == 1) {   /* coque en losange */
        DrawTriangle((Vector2){ corps.x, corps.y - 9 * k }, (Vector2){ corps.x - 8 * k, corps.y },
                     (Vector2){ corps.x + 8 * k, corps.y }, coque);
        DrawTriangle((Vector2){ corps.x - 8 * k, corps.y }, (Vector2){ corps.x, corps.y + 9 * k },
                     (Vector2){ corps.x + 8 * k, corps.y }, coque);
        DrawCircleV(corps, 2.5f * k, oeil);
    } else {
        DrawCircleV(corps, 7 * k, coque);
        if (skin == 2) {   /* rayures noires */
            DrawRectangle((int)(corps.x - 6 * k), (int)(corps.y - 2 * k), (int)(12 * k), (int)(2 * k), oeil);
            DrawRectangle((int)(corps.x - 5 * k), (int)(corps.y + 2 * k), (int)(10 * k), (int)(2 * k), oeil);
        } else {
            DrawCircleV(corps, 5 * k, oeil);
        }
        DrawCircleV((Vector2){ corps.x - 1.5f * k, corps.y - 1.5f * k }, 2 * k, Fade(WHITE, 0.8f));
    }
    /* petit feu clignotant */
    if (fmodf(temps, 1.0f) < 0.15f)
        DrawCircleV((Vector2){ corps.x, corps.y + 8 * k }, 2 * k, (skin == 1) ? C_ROUGE : C_ACCENT);
}

/* ------------------------------------------------------------------ */
/* Effets visuels                                                       */
/* ------------------------------------------------------------------ */

/* Lance nb particules autour de p */
static void eclater(Vector2 p, int nb, Color couleur, float force)
{
    int i, n = 0;
    for (i = 0; i < NB_PARTICULES && n < nb; i++) {
        if (particules[i].vie <= 0) {
            float angle = (rand() % 628) / 100.0f;
            float v = force * (0.3f + (rand() % 100) / 100.0f);
            particules[i].pos = p;
            particules[i].vitesse = (Vector2){ v * cosf(angle), v * sinf(angle) - force * 0.3f };
            particules[i].vieMax = particules[i].vie = 0.5f + (rand() % 60) / 100.0f;
            particules[i].taille = 2.0f + rand() % 3;
            particules[i].couleur = couleur;
            n++;
        }
    }
}

/* Affiche un texte qui monte et disparait */
static void texteFlottant(Vector2 p, const char *texte, Color couleur)
{
    int i;
    for (i = 0; i < NB_TEXTES; i++) {
        if (textes[i].vie <= 0) {
            textes[i].pos = p;
            textes[i].vie = 1.2f;
            snprintf(textes[i].texte, sizeof(textes[i].texte), "%s", texte);
            textes[i].couleur = couleur;
            return;
        }
    }
}

/* Repere ce qui a change dans la simulation pour lancer des effets */
static void detecterEffets(const Simulation *sim)
{
    Color confettis[4] = { { 255, 220, 60, 255 }, { 96, 200, 120, 255 },
                           { 60, 200, 230, 255 }, { 255, 110, 90, 255 } };
    char texte[24];
    int i;

    if (sim->robot.charge > ancienneCharge) {
        Vector2 p = (sim->robot.animFil > 0) ? centreCase(sim->robot.cibleFil) : robotAffiche;
        eclater(p, 18, (Color){ 120, 255, 140, 255 }, 90);
        texteFlottant((Vector2){ p.x, p.y - 20 }, "+1", (Color){ 120, 255, 140, 255 });
    }
    if (sim->nbCollectes > anciensCollectes) {
        Vector2 c = centreCase(sim->centre);
        for (i = 0; i < 4; i++)
            eclater(c, 12, confettis[i], 160);
        sprintf(texte, "+%d au centre", sim->nbCollectes - anciensCollectes);
        texteFlottant((Vector2){ c.x, c.y - 30 }, texte, (Color){ 255, 220, 60, 255 });
    }
    if (sim->nbDetectes > anciensDetectes) {
        eclater(droneAffiche, 10, C_CYAN, 60);
        texteFlottant((Vector2){ droneAffiche.x, droneAffiche.y - 34 }, "Dechet repere !", C_CYAN);
    }
    ancienneCharge = sim->robot.charge;
    anciensCollectes = sim->nbCollectes;
    anciensDetectes = sim->nbDetectes;
}

/* Fait vivre et dessine les particules et les textes */
static void dessinerEffets(float dt)
{
    int i;
    for (i = 0; i < NB_PARTICULES; i++) {
        Particule *q = &particules[i];
        if (q->vie > 0) {
            q->vie -= dt;
            q->pos.x += q->vitesse.x * dt;
            q->pos.y += q->vitesse.y * dt;
            q->vitesse.y += 220 * dt;           /* gravite */
            DrawCircleV(q->pos, q->taille, Fade(q->couleur, q->vie / q->vieMax));
        }
    }
    for (i = 0; i < NB_TEXTES; i++) {
        TexteFlottant *t = &textes[i];
        if (t->vie > 0) {
            int l = MeasureText(t->texte, 20);
            t->vie -= dt;
            t->pos.y -= 30 * dt;
            DrawText(t->texte, (int)t->pos.x - l / 2 + 2, (int)t->pos.y + 2, 20, Fade(BLACK, t->vie * 0.5f));
            DrawText(t->texte, (int)t->pos.x - l / 2, (int)t->pos.y, 20,
                     Fade(t->couleur, t->vie > 1 ? 1 : t->vie));
        }
    }
}

/* ------------------------------------------------------------------ */
/* Panneau d'informations                                               */
/* ------------------------------------------------------------------ */

/* Barre de progression avec titre et valeur */
static void barre(int x, int y, int l, float ratio, Color couleur)
{
    if (ratio < 0) ratio = 0;
    if (ratio > 1) ratio = 1;
    DrawRectangleRounded((Rectangle){ (float)x, (float)y, (float)l, 14 }, 0.5f, 6, (Color){ 50, 62, 74, 255 });
    if (ratio > 0)
        DrawRectangleRounded((Rectangle){ (float)x, (float)y, l * ratio, 14 }, 0.5f, 6, couleur);
}

/* Jauge de batterie : verte, orange, puis rouge clignotante sous l'alerte */
static void jaugeBatterie(int x, int y, int l, const char *nom, int niveau, int retourAuto, float temps)
{
    int batterie = pourcentageBatterie(niveau);
    Color c = (batterie >= 50) ? C_ACCENT
            : (batterie >= SEUIL_ALERTE) ? (Color){ 240, 170, 50, 255 }
            : (Color){ 235, 70, 60, 255 };
    char texte[32];

    DrawText(nom, x, y, 18, C_TEXTE);
    if (retourAuto) {
        int lt = MeasureText("RETOUR AUTO", 14);
        DrawRectangleRounded((Rectangle){ (float)x + 66, (float)y - 1, (float)lt + 14, 20 }, 0.5f, 6,
                             (Color){ 60, 200, 230, 255 });
        DrawText("RETOUR AUTO", x + 73, y + 3, 14, (Color){ 20, 30, 40, 255 });
    }
    sprintf(texte, "%d %%", batterie);
    DrawText(texte, x + l - MeasureText(texte, 18), y, 18, c);
    if (batterie < SEUIL_ALERTE && fmodf(temps, 0.8f) < 0.4f)
        c = Fade(c, 0.4f);
    barre(x, y + 24, l, batterie / 100.0f, c);
}

/* Message du dernier evenement */
static const char *texteEvenement(int evenement, Color *couleur)
{
    *couleur = C_TEXTE_DOUX;
    switch (evenement) {
        case EVT_RAMASSAGE:     *couleur = C_ACCENT; return "Dechet ramasse !";
        case EVT_ROBOT_PLEIN:   *couleur = (Color){ 240, 170, 50, 255 }; return "Robot plein : au centre !";
        case EVT_DEPOT:         *couleur = C_ACCENT; return "Depot au centre reussi";
        case EVT_BLOQUE:        *couleur = (Color){ 240, 170, 50, 255 }; return "Passage bloque";
        case EVT_BATTERIE_VIDE: *couleur = (Color){ 235, 70, 60, 255 }; return "Batterie vide : rechargez";
        case EVT_RETOUR_AUTO:   *couleur = (Color){ 60, 200, 230, 255 }; return "Retour auto a la recharge";
        case EVT_FIL:           *couleur = (Color){ 60, 200, 230, 255 }; return "Attrape avec le fil !";
        case EVT_FIL_BLOQUE:    *couleur = C_TEXTE_DOUX; return "Fil : 10 dechets requis";
        case EVT_FIL_ATTENTE:   *couleur = (Color){ 240, 170, 50, 255 }; return "Fil en recharge";
        case EVT_FIL_SANS_CIBLE:*couleur = (Color){ 240, 170, 50, 255 }; return "Aucun dechet repere";
        default:                return "Pilotez le drone";
    }
}

static void dessinerPanneau(const Simulation *sim, float temps)
{
    int x = PANNEAU_X + 18, y = PANNEAU_Y + 16, l = PANNEAU_L - 36;
    int i;
    char texte[64];
    Color couleurMsg;
    const char *msg;

    DrawRectangleRounded((Rectangle){ PANNEAU_X, PANNEAU_Y, PANNEAU_L, PANNEAU_H }, 0.04f, 8, C_PANNEAU);

    /* mission */
    DrawText("MISSION", x, y, 14, C_TEXTE_DOUX);
    sprintf(texte, "%d / %d dechets", sim->nbCollectes, OBJECTIF_COLLECTE);
    DrawText(texte, x, y + 20, 22, C_TEXTE);
    barre(x, y + 50, l, sim->nbCollectes / (float)OBJECTIF_COLLECTE, C_ACCENT);

    /* statistiques */
    y += 84;
    DrawText("RESERVE", x, y, 14, C_TEXTE_DOUX);
    sprintf(texte, "Detectes : %d", sim->nbDetectes);
    DrawText(texte, x, y + 22, 18, C_TEXTE);
    sprintf(texte, "A ramasser : %d", compterDechetsARamasser(sim));
    DrawText(texte, x, y + 46, 18, C_TEXTE);

    /* batteries */
    y += 84;
    DrawText("BATTERIES", x, y, 14, C_TEXTE_DOUX);
    jaugeBatterie(x, y + 22, l, "Drone", sim->drone.batterie, sim->drone.retourAuto, temps);
    jaugeBatterie(x, y + 70, l, "Robot", sim->robot.batterie, sim->robot.retourAuto, temps);

    /* benne du robot */
    y += 126;
    DrawText("BENNE (plus lourd = plus lent)", x, y, 14, C_TEXTE_DOUX);
    for (i = 0; i < CAPACITE_ROBOT; i++) {
        Rectangle r = { (float)(x + i * 56), (float)(y + 22), 48, 30 };
        DrawRectangleRounded(r, 0.3f, 6, (i < sim->robot.charge) ? C_ACCENT : (Color){ 50, 62, 74, 255 });
    }

    /* fil de recuperation (extension 4) */
    y += 64;
    if (!filDebloque(sim)) {
        sprintf(texte, "FIL (F) : %d / %d dechets", sim->nbCollectes, SEUIL_FIL);
        DrawText(texte, x, y, 16, C_TEXTE_DOUX);
        barre(x, y + 22, l, sim->nbCollectes / (float)SEUIL_FIL, (Color){ 120, 130, 140, 255 });
    } else if (sim->robot.attenteFil > 0) {
        DrawText("FIL (F) : recharge...", x, y, 16, (Color){ 240, 170, 50, 255 });
        barre(x, y + 22, l, 1.0f - sim->robot.attenteFil / (float)ATTENTE_FIL,
              (Color){ 240, 170, 50, 255 });
    } else {
        DrawText("FIL (F) : PRET !", x, y, 16, (Color){ 60, 200, 230, 255 });
        barre(x, y + 22, l, 1.0f, (Color){ 60, 200, 230, 255 });
    }

    /* evenement */
    y += 48;
    msg = texteEvenement(sim->evenement, &couleurMsg);
    DrawRectangleRounded((Rectangle){ (float)x - 6, (float)y, (float)l + 12, 36 }, 0.3f, 6, (Color){ 36, 48, 60, 255 });
    DrawText(msg, x + 4, y + 10, 16, couleurMsg);

    /* commandes */
    y += 54;
    DrawText("COMMANDES", x, y, 14, C_TEXTE_DOUX);
    DrawText("Drone : Z Q S D ou fleches", x, y + 22, 16, C_TEXTE);
    DrawText("Robot : I J K L    Fil : F", x, y + 44, 16, C_TEXTE);
    DrawText("Pause : Echap   Plein ecran : F11", x, y + 66, 16, C_TEXTE);

    /* legende */
    y += 96;
    DrawText("LEGENDE", x, y, 14, C_TEXTE_DOUX);
    DrawRectangle(x, y + 22, 14, 14, (Color){ 200, 70, 55, 255 });
    DrawText("Centre", x + 22, y + 21, 16, C_TEXTE);
    DrawRectangle(x + 120, y + 22, 14, 14, (Color){ 255, 220, 60, 255 });
    DrawText("Recharge", x + 142, y + 21, 16, C_TEXTE);
    DrawCircle(x + 7, y + 53, 7, (Color){ 255, 70, 60, 255 });
    DrawText("Dechet repere", x + 22, y + 45, 16, C_TEXTE);
}

/* ------------------------------------------------------------------ */
/* Scene de jeu                                                         */
/* ------------------------------------------------------------------ */

/* Dessine la reserve, les engins, la barre du haut et le panneau */
static void dessinerScene(const Simulation *sim, float dt)
{
    float temps = (float)GetTime();
    float lissage = 1.0f - expf(-dt * 16.0f);
    Vector2 cibleDrone = centreCase(sim->drone.pos);
    Vector2 cibleRobot = centreCase(sim->robot.pos);
    int l, c;
    char texte[64];

    /* deplacement fluide des engins vers leur case */
    if (!positionsInitialisees) {
        droneAffiche = cibleDrone;
        robotAffiche = cibleRobot;
        positionsInitialisees = 1;
    }
    droneAffiche.x += (cibleDrone.x - droneAffiche.x) * lissage;
    droneAffiche.y += (cibleDrone.y - droneAffiche.y) * lissage;
    robotAffiche.x += (cibleRobot.x - robotAffiche.x) * lissage;
    robotAffiche.y += (cibleRobot.y - robotAffiche.y) * lissage;

    /* barre du haut */
    DrawText("EcoBots", GRILLE_X, 18, 44, C_TEXTE);
    DrawText("Protection d'une reserve naturelle", GRILLE_X + 200, 34, 20, C_ACCENT);
    sprintf(texte, "Tour %d / %d", sim->nbTours, TOURS_MAX);
    DrawText(texte, GRILLE_X + LARGEUR * TAILLE_CASE - MeasureText(texte, 24), 30, 24, C_TEXTE);

    /* cadre de la reserve */
    DrawRectangle(GRILLE_X - 6, GRILLE_Y - 6, LARGEUR * TAILLE_CASE + 12,
                  HAUTEUR * TAILLE_CASE + 12, (Color){ 70, 52, 34, 255 });

    /* cases */
    for (l = 0; l < HAUTEUR; l++) {
        for (c = 0; c < LARGEUR; c++) {
            switch (sim->grille[l][c]) {
                case OBSTACLE:
                    switch (sim->decor[l][c]) {
                        case DECOR_EAU:      dessinerEau(sim, l, c, temps); break;
                        case DECOR_ROCHER:   dessinerRocher(l, c);          break;
                        case DECOR_BARRIERE: dessinerBarriere(sim, l, c);   break;
                        default:             dessinerArbre(l, c);           break;
                    }
                    break;
                case STATION:
                    dessinerStation(l, c, temps);
                    break;
                case DECHET:
                    if (sim->connu[l][c])
                        dessinerDechet(l, c, temps);
                    else
                        dessinerHerbe(l, c);   /* dechet pas encore detecte */
                    break;
                default:
                    dessinerHerbe(l, c);
                    break;
            }
        }
    }
    /* le centre deborde sur les cases voisines : on le dessine apres */
    dessinerCentre(sim->centre.ligne, sim->centre.colonne, temps);

    /* zone de detection du drone (sa case et les 8 voisines) */
    {
        Rectangle zone = { droneAffiche.x - 1.5f * TAILLE_CASE, droneAffiche.y - 1.5f * TAILLE_CASE,
                           3.0f * TAILLE_CASE, 3.0f * TAILLE_CASE };
        float finX = zone.x + zone.width, finY = zone.y + zone.height;
        /* on ne deborde pas de la grille quand le drone est au bord */
        if (zone.x < GRILLE_X) zone.x = GRILLE_X;
        if (zone.y < GRILLE_Y) zone.y = GRILLE_Y;
        if (finX > GRILLE_X + LARGEUR * TAILLE_CASE) finX = GRILLE_X + LARGEUR * TAILLE_CASE;
        if (finY > GRILLE_Y + HAUTEUR * TAILLE_CASE) finY = GRILLE_Y + HAUTEUR * TAILLE_CASE;
        zone.width = finX - zone.x;
        zone.height = finY - zone.y;
        DrawRectangleRec(zone, Fade((Color){ 120, 220, 255, 255 }, 0.12f));
        DrawRectangleLinesEx(zone, 2.0f, Fade((Color){ 120, 220, 255, 255 }, 0.6f));
    }

    /* fil lance par le robot (extension 4) : une corde avec un crochet */
    if (sim->robot.animFil > 0) {
        Vector2 cible = centreCase(sim->robot.cibleFil);
        float alpha = sim->robot.animFil / (float)DUREE_ANIM_FIL;
        DrawLineEx(robotAffiche, cible, 4.0f, Fade((Color){ 60, 40, 20, 255 }, alpha));
        DrawLineEx(robotAffiche, cible, 2.0f, Fade((Color){ 230, 200, 120, 255 }, alpha));
        DrawRing(cible, 7, 10, 0, 360, 20, Fade((Color){ 60, 200, 230, 255 }, alpha));
    }

    dessinerRobotSkin(robotAffiche, sim->robot.charge, temps, skinRobot, 1.0f);
    dessinerDroneSkin(droneAffiche, temps, skinDrone, 1.0f);

    /* etiquette au-dessus d'un engin en retour automatique (extension 3) */
    if (sim->robot.retourAuto)
        texteCentre("AUTO", (int)robotAffiche.x, (int)robotAffiche.y - 30, 14,
                    (Color){ 60, 200, 230, 255 });
    if (sim->drone.retourAuto)
        texteCentre("AUTO", (int)droneAffiche.x, (int)droneAffiche.y - 36, 14,
                    (Color){ 60, 200, 230, 255 });

    detecterEffets(sim);
    dessinerEffets(dt);

    dessinerPanneau(sim, temps);
}

/* Debut et fin du dessin d'un ecran : marges, puis zone de jeu centree */
static void debutEcran(void)
{
    ajusterEcran();
    BeginTextureMode(ecran);
    dessinerFondMarges();
    BeginMode2D(cameraZone());
}

static void finEcran(void)
{
    EndMode2D();
    EndTextureMode();
    afficherEcranVirtuel();
}

void dessinerJeu(const Simulation *sim, float dt)
{
    debutEcran();
    dessinerScene(sim, dt);
    finEcran();
}

/* ------------------------------------------------------------------ */
/* Menus                                                                */
/* ------------------------------------------------------------------ */

/* Bouton : survole a la souris ou selectionne au clavier.
 * Retourne 1 s'il est clique (ou valide avec Entree). */
static int bouton(Rectangle r, const char *titre, const char *detail, int numero)
{
    Vector2 souris = sourisZone();
    int survole = CheckCollisionPointRec(souris, r);
    int actif;

    if (survole && (GetMouseDelta().x != 0 || GetMouseDelta().y != 0))
        choixClavier = numero;               /* la souris prend la main */
    actif = (choixClavier == numero);

    DrawRectangleRounded((Rectangle){ r.x + 4, r.y + 6, r.width, r.height }, 0.25f, 8, Fade(BLACK, 0.35f));
    DrawRectangleRounded(r, 0.25f, 8, actif ? (Color){ 70, 160, 95, 255 } : (Color){ 30, 48, 42, 240 });
    DrawRectangleRoundedLinesEx(r, 0.25f, 8, actif ? 3.0f : 2.0f, actif ? RAYWHITE : C_ACCENT);
    texteCentre(titre, (int)(r.x + r.width / 2), (int)(r.y + r.height / 2 - (detail[0] ? 18 : 13)), 28, C_TEXTE);
    if (detail[0])
        texteCentre(detail, (int)(r.x + r.width / 2), (int)(r.y + r.height / 2 + 10), 16, C_TEXTE_DOUX);

    return (survole && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
           || (actif && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)));
}

/* Fleches haut/bas pour changer de bouton au clavier */
static void naviguer(int nbBoutons)
{
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_TAB)) choixClavier = (choixClavier + 1) % nbBoutons;
    if (IsKeyPressed(KEY_UP)) choixClavier = (choixClavier + nbBoutons - 1) % nbBoutons;
}

/* Fond anime des menus : prairie, arbres et engins qui se promenent */
static void fondMenu(float temps)
{
    int l, c;
    Vector2 d, r;

    for (l = -3; l < ZONE_HAUTEUR / TAILLE_CASE + 4; l++)
        for (c = -6; c < ZONE_LARGEUR / TAILLE_CASE + 7; c++)
            DrawRectangle(c * TAILLE_CASE, l * TAILLE_CASE, TAILLE_CASE, TAILLE_CASE,
                          varier((Color){ 70, 135, 62, 255 }, hachage(l + 50, c + 50)));
    for (c = 0; c < 46; c++) {
        int h = hachage(99, c);
        float x = (float)(h % (ZONE_LARGEUR + 200)) - 100, y = (float)((h >> 11) % (ZONE_HAUTEUR + 160)) - 80;
        DrawCircleV((Vector2){ x + 5, y + 6 }, 24, Fade(BLACK, 0.25f));
        DrawCircleV((Vector2){ x, y }, 24, varier((Color){ 34, 100, 46, 255 }, h));
        DrawCircleV((Vector2){ x - 6, y - 6 }, 9, Fade(WHITE, 0.08f));
    }
    d = (Vector2){ ZONE_LARGEUR / 2.0f + 520 * cosf(temps * 0.35f), ZONE_HAUTEUR / 2.0f + 250 * sinf(temps * 0.7f) };
    r = (Vector2){ ZONE_LARGEUR / 2.0f + 600 * cosf(temps * 0.2f + 2), ZONE_HAUTEUR - 70.0f };
    dessinerRobotSkin(r, 2, temps, skinRobot, 2.0f);
    dessinerDroneSkin(d, temps, skinDrone, 2.0f);
    DrawRectangle(-400, -400, ZONE_LARGEUR + 800, ZONE_HAUTEUR + 800, Fade(BLACK, 0.45f));
}

int dessinerMenu(void)
{
    float temps = (float)GetTime();
    int choix = CHOIX_RIEN;
    float x = ZONE_LARGEUR / 2.0f - 170;
    char objectif[96];

    naviguer(3);
    if (IsKeyPressed(KEY_ESCAPE)) choix = CHOIX_QUITTER;

    debutEcran();
    fondMenu(temps);
    texteCentre("EcoBots", ZONE_LARGEUR / 2 + 4, 76, 110, Fade(BLACK, 0.5f));
    texteCentre("EcoBots", ZONE_LARGEUR / 2, 70, 110, C_TEXTE);
    texteCentre("Protection d'une reserve naturelle", ZONE_LARGEUR / 2, 192, 30, C_ACCENT);
    sprintf(objectif, "Reperez les dechets avec le drone, ramassez-en %d avec le robot.", OBJECTIF_COLLECTE);
    texteCentre(objectif, ZONE_LARGEUR / 2, 240, 20, C_TEXTE_DOUX);

    if (bouton((Rectangle){ x, 300, 340, 86 }, "JOUER", "Entree", 0)) choix = CHOIX_JOUER;
    if (bouton((Rectangle){ x, 404, 340, 86 }, "OPTIONS", "carte, skins, plein ecran", 1)) choix = CHOIX_OPTIONS;
    if (bouton((Rectangle){ x, 508, 340, 86 }, "QUITTER", "Echap", 2)) choix = CHOIX_QUITTER;

    texteCentre("Fleches haut / bas pour choisir, Entree pour valider      F11 : plein ecran",
                ZONE_LARGEUR / 2, 640, 18, C_TEXTE_DOUX);
    finEcran();
    if (choix != CHOIX_RIEN) choixClavier = 0;
    return choix;
}

/* Une ligne d'options : "<  valeur  >" avec la souris ou les fleches */
static int ligneOption(int y, int numero, const char *titre, const char *valeur, int *val, int nbValeurs)
{
    Vector2 souris = sourisZone();
    Rectangle gauche = { ZONE_LARGEUR / 2.0f + 20, (float)y, 50, 50 };
    Rectangle droite = { ZONE_LARGEUR / 2.0f + 330, (float)y, 50, 50 };
    Rectangle ligne = { ZONE_LARGEUR / 2.0f - 400, (float)y - 8, 800, 66 };
    int actif, change = 0;

    if (CheckCollisionPointRec(souris, ligne) && (GetMouseDelta().x != 0 || GetMouseDelta().y != 0))
        choixClavier = numero;
    actif = (choixClavier == numero);

    DrawRectangleRounded(ligne, 0.3f, 8, actif ? (Color){ 40, 70, 56, 240 } : (Color){ 24, 36, 34, 220 });
    if (actif) DrawRectangleRoundedLinesEx(ligne, 0.3f, 8, 2.0f, C_ACCENT);
    DrawText(titre, (int)ligne.x + 30, y + 14, 26, C_TEXTE);
    DrawRectangleRounded(gauche, 0.3f, 6, (Color){ 50, 80, 64, 255 });
    DrawRectangleRounded(droite, 0.3f, 6, (Color){ 50, 80, 64, 255 });
    texteCentre("<", (int)(gauche.x + 25), y + 12, 28, C_TEXTE);
    texteCentre(">", (int)(droite.x + 25), y + 12, 28, C_TEXTE);
    texteCentre(valeur, ZONE_LARGEUR / 2 + 200, y + 14, 26, C_ACCENT);

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(souris, gauche)) change = -1;
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(souris, droite)) change = 1;
    if (actif && IsKeyPressed(KEY_LEFT)) change = -1;
    if (actif && IsKeyPressed(KEY_RIGHT)) change = 1;
    if (change != 0)
        *val = (*val + change + nbValeurs) % nbValeurs;
    return change != 0;
}

int dessinerOptions(Reglages *reglages)
{
    float temps = (float)GetTime();
    int choix = CHOIX_RIEN;

    naviguer(5);
    if (IsKeyPressed(KEY_ESCAPE)) choix = CHOIX_RETOUR;

    debutEcran();
    fondMenu(temps);
    texteCentre("OPTIONS", ZONE_LARGEUR / 2, 50, 64, C_TEXTE);

    ligneOption(150, 0, "Carte", reglages->carteAleatoire ? "Aleatoire" : "Fixe",
                &reglages->carteAleatoire, 2);
    if (ligneOption(230, 1, "Skin du drone", nomSkinDrone(reglages->skinDrone), &reglages->skinDrone, NB_SKINS))
        skinDrone = reglages->skinDrone;
    if (ligneOption(310, 2, "Skin du robot", nomSkinRobot(reglages->skinRobot), &reglages->skinRobot, NB_SKINS))
        skinRobot = reglages->skinRobot;
    if (ligneOption(390, 3, "Plein ecran", reglages->pleinEcran ? "Oui" : "Non", &reglages->pleinEcran, 2))
        changerPleinEcran(reglages->pleinEcran);

    /* apercu des skins */
    DrawRectangleRounded((Rectangle){ ZONE_LARGEUR / 2.0f - 400, 470, 800, 120 }, 0.2f, 8, (Color){ 24, 36, 34, 220 });
    dessinerDroneSkin((Vector2){ ZONE_LARGEUR / 2.0f - 150, 535 }, temps, reglages->skinDrone, 3.0f);
    dessinerRobotSkin((Vector2){ ZONE_LARGEUR / 2.0f + 150, 530 }, 2, temps, reglages->skinRobot, 3.0f);

    if (bouton((Rectangle){ ZONE_LARGEUR / 2.0f - 170, 620, 340, 70 }, "RETOUR", "", 4))
        choix = CHOIX_RETOUR;
    finEcran();
    if (choix != CHOIX_RIEN) choixClavier = 0;
    return choix;
}

/* Fenetre centrale (pause, fin) par-dessus la reserve */
static void cadreCentral(float hauteur)
{
    DrawRectangle(-400, -400, ZONE_LARGEUR + 800, ZONE_HAUTEUR + 800, Fade(BLACK, 0.6f));
    DrawRectangleRounded((Rectangle){ ZONE_LARGEUR / 2.0f - 320, (ZONE_HAUTEUR - hauteur) / 2, 640, hauteur },
                         0.08f, 8, C_PANNEAU);
}

int dessinerPause(const Simulation *sim, float dt)
{
    int choix = CHOIX_RIEN;
    float x = ZONE_LARGEUR / 2.0f - 170, y = ZONE_HAUTEUR / 2.0f - 170;

    naviguer(4);
    if (IsKeyPressed(KEY_ESCAPE)) choix = CHOIX_REPRENDRE;

    (void)dt;                    /* en pause, rien ne bouge */
    debutEcran();
    dessinerScene(sim, 0.0f);
    cadreCentral(460);
    texteCentre("PAUSE", ZONE_LARGEUR / 2, (int)y - 20, 50, C_TEXTE);
    if (bouton((Rectangle){ x, y + 50, 340, 64 }, "Reprendre", "", 0)) choix = CHOIX_REPRENDRE;
    if (bouton((Rectangle){ x, y + 130, 340, 64 }, "Rejouer", "", 1)) choix = CHOIX_REJOUER;
    if (bouton((Rectangle){ x, y + 210, 340, 64 }, "Menu principal", "", 2)) choix = CHOIX_MENU;
    if (bouton((Rectangle){ x, y + 290, 340, 64 }, "Quitter", "", 3)) choix = CHOIX_QUITTER;
    finEcran();
    if (choix != CHOIX_RIEN) choixClavier = 0;
    return choix;
}

/* Ecran de fin : bilan et boutons Rejouer / Menu / Quitter */
int dessinerFin(const Simulation *sim, float dt)
{
    int x = ZONE_LARGEUR / 2, y = 150;
    int choix = CHOIX_RIEN;
    char texte[96];
    const char *titre;
    Color couleur = C_TEXTE;

    switch (sim->raisonFin) {
        case FIN_OBJECTIF: titre = "Mission accomplie !"; couleur = C_ACCENT; break;
        case FIN_TOURS:    titre = "Temps ecoule";        couleur = C_ORANGE; break;
        case FIN_PANNE:    titre = "Robot en panne";      couleur = C_ROUGE;  break;
        default:           titre = "Partie terminee";     break;
    }

    naviguer(3);
    debutEcran();
    dessinerScene(sim, dt);
    if (sim->raisonFin == FIN_OBJECTIF && rand() % 4 == 0) {   /* feu d'artifice */
        Color c = { (unsigned char)(120 + rand() % 136), (unsigned char)(120 + rand() % 136),
                    (unsigned char)(120 + rand() % 136), 255 };
        eclater((Vector2){ (float)(100 + rand() % (ZONE_LARGEUR - 200)), (float)(80 + rand() % 300) }, 25, c, 200);
    }
    cadreCentral(560);
    dessinerEffets(0.0f);        /* deja animes par dessinerScene */
    texteCentre(titre, x, y - 20, 50, couleur);

    sprintf(texte, "Dechets collectes : %d / %d", sim->nbCollectes, OBJECTIF_COLLECTE);
    texteCentre(texte, x, y + 50, 26, C_TEXTE);
    sprintf(texte, "Dechets detectes : %d      Tours : %d", sim->nbDetectes, sim->nbTours);
    texteCentre(texte, x, y + 90, 20, C_TEXTE_DOUX);
    sprintf(texte, "Restants : %d (dont %d dans le robot)", sim->nbPresents, sim->robot.charge);
    texteCentre(texte, x, y + 118, 20, C_TEXTE_DOUX);
    sprintf(texte, "Deplacements : drone %d, robot %d", sim->drone.nbDeplacements, sim->robot.nbDeplacements);
    texteCentre(texte, x, y + 146, 20, C_TEXTE_DOUX);

    if (bouton((Rectangle){ x - 170.0f, y + 200.0f, 340, 64 }, "Rejouer", "", 0)) choix = CHOIX_REJOUER;
    if (bouton((Rectangle){ x - 170.0f, y + 280.0f, 340, 64 }, "Menu principal", "", 1)) choix = CHOIX_MENU;
    if (bouton((Rectangle){ x - 170.0f, y + 360.0f, 340, 64 }, "Quitter", "", 2)) choix = CHOIX_QUITTER;
    finEcran();
    if (choix != CHOIX_RIEN) choixClavier = 0;
    return choix;
}
