#include <nds.h>
#include "audio/audio.h"
#include "comics/comic.h"
#include "ui/ui.h"
#include "comic_page_bin.h"
#include "comic_01_bin.h"
#include "comic_02_bin.h"
#include "comic_03_bin.h"
#include "comic_04_bin.h"
#include "comic_05_bin.h"
#include "comic_06_bin.h"
#include "comic_07_bin.h"
#include "comic_08_bin.h"
#include "comic_09_bin.h"
#include "comic_10_bin.h"
#include "comic_11_bin.h"
#include "comic_12_bin.h"
#include "comic_13_bin.h"
#include "comic_14_bin.h"
extern int gArtBg;
enum Fx : u8 { FX_NONE, FX_FLASH, FX_SHAKE };
// Pan runs over the spare 64 x 16 pixels of a wide panel. Tall panels span both screens instead.
struct Panel { const void* art; bool tall; const char* text; bool speech; s8 x0, y0, x1, y1; Fx fx; Sound snd; };
static const Panel kPanels[PANEL_COUNT] = {
    {comic_01_bin, true, "Somewhere in Australia...", false, 0, 0, 0, 0, FX_NONE, SND_PAGE},
    {comic_02_bin, false, "In a house much like yours...", false, 0, 8, 64, 16, FX_NONE, SND_PAGE},
    {comic_03_bin, false, "Lived a perfectly ordinary little boy.", false, 64, 16, 28, 0, FX_NONE, SND_PAGE},
    {comic_04_bin, false, "His name was Alfred Alfonze.", false, 0, 0, 64, 16, FX_NONE, SND_PAGE},
    {comic_05_bin, false, "And today was going to be a very strange day.", false, 10, 0, 52, 14, FX_NONE, SND_FLOAT},
    {comic_06_bin, false, "Oh dear.", false, 0, 0, 64, 8, FX_NONE, SND_PAGE},
    {comic_07_bin, false, "", false, 32, 8, 32, 8, FX_SHAKE, SND_IMPACT},
    {comic_08_bin, false, "Something had changed.", false, 32, 0, 32, 16, FX_FLASH, SND_MOONJUMP},
    {comic_09_bin, false, "Something extraordinary.", false, 0, 16, 64, 0, FX_NONE, SND_FLOAT},
    {comic_10_bin, true, "Something mildly inconvenient.", false, 0, 0, 0, 0, FX_NONE, SND_TRICK},
    {comic_11_bin, false, "A hero was born.", false, 64, 0, 0, 16, FX_NONE, SND_PAGE},
    {comic_12_bin, false, "A protector.", false, 32, 16, 32, 0, FX_NONE, SND_ATTACH},
    {comic_13_bin, true, "A guardian.", false, 0, 0, 0, 0, FX_NONE, SND_ZIP},
    {comic_14_bin, true, "ALFRED! GET OFF THE BLOODY ROOF!", true, 0, 0, 0, 0, FX_FLASH, SND_SUCCESS},
};
static void caption(const Panel& p, bool autoplay, int k, int last) {
    gPod.clear();
    if (p.text[0]) {
        bool big = !p.tall; const Font& f = big ? kBig : kMid; int w = p.tall ? 224 : 208, tw = textWidth(f, p.text); int lines = tw > w - 16 ? (tw + w - 17) / (w - 16) : 1; int h = lines * f.h + 14, x = 128 - w / 2, y = p.tall ? 168 - h : 84 - h / 2;
        if (p.speech) { y = 8; gPod.box(x, y, w, h, UC_WHITE); for (int i = 0; i < 12; i++) gPod.fill(188 + i, y + h - 2 + i, 14 - i, 1, UC_WHITE); }
        else gPod.box(x, y, w, h, UC_CREAM);
        // Dark letters without an outline read best on the pale boxes.
        gPod.textWrapped(f, x + 8, y + 7, w - 16, p.text, p.speech ? UC_RED : UC_INK, p.speech ? UC_WHITE : UC_CREAM, true);
    }
    gPod.fill(0, 177, 256, 15, UC_INK); gPod.text(kBody, 6, 178, k == last ? "A: Finish" : "A: Next", UC_YELLOW); gPod.text(kBody, 88, 178, autoplay ? "X: Auto ON" : "X: Auto", autoplay ? UC_CYAN : UC_GREY); gPod.text(kBody, 184, 178, "START: Skip", UC_GREY);
}
void comicPlay(int first, int last, bool autoplay) {
    music(TUNE_COMIC); setBrightness(3, -16); bool page = false;
    for (int k = first; k <= last; k++) {
        const Panel& p = kPanels[k];
        showImage(p.art, true, p.tall, p.tall); if (!p.tall && !page) showImage(comic_page_bin, false, true, false);
        page = !p.tall; caption(p, autoplay, k, last); swiWaitForVBlank(); uiFlush(); sfx(p.snd);
        int len = 40 + 220, go = 0; if (p.fx == FX_FLASH) sfx(SND_IMPACT, 160);
        for (int t = 0; !go; t++) {
            int u = tmin(t, len), x = p.x0 + (p.x1 - p.x0) * u / len, y = p.y0 + (p.y1 - p.y0) * u / len;
            if (p.fx == FX_SHAKE && t < 40) { int a = (40 - t) / 5; x += (t & 1 ? a : -a); y += (t & 2 ? a : -a); }
            if (!p.tall) bgSetScroll(gArtBg, clampv(x, 0, 64), clampv(y, 0, 16)); bgUpdate();
            setBrightness(3, p.fx == FX_FLASH ? tmax(16 - t, 0) : tmin(-14 + t * 2, 0));
            swiWaitForVBlank(); uiFlush(); audioTick(); scanKeys(); u32 d = keysDown();
            if (d & (KEY_A | KEY_TOUCH | KEY_RIGHT)) go = 1; if ((d & (KEY_B | KEY_LEFT)) && k > first) go = 2; if (d & KEY_START) go = 3;
            if (d & KEY_X) { autoplay = !autoplay; caption(p, autoplay, k, last); }
            if (autoplay && t > (p.text[0] ? 200 : 100)) go = 1;
        }
        fade(0, -16, go == 3 ? 12 : 7); if (go == 2) k -= 2; if (go == 3) break;
    }
}
