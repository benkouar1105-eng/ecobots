# raylib dans EcoBots

Le sujet autorise raylib à condition de savoir expliquer son fonctionnement.
Voici ce qu'il faut savoir pour la soutenance.

## Principe

raylib est une bibliothèque C qui ouvre une fenêtre et dessine dedans avec
la carte graphique (OpenGL). Un programme raylib est une boucle :

```c
InitWindow(largeur, hauteur, "titre");
SetTargetFPS(60);                 /* 60 images par seconde au maximum */
while (!WindowShouldClose()) {    /* tant que la fenêtre n'est pas fermée */
    /* 1. lire le clavier et mettre à jour la simulation */
    BeginDrawing();
    ClearBackground(NOIR);        /* on efface tout ... */
    /* 2. ... et on redessine tout */
    EndDrawing();                 /* affiche l'image, lit les nouveaux événements */
}
CloseWindow();
```

Contrairement à la console, on ne modifie pas l'écran case par case : à
chaque image, on redessine toute la scène.

Dans EcoBots, la simulation avance d'un tour tous les `DELAI` ms (comme en
console), alors que l'écran est redessiné 60 fois par seconde : la variable
`attente` de `main_graphique.c` compte le temps écoulé (`GetFrameTime()`).

## Structures de données utilisées

| Type | Contenu | Utilisation |
|---|---|---|
| `Vector2` | `float x, y` | une position à l'écran (centre d'une case, d'un engin) |
| `Rectangle` | `float x, y, width, height` | boutons, cases, barres de progression |
| `Color` | `unsigned char r, g, b, a` | une couleur (rouge, vert, bleu, opacité) |
| `RenderTexture2D` | une image en mémoire graphique | l'« écran virtuel » sur lequel on dessine |

## Fonctions utilisées

**Fenêtre et boucle** : `InitWindow`, `CloseWindow`, `WindowShouldClose`,
`SetConfigFlags` (fenêtre redimensionnable, anticrénelage),
`SetTargetFPS`, `SetExitKey` (désactive la fermeture par Échap),
`GetFrameTime` (durée de la dernière image), `GetTime` (temps depuis le
lancement, pour les animations), `GetMonitorWidth/Height`, `SetWindowSize`,
`SetWindowPosition`, `GetScreenWidth/Height`.

**Clavier et souris** : `GetCharPressed` (caractère tapé : marche en AZERTY
comme en QWERTY), `IsKeyPressed` / `IsKeyPressedRepeat` (flèches, Entrée,
Échap), `GetMousePosition`, `IsMouseButtonPressed`,
`CheckCollisionPointRec` (la souris est-elle sur le bouton ?).

**Dessin** : `BeginDrawing` / `EndDrawing`, `ClearBackground`,
`DrawRectangle`, `DrawRectangleRec`, `DrawRectangleRounded`,
`DrawRectangleLinesEx`, `DrawRectangleRoundedLinesEx`, `DrawCircle`,
`DrawCircleV`, `DrawEllipse`, `DrawRing`, `DrawTriangle` (sommets dans le
sens inverse des aiguilles d'une montre), `DrawLine`, `DrawLineEx`,
`DrawText`, `MeasureText` (pour centrer un texte).

**Couleurs** : `Fade` (rend une couleur transparente), `ColorBrightness`
(éclaircit ou assombrit).

**Écran virtuel** : `LoadRenderTexture`, `BeginTextureMode` /
`EndTextureMode` (dessiner dans l'image au lieu de la fenêtre),
`DrawTexturePro` (copier l'image dans la fenêtre en l'agrandissant),
`SetTextureFilter`, `UnloadRenderTexture`. Ainsi le jeu garde les mêmes
proportions quelle que soit la taille de la fenêtre.

## Pourquoi tout est dessiné avec des formes

Les arbres (cercles superposés), l'eau (rectangle bleu, vagues animées avec
`sinf`), les rochers, les barrières (poteaux et traverses), le drone
(hélices qui tournent) et le robot (chenilles, benne) sont dessinés avec
des formes simples : pas d'image à fournir, et chaque dessin est une
petite fonction facile à expliquer. La fonction `hachage` donne un nombre
fixe pour chaque case, ce qui varie la teinte de l'herbe et la forme des
arbres sans qu'elles changent d'une image à l'autre.
