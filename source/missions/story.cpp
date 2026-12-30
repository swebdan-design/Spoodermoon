// Story issues and city incidents, as data. Add steps here; no engine changes are needed.
#include "missions/game.h"
const char* const kSpeakerNames[SP_COUNT] = {"ALFRED", "SPOODER MOON", "MUM", "DAD", "LUCY GOOSEY", "SILLY LILY", "ELLA BELLA", "THE BABY", "MILO", "PROF. LONGLEGS"};
#define ROOF(n) (100 + (n))
#define STREET(n) (200 + (n))
#define TUTORIAL_ROOF 99

static const MissionStep issue1[] = {
    {S_SAY, 0, -1, SP_ELLA, "Mission control to Spooder Moon! Can you hear me? You're standing on our roof.", "Listen to Ella", 0},
    {S_MOVE, 8, -1, SP_ELLA, "Use the D-PAD to walk. Mind the gutters!", "Walk around the roof", 0},
    {S_JUMP, 1, -1, SP_LILY, "Your legs are full of moon now. Press A to jump!", "Press A to jump", 0},
    {S_LOOK, 1, -1, SP_LUCY, "Have a look around. Hold L and press LEFT or RIGHT.", "Hold L + LEFT or RIGHT", 0},
    {S_ATTACH, 1, -1, SP_ELLA, "Now the big one. Hold R to fire your lunar silk!", "Hold R to swing", 0},
    {S_RELEASE, 1, -1, SP_ELLA, "WOO! Let go of R on the way UP to fly.", "Let go of R on the way up", 0},
    {S_CHAIN, 3, -1, SP_LUCY, "Don't stop! Swing, let go, swing again. Three in a row!", "Chain 3 swings", 0},
    {S_LAND_AT, 1, TUTORIAL_ROOF, SP_ELLA, "Smashing. See the yellow light? Land on that rooftop.", "Land on the glowing roof", 0},
    {S_NUGGET, 1, TUTORIAL_ROOF, SP_DAD, "Is that a Golden Nugget up there? Grab it, mate. Don't eat it.", "Grab the Golden Nugget", 0},
    {S_SAY, 0, -1, SP_MUM, "Alfred? Why is the tablecloth missing? ...ALFRED?", "Do not answer that", 0},
    {S_END, 0, -1, SP_ELLA, "The city is all yours! Follow the lights when somebody needs help.", "", 0},
};
static const MissionStep issue2[] = {
    {S_SAY, 0, -1, SP_MUM, "Please get off the roof.", "Please get off the roof", 0},
    {S_GOTO, 16, LM_WATER, SP_MUM, "I said OFF the roof! That is a TALLER roof!", "Go to the Great Water Tower", 0},
    {S_GOTO, 18, LM_SPOON, SP_DAD, "He's on the Big Spoon now, love. It's actually quite impressive.", "Go to the Big Spoon", 0},
    {S_CAT, 1, ROOF(3), SP_LUCY, "Somebody's cat is stuck on a roof. It looks very cross.", "Pick up the cross cat", 0},
    {S_DELIVER, 1, LM_HOUSE, SP_LUCY, "Bring it home. Mum will know what to do.", "Take the cat home", 0},
    {S_END, 0, -1, SP_MUM, "We are NOT keeping it. ...What's its name?", "", 0},
};
static const MissionStep issue3[] = {
    {S_SAY, 0, -1, SP_ELLA, "We have a minor traffic inconvenience. Major. Major inconvenience.", "Listen to Ella", 0},
    {S_TROLLEY, 1, STREET(4), SP_ELLA, "A shopping trolley has escaped! Catch it before it reaches the harbour.", "Catch the runaway trolley", 0},
    {S_FIGHT, 3, STREET(9), SP_LUCY, "It was a distraction! The Crumb Gang is robbing the bakery.", "Wrap up the Crumb Gang", 0},
    {S_SAY, 0, -1, SP_VILLAIN, "Who is that boy? Why is he wearing gardening gloves? Release the pigeons.", "That sounded bad", 0},
    {S_END, 0, -1, SP_DAD, "I sampled that trolley. This beat is going to be massive.", "", 0},
};
static const MissionStep issue4[] = {
    {S_GOTO, 18, LM_PIGEON, SP_LUCY, "The pigeons are acting organised. Pigeons are never organised.", "Visit the Pigeon Sanctuary", 0},
    {S_PIGEONS, 6, LM_PIGEON, SP_LILY, "They're wearing tiny lanyards! They work for DENNIS!", "Shoo the pigeons", 0},
    {S_FIGHT, 4, STREET(12), SP_LUCY, "Dennis sent his helpers. Be polite, but firm.", "Wrap up Dennis's helpers", 0},
    {S_GOTO, 20, LM_LONGLEGS, SP_LILY, "Their lanyards say LONGLEGS INDUSTRIES. That's the tall purple one.", "Climb Longlegs Industries", 0},
    {S_SAY, 0, -1, SP_VILLAIN, "Moonlight will cost $9.99 a month, boy. $12.99 without ads!", "Gasp", 0},
    {S_SAY, 0, -1, SP_MUM, "Alfred. Dinner.", "Uh oh", 0},
    {S_END, 0, -1, SP_ELLA, "To be continued! The city still needs you. After dinner.", "", 0},
};
const Mission kMissions[] = {{"THE BOY WHO LICKED THE MOON", issue1}, {"PLEASE GET OFF THE ROOF", issue2}, {"A MINOR TRAFFIC INCONVENIENCE", issue3}, {"THE BIRDS WORK FOR DENNIS", issue4}};
const int kMissionCount = 4;

// Incidents: the place comes from the spot where the incident appears.
#define HERE (-2)
#define ANY_ROOF (-3)
static const MissionStep incCat[] = {{S_CAT, 1, HERE, SP_LUCY, "There's a cat up here who regrets everything.", "Pick up the cat", 0}, {S_DELIVER, 1, ANY_ROOF, SP_LUCY, "Its owner lives over there. Hold on, puss!", "Deliver the cat", 0}, {S_END, 0, -1, SP_MILO, "Woof. (Milo is trying to be happy about the cat.)", "", 0}};
static const MissionStep incBalloon[] = {{S_BALLOON, 1, HERE, SP_ELLA, "A balloon is getting away! Catch it before it's in space!", "Catch the balloon", 60}, {S_END, 0, -1, SP_ELLA, "Got it! One very happy birthday, saved.", "", 0}};
static const MissionStep incTrolley[] = {{S_TROLLEY, 1, HERE, SP_ELLA, "Runaway trolley! It has a wonky wheel and nothing to lose.", "Catch the trolley", 0}, {S_END, 0, -1, SP_DAD, "Nice one. There's a dollar in that, you know.", "", 0}};
static const MissionStep incGang[] = {{S_FIGHT, 3, HERE, SP_LUCY, "Crumb Gang! They're stealing garden gnomes.", "Wrap up the Crumb Gang", 0}, {S_END, 0, -1, SP_LUCY, "All wrapped up like little sausage rolls.", "", 0}};
static const MissionStep incNuggets[] = {{S_GOTO, 12, LM_NUGGET, SP_LILY, "Urgent nugget delivery! Pick them up from the World's Largest Nugget.", "Collect the nuggets", 0}, {S_DELIVER, 1, ANY_ROOF, SP_LILY, "GO GO GO! They're getting cold!", "Deliver the hot nuggets", 45}, {S_END, 0, -1, SP_BABY, "...", "", 0}};
static const MissionStep incPigeons[] = {{S_PIGEONS, 5, HERE, SP_LILY, "Troublesome pigeons! They won't stop reviewing the chips.", "Shoo the pigeons", 0}, {S_END, 0, -1, SP_LILY, "Two stars, they said. TWO.", "", 0}};
extern const Mission kIncidents[] = {{"THE CROSS CAT", incCat}, {"UP, UP AND AWAY", incBalloon}, {"WONKY WHEEL", incTrolley}, {"GNOME ALONE", incGang}, {"HOT NUGGETS", incNuggets}, {"BIRD REVIEWS", incPigeons}};
extern const bool kIncidentOnRoof[] = {true, true, false, false, true, true};
extern const int kIncidentCount = 6;
