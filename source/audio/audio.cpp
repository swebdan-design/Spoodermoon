#include <nds.h>
#include <maxmod9.h>
#include "audio/audio.h"
#include "soundbank.h"
#include "soundbank_bin.h"
static const u16 kIds[SND_COUNT] = {SFX_JUMP, SFX_MOONJUMP, SFX_ATTACH, SFX_RELEASE, SFX_CREAK, SFX_LAND, SFX_HEAVY, SFX_ROCK, SFX_NUGGET, SFX_MENU, SFX_SELECT, SFX_PAGE, SFX_PUNCH, SFX_IMPACT, SFX_SUCCESS, SFX_ZIP, SFX_FLOAT, SFX_TRICK, SFX_SPLASH, SFX_RING, SFX_TALK, SFX_HURT, SFX_STEP};
static bool ready; static Tune playing; static int sfxVol = 9, musVol = 7; static mm_sfxhand wind; static int windVol, tempo = 1024;
void audioInit() {
    ready = mmInitDefaultMem((mm_addr)soundbank_bin); if (!ready) return;
    for (u16 id : kIds) mmLoadEffect(id);
    mmLoadEffect(SFX_WIND); mmLoad(MOD_TITLE); mmLoad(MOD_CITY); mmLoad(MOD_COMIC);
}
void audioVolumes(int m, int e) { musVol = m; sfxVol = e; if (ready) mmSetModuleVolume(m * 1024 / 10); }
void sfx(Sound s, int v, int rate) { if (!ready || !sfxVol) return; mm_sound_effect e = {}; e.id = kIds[s]; e.rate = rate; e.volume = v * sfxVol / 10; e.panning = 128; mmEffectEx(&e); }
void music(Tune t) {
    if (!ready || t == playing) return;
    playing = t; mmStop(); if (t == TUNE_NONE) return;
    mmSetModuleVolume(musVol * 1024 / 10); mmSetModuleTempo(1024); tempo = 1024; mmStart(t == TUNE_TITLE ? MOD_TITLE : t == TUNE_CITY ? MOD_CITY : MOD_COMIC, MM_PLAY_LOOP);
}
void audioWind(fx speed) {
    if (!ready) return;
    int v = speed < F(9) ? 0 : tmin((speed - F(9)) * 7 >> 12, 190) * sfxVol / 10; windVol += (v - windVol) / 4;
    if (windVol < 4) { if (wind) { mmEffectCancel(wind); wind = 0; } if (v < 4) return; }
    if (!wind) { mm_sound_effect e = {}; e.id = SFX_WIND; e.rate = 700; e.volume = windVol; e.panning = 128; wind = mmEffectEx(&e); return; }
    mmEffectVolume(wind, windVol); mmEffectRate(wind, 560 + (speed * 18 >> 12));
}
void audioIntensity(int l) { if (!ready || playing != TUNE_CITY) return; int t = 1024 + l * 60 / 100; tempo += (t > tempo) - (t < tempo); mmSetModuleTempo(tempo); }
void audioTick() {}
