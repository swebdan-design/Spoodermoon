#pragma once
#include "missions/game.h"
constexpr int TITLE_SPIN = 1;
struct RenderStats { int objects, polygons, vertices; };
extern RenderStats gStats;
void videoGameplay();                     // sets up both engines for play
void videoStills();                       // ...or for full-screen illustrations (comics, menus)
void renderReset();
void renderWorld(const Game& g, bool debug);          // submits one 3D frame
bool projectPoint(Vec p, int* sx, int* sy);           // world to top screen; false when behind the camera
void drawHero(const Player& p, const Game* g, Vec at);
