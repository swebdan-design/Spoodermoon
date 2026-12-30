#pragma once
#include "core/fx.h"
enum Sound { SND_JUMP, SND_MOONJUMP, SND_ATTACH, SND_RELEASE, SND_CREAK, SND_LAND, SND_HEAVY, SND_ROCK, SND_NUGGET, SND_MENU, SND_SELECT, SND_PAGE, SND_PUNCH, SND_IMPACT, SND_SUCCESS, SND_ZIP, SND_FLOAT, SND_TRICK, SND_SPLASH, SND_RING, SND_TALK, SND_HURT, SND_STEP, SND_COUNT };
enum Tune { TUNE_NONE, TUNE_TITLE, TUNE_CITY, TUNE_COMIC };
void audioInit(); void audioVolumes(int music, int effects);      // 0..10 each
void sfx(Sound s, int volume = 255, int rate = 1024);
void music(Tune t);
void audioWind(fx speed);                                         // continuous wind, louder and higher with speed; 0 stops it
void audioIntensity(int level);                                   // 0..100: the city tune pushes harder when Alfred is flying
void audioTick();
