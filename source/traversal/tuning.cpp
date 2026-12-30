#include "traversal/tuning.h"
Tuning T;
void tuningStandard() { bool f = T.autoForward; T = Tuning(); T.autoForward = f; }
void tuningLittleHero() {
    tuningStandard();
    T.littleHero = true;
    T.lateralAssist = F(0.95);
    T.maxAnchorDist = F(50);
    T.redirect = F(0.8);
    T.pump = F(13);
    T.pumpMaxSpeed = F(27);
    T.softSpeed = F(27);
    T.releaseUp = F(5.0);
    T.bufferFrames = 60;
}
