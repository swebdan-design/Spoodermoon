// 2D drawing on both screens: HUD canvas (top), Spooder Pod and menus (bottom).
#pragma once
#include "missions/game.h"
#include "ui/font.h"
struct Canvas {                                   // a RAM image, copied to VRAM row by row when it changes
    u8* px; bool tiled; int y0, y1;               // tiled = 4bpp tiles (HUD), otherwise 8bpp bitmap; y0..y1 is the dirty range
    void fill(int x, int y, int w, int h, int c);
    void plot(int x, int y, int c);
    void clear() { fill(0, 0, 256, 192, 0); }
    void box(int x, int y, int w, int h, int fill, int edge = UC_INK, int shadow = UC_DARK);
    int text(const Font& f, int x, int y, const char* s, int colour, int outline = UC_INK);        // returns the end x
    int textWrapped(const Font& f, int x, int y, int w, const char* s, int colour, int outline = UC_INK, bool centre = false);   // returns the end y
    void textC(const Font& f, int cx, int y, const char* s, int colour, int outline = UC_INK);
};
int textWidth(const Font& f, const char* s);
extern Canvas gTop, gPod;
void uiGameplay(); void uiStills();               // backgrounds for each video setup
void uiFlush();                                   // call during vertical blank
void hudUpdate(const Game& g, bool debug, int fps, int cpu);
void podUpdate(const Game& g, bool fullMap);
void podInvalidate();
// Full-screen art on the bottom (and top) screens.
void showImage(const void* lz, bool top, bool bottom, bool tall);
// Runs a menu on the bottom screen. Returns the chosen row, or -1 for B. `row` holds the initial selection.
struct MenuItem { char text[30]; u8 colour; };
int menuRun(const char* title, MenuItem* items, int n, int row, void (*frame)(), int (*adjust)(int row, int dir) = nullptr);
void fade(int from, int to, int frames);
