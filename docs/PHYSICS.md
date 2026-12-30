# Physics
20.12 fixed point at a fixed 60 steps a second. If a frame is ever late, extra steps run so the game never slows down. Every tuning value is in `source/traversal/tuning.h` with its meaning; Little Hero changes are in `tuning.cpp`.

1. **Choosing an anchor.** Anchors come from real roof edges, poles and cranes. Candidates within 44 m are scored for direction, height and speed; the best eight are checked for line of sight and a clear arc.
2. **On the silk.** The rope is a rigid limit: velocity that would stretch it is removed, everything else is kept. It bends round building corners (up to four bends) and unwinds again. Slack is taken up at once.
3. **Help you should not notice.** Forward pumping fades out by 31 m/s; the rope reels in so the arc clears the street; sideways pull is reduced.
4. **Letting go** keeps your momentum and adds a little lift if you are rising.

Tests show a 30 second free pendulum staying within 3% of its energy. Bots measured average speeds of 21 m/s and best chains of 69 swings (Standard) and 39 (Little Hero).
