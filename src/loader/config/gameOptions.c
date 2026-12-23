// The options of each game, for the Tab window's "Game options" page. Each one is a field of the loader's settings,
// already read from its general key when there is one (EMULATE_DRIVEBOARD of [Emulation], [GameSpecific]...): the
// game's [Game.<short name>] section is read over it (config.c), so that the page's choice is this game's alone.

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "gameOptions.h"

static bool sameText(const char *a, const char *b)
{
    for (; *a && *b; a++, b++)
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return false;
    return *a == *b;
}

static uint32_t crc(void)
{
    return getConfig()->crc32;
}

static GameGroup group(void)
{
    return getConfig()->gameGroup;
}

static bool outrun(void)
{
    return group() == GROUP_OUTRUN || group() == GROUP_OUTRUN_TEST;
}

// The sound groups the loader mixes (patch.c, or2SoundMixer): Rev A's game, its addresses
static bool outrunMixer(void)
{
    return crc() == OUTRUN_2_SP_SDX_SBMB_REVA;
}

static bool raceTv(void)
{
    return crc() == SEGA_RACE_TV_SBPF;
}

static bool cruisnBlast(void)
{
    return crc() == CRUISN_BLAST;
}

static bool hummer(void)
{
    return group() == GROUP_HUMMER;
}

static bool hummerExtreme(void)
{
    return crc() == HUMMER_EXTREME_SBST;
}

static bool initialD(void)
{
    return group() == GROUP_ID4_EXP || group() == GROUP_ID4_JAP || group() == GROUP_ID5;
}

static bool initialD5Chinese(void)
{
    return crc() == INITIALD_5_EXP20_SBTS || crc() == INITIALD_5_EXP20_SBTS_REVA;
}

// The driving games whose drive board the loader can emulate
static bool driveBoard(void)
{
    return outrun() || hummer() || initialD() || crc() == SEGA_RACE_TV_SBPF || crc() == R_TUNED_SBQW;
}

// Namco's Kickback board (kickbackBoard.c); Nirin has none
static bool kickbackBoard(void)
{
    return group() == GROUP_DEAD_HEAT && crc() != NIRIN;
}

// The games whose force feedback goes through the loader's model of their wheel board (forceFeedback.c)
static bool servoBoard(void)
{
    return driveBoard() || kickbackBoard() || group() == GROUP_GAELCO || crc() == CRUISN_BLAST;
}

// The boards with a spring and a damper: the others drive their motor's torque alone
static bool springBoard(void)
{
    return driveBoard() || kickbackBoard();
}

// The boards with a vibration of their own
static bool vibrationBoard(void)
{
    return driveBoard() || group() == GROUP_GAELCO;
}

// The Lindbergh games: their JVS I/O board through the base board (not Namco's N2 games, not Gaelco's,
// not Raw Thrills')
static bool lindberghJvs(void)
{
    return group() != GROUP_DEAD_HEAT && group() != GROUP_GAELCO && group() != GROUP_ID_SERVERBOX &&
           crc() != CRUISN_BLAST;
}

static bool hw210CardReader(void)
{
    return group() == GROUP_VT3 || group() == GROUP_VT3_TEST || group() == GROUP_VF5 || crc() == R_TUNED_SBQW;
}

static bool letsGoJungle(void)
{
    return group() == GROUP_LGJ;
}

static bool primevalHunt(void)
{
    return crc() == PRIMEVAL_HUNT_SBPP;
}

static bool mahjong(void)
{
    return crc() == MJ4_SBPN_REVG || crc() == MJ4_EVO_SBTA || crc() == QUIZ_AXA_SBMS || crc() == QUIZ_AXA_SBUR_LIVE;
}

static bool rambo(void)
{
    return group() == GROUP_RAMBO;
}

static bool harley(void)
{
    return crc() == HARLEY_DAVIDSON_SBRG;
}

static bool ghostSquad(void)
{
    return crc() == GHOST_SQUAD_EVOLUTION_SBNJ;
}

static bool maximumTune3(void)
{
    return crc() == WANGAN_MIDNIGHT_MT3 || crc() == WANGAN_MIDNIGHT_MT3DX;
}

static bool maximumHeat3d(void)
{
    return crc() == MAXIMUM_HEAT_3D;
}

// Initial D 4 Export Rev B to D and Initial D 5 Export 2.0: the versions whose seats' addresses the loader patches
static bool idSeatLinkGame(void)
{
    return crc() == INITIALD_4_EXP_SBNK_REVB || crc() == INITIALD_4_EXP_SBNK_REVC || crc() == INITIALD_4_EXP_SBNK_REVD ||
           crc() == INITIALD_5_EXP20_SBTS || crc() == INITIALD_5_EXP20_SBTS_REVA;
}

// [Game.<short name>] LINK = AUTO (redirections/lanLink.c): the games whose cabinet number is taken from it
static bool lanLinkGame(void)
{
    return maximumTune3() || crc() == DEAD_HEAT_US || crc() == MAXIMUM_HEAT_3D || crc() == R_TUNED_SBQW ||
           crc() == TOKYO_COP || crc() == GAELCO_TUNING_RACE || crc() == CRUISN_BLAST ||
           crc() == HUMMER_EXTREME_SBST || crc() == SEGA_RACE_TV_SBPF || crc() == OUTRUN_2_SP_SDX_SBMB_REVA ||
           idSeatLinkGame();
}

// The games whose card a real NFC card reader can pick (realCard.c): Initial D 4 and 5, the HW210 ones, Maximum Tune 3
static bool realCardGame(void)
{
    return initialD() || hw210CardReader() || maximumTune3();
}

static const char *const cardReaders[] = {"EMULATED", "PCSC", "PN532", "SEGA", "PICO", NULL};
static const char *const cardReaderLabels[] = {N_("Emulated (the card key, the card files)"), N_("Real PC/SC reader"),
                                               N_("Real PN532 reader (serial port)"),
                                               N_("Real Sega Aime reader (serial port)"),
                                               N_("Real AIC Pico reader (USB)"), NULL};

bool gameHasCamera(void)
{
    return crc() == DEAD_HEAT_US || crc() == MAXIMUM_HEAT_3D;
}

static const char *const lanLinkModes[] = {"OFF", "AUTO", NULL};
static const char *const lanLinkLabels[] = {N_("Off (the test menu decides)"), N_("Automatic (the cabinets find each other)"), NULL};

static const char *const phModes[] = {"0", "1", "2", "3", "4", NULL};
static const char *const phModeLabels[] = {N_("Default (no scaling)"), N_("No touch screen"), N_("Side by side"),
                                           N_("Touch screen on the right"), N_("Touch screen below"), NULL};

#define FIELD(name) offsetof(EmulatorConfig, name)

const GameOption gameOptionTable[] = {
    {"NO_CARD_READER", N_("Play without the card reader"),
     N_("As when its test menu's CARD R/W is OFF: no card check at start, games without a card. Unticked, the test menu "
        "decides; with CARD R/W ON the card reader-printer is emulated, its card in [Cards] CARDFILE_01 (the card key "
        "inserts it), and the start waits for the link check (about 5 minutes)."),
     GAME_OPTION_SWITCH, FIELD(noCardReader), false, NULL, NULL, 0, 1, true, maximumTune3},
    {"LINK", N_("Link between cabinets"),
     N_("AUTO: the cabinets that start the game find each other on the network (UDP 50766), the first started is cabinet "
     "1; each one's link settings (PCB ID, number of cabinets) are taken from it, whatever the test menu says. OFF: "
     "the test menu decides."),
     GAME_OPTION_CHOICE, FIELD(lanLink), false, lanLinkModes, lanLinkLabels, 0, 1, true, lanLinkGame},
    {"LINK_WAIT", N_("Link: launch window (ms)"),
     N_("LINK = AUTO: the cabinets started within this time of the first one play together; one started later joins "
     "only the games that take a cabinet arriving late (Maximum Tune 3, Dead Heat)."),
     GAME_OPTION_RANGE, FIELD(lanLinkWait), false, NULL, NULL, 500, 30000, true, lanLinkGame},
    {"STEREO_3D", N_("Stereoscopic 3D"),
     N_("For the cabinet's 3D monitor: each eye's picture on every other line. Unticked, the game is drawn in 2D, as "
        "on an ordinary screen."),
     GAME_OPTION_SWITCH, FIELD(stereo3d), false, NULL, NULL, 0, 1, true, maximumHeat3d},
    {"SKIP_OUTRUN_CABINET_CHECK", N_("Skip the cabinet checks"),
     N_("For a cabinet without a drive board: the drive board and tower checks of the start skipped, the wheel then "
        "without force feedback. Ignored with the emulated drive board, which passes them."),
     GAME_OPTION_SWITCH, FIELD(skipOutrunCabinetCheck), false,
     NULL, NULL, 0, 1, true, outrun},
    {"WIDE_SCREEN", N_("Wide screen"),
     N_("Drawn wider than the game's 5:3 (16:9, 21:9): the 3D view shows more on the sides, the menus and the HUD keep "
        "their shape, in the race the HUD's sides move out to the screen's edges; 21:9 sizes are then kept with the "
        "aspect ratio 21:9. Unticked: the game's own picture."),
     GAME_OPTION_SWITCH, FIELD(outrunWideScreen), false, NULL, NULL, 0, 1, true, outrun},
    {"SOUND_MUSIC", N_("Sound: music"),
     // xgettext:no-c-format (shown as it is)
     N_("The music's volume, in % of the game's own. No sound goes above the full scale: a raise stops there."),
     GAME_OPTION_RANGE, FIELD(or2SoundMusic), false, NULL, NULL, 0, 200, false, outrunMixer},
    {"SOUND_EFFECTS", N_("Sound: effects"),
     // xgettext:no-c-format (shown as it is)
     N_("The other effects' volume (the menus, the race's sounds that are not the cars'), in % of the game's own. Up to "
        "about 140 % before the full scale."),
     GAME_OPTION_RANGE, FIELD(or2SoundEffects), false, NULL, NULL, 0, 200, false, outrunMixer},
    {"SOUND_VOICES", N_("Sound: voices"),
     // xgettext:no-c-format (shown as it is)
     N_("The voices' volume (the girl, the announcer), in % of the game's own, which plays them as quietly as the "
        "effects. 140 %: the full scale, the most they get; lower the music and the effects to hear them better."),
     GAME_OPTION_RANGE, FIELD(or2SoundVoices), false, NULL, NULL, 0, 200, false, outrunMixer},
    {"SOUND_CARS", N_("Sound: cars"),
     // xgettext:no-c-format (shown as it is)
     N_("The cars' volume (the engines, the tyres, the road), in % of the game's own. No sound goes above the full "
        "scale."),
     GAME_OPTION_RANGE, FIELD(or2SoundCars), false, NULL, NULL, 0, 200, false, outrunMixer},
    {"FFB_PHYSICS", N_("Physics force feedback"),
     N_("The loader's own force feedback, worked out from the car itself instead of the drive board: the tyres' pull "
        "growing with the speed, the counter-steer of a drift, the kerbs and the grass, the engine, the gear changes, "
        "the impacts from their side, and the menus. Works with every cabinet type; the drive board's own forces and "
        "its start-up movements are left out while it is on, and on at the game's start, the drive board's start-up "
        "(the black screen) is skipped. Unticked: the drive board's force feedback."),
     GAME_OPTION_SWITCH, FIELD(ffbPhysics), false, NULL, NULL, 0, 1, false, outrunMixer},
    {"FFB_PHYSICS_STEERING", N_("Physics: steering weight"),
     // xgettext:no-c-format (shown as it is)
     N_("The pull back to the straight line and the tyres' resistance, heavier with the speed, in %."),
     GAME_OPTION_RANGE, FIELD(ffbPhysicsSteering), false, NULL, NULL, 0, 200, false, outrunMixer},
    {"FFB_PHYSICS_DRIFT", N_("Physics: drift"),
     // xgettext:no-c-format (shown as it is)
     N_("The wheel turning towards the counter-steer while the car slides, in %."),
     GAME_OPTION_RANGE, FIELD(ffbPhysicsDrift), false, NULL, NULL, 0, 200, false, outrunMixer},
    {"FFB_PHYSICS_ROAD", N_("Physics: road"),
     // xgettext:no-c-format (shown as it is)
     N_("The kerbs, the grass and the sand, and the road's grain, in %."),
     GAME_OPTION_RANGE, FIELD(ffbPhysicsRoad), false, NULL, NULL, 0, 200, false, outrunMixer},
    {"FFB_PHYSICS_ENGINE", N_("Physics: engine and gears"),
     // xgettext:no-c-format (shown as it is)
     N_("The engine's shake and the knock of each gear change, in %."),
     GAME_OPTION_RANGE, FIELD(ffbPhysicsEngine), false, NULL, NULL, 0, 200, false, outrunMixer},
    {"FFB_PHYSICS_IMPACTS", N_("Physics: impacts"),
     // xgettext:no-c-format (shown as it is)
     N_("The knocks of the collisions, from their side, and the game's own collision effects, in %."),
     GAME_OPTION_RANGE, FIELD(ffbPhysicsImpacts), false, NULL, NULL, 0, 200, false, outrunMixer},
    {"FFB_PHYSICS_MENU", N_("Physics: menus"),
     // xgettext:no-c-format (shown as it is)
     N_("Once a game is started, outside the race: the wheel held lightly in the centre, and a notch each time the "
        "menu's choice moves, in %. Nothing in the attract."),
     GAME_OPTION_RANGE, FIELD(ffbPhysicsMenu), false, NULL, NULL, 0, 200, false, outrunMixer},
    {"FFB_PHYSICS", N_("Physics force feedback"),
     N_("On top of the game's own force feedback (its centring and its knocks, kept as they are): effects worked out "
        "from the car, the steering's weight growing with the speed, the counter-steer of a drift, the engine's revs "
        "and the gear changes, the ground under each wheel, the kerbs and the bumps, the walls and the objects knocked "
        "over; the flights left as the game makes them. Unticked: the game's force feedback alone."),
     GAME_OPTION_SWITCH, FIELD(cbFfbPhysics), false, NULL, NULL, 0, 1, false, cruisnBlast},
    {"FFB_PHYSICS_STEERING", N_("Physics: steering weight"),
     // xgettext:no-c-format (shown as it is)
     N_("The wheel heavier with the speed, and the tyres' resistance, in %."),
     GAME_OPTION_RANGE, FIELD(cbFfbSteering), false, NULL, NULL, 0, 200, false, cruisnBlast},
    {"FFB_PHYSICS_DRIFT", N_("Physics: drift"),
     // xgettext:no-c-format (shown as it is)
     N_("The wheel drawn towards the counter-steer while the car drifts, and the tyres' scrub, in %."),
     GAME_OPTION_RANGE, FIELD(cbFfbDrift), false, NULL, NULL, 0, 200, false, cruisnBlast},
    {"FFB_PHYSICS_ROAD", N_("Physics: road"),
     // xgettext:no-c-format (shown as it is)
     N_("What is under each wheel, the front ones the most: the asphalt's grain, other hard ground, the dirt, the grass "
        "and the water pulling to the side that is in them and lighter to steer, a knock when a front wheel goes onto "
        "another ground, the road's slope pulling downhill, in %."),
     GAME_OPTION_RANGE, FIELD(cbFfbRoad), false, NULL, NULL, 0, 200, false, cruisnBlast},
    {"FFB_PHYSICS_ENGINE", N_("Physics: engine and gears"),
     // xgettext:no-c-format (shown as it is)
     N_("The engine's shake with its revs (revving it on the start line too), the rev limiter, the knock of each gear "
        "change, and the boost's slow sway from side to side, in %."),
     GAME_OPTION_RANGE, FIELD(cbFfbEngine), false, NULL, NULL, 0, 200, false, cruisnBlast},
    {"FFB_PHYSICS_KERBS", N_("Physics: kerbs and bumps"),
     // xgettext:no-c-format (shown as it is)
     N_("Each wheel's knocks from the kerbs, the pavement's edges and the road's bumps: a front wheel's jerks the wheel "
        "to its side, a rear wheel's shakes it; and the road's waves, the wheel heavier in a dip and lighter over a "
        "crest, in %."),
     GAME_OPTION_RANGE, FIELD(cbFfbKerbs), false, NULL, NULL, 0, 200, false, cruisnBlast},
    {"FFB_PHYSICS_IMPACTS", N_("Physics: impacts"),
     // xgettext:no-c-format (shown as it is)
     N_("A rattle at each hit of a wall and a scrape along one, and a knock from the side of each object knocked "
        "over (signs, cones, glass...), on top of the game's own knocks, in %."),
     GAME_OPTION_RANGE, FIELD(cbFfbImpacts), false, NULL, NULL, 0, 200, false, cruisnBlast},
    {"FFB_PHYSICS_MENU", N_("Physics: menus"),
     // xgettext:no-c-format (shown as it is)
     N_("Outside the race, the game's own centring of the wheel: 100 % gives it at 60 % of its strength (without the "
        "physics force feedback, 25 %), in %."),
     GAME_OPTION_RANGE, FIELD(cbFfbMenu), false, NULL, NULL, 0, 200, false, cruisnBlast},
    {"FFB_PHYSICS", N_("Physics force feedback"),
     N_("Instead of the game's own force feedback, in the races and the menus: effects worked out from the car, the "
        "steering's weight growing with the speed and thick at a standstill, the counter-steer of a slide, the road's "
        "waves and each wheel's bumps, the ground under the wheels, the boost's sway, the hits of the other cars from "
        "their side, and a notch at each change in the menus. Unticked: the game's force feedback alone."),
     GAME_OPTION_SWITCH, FIELD(cbFfbPhysics), false, NULL, NULL, 0, 1, false, hummerExtreme},
    {"FFB_PHYSICS_STEERING", N_("Physics: steering weight"),
     // xgettext:no-c-format (shown as it is)
     N_("The pull back to the centre, heavier with the speed, and the steering's resistance, strong at a standstill, "
        "in %."),
     GAME_OPTION_RANGE, FIELD(cbFfbSteering), false, NULL, NULL, 0, 200, false, hummerExtreme},
    {"FFB_PHYSICS_DRIFT", N_("Physics: drift"),
     // xgettext:no-c-format (shown as it is)
     N_("The wheel drawn towards the counter-steer while the car slides, the more the faster, in %."),
     GAME_OPTION_RANGE, FIELD(cbFfbDrift), false, NULL, NULL, 0, 200, false, hummerExtreme},
    {"FFB_PHYSICS_ROAD", N_("Physics: road"),
     // xgettext:no-c-format (shown as it is)
     N_("The ground under each wheel (dirt, mud, grass, water, wood, snow, ice, asphalt, iron, rubble, rock...), each "
        "with its own grain, weight and pull, and the road's slope pulling downhill, in %."),
     GAME_OPTION_RANGE, FIELD(cbFfbRoad), false, NULL, NULL, 0, 200, false, hummerExtreme},
    {"FFB_PHYSICS_ENGINE", N_("Physics: engine and boost"),
     // xgettext:no-c-format (shown as it is)
     N_("The boost's strong sway from side to side, and the engine's light shake, in %."),
     GAME_OPTION_RANGE, FIELD(cbFfbEngine), false, NULL, NULL, 0, 200, false, hummerExtreme},
    {"FFB_PHYSICS_KERBS", N_("Physics: waves and bumps"),
     // xgettext:no-c-format (shown as it is)
     N_("The road's waves, the wheel heavier in a dip and lighter over a crest, and the knock of each front wheel's "
        "bumps to its side, in %."),
     GAME_OPTION_RANGE, FIELD(cbFfbKerbs), false, NULL, NULL, 0, 200, false, hummerExtreme},
    {"FFB_PHYSICS_IMPACTS", N_("Physics: impacts"),
     // xgettext:no-c-format (shown as it is)
     N_("The hits of the other cars, from the left, the right, the front or the rear and as hard as they are, the "
        "walls, the landings and the crashes, in %."),
     GAME_OPTION_RANGE, FIELD(cbFfbImpacts), false, NULL, NULL, 0, 200, false, hummerExtreme},
    {"FFB_PHYSICS_MENU", N_("Physics: menus"),
     // xgettext:no-c-format (shown as it is)
     N_("In the menus: the wheel held lightly in the centre with some resistance, and a notch at each change of the "
        "choice, in %."),
     GAME_OPTION_RANGE, FIELD(cbFfbMenu), false, NULL, NULL, 0, 200, false, hummerExtreme},
    {"FFB_PHYSICS", N_("Physics force feedback"),
     N_("On top of the game's own force feedback (kept as it is): effects worked out from the car, the steering's "
        "weight growing with the speed, the counter-steer of a slide and the tyres' scrub, the engine's revs and the "
        "gear changes, the road, the dirt and the bumps, the impacts from their side, the landings and the crashes. "
        "Unticked: the game's force feedback alone."),
     GAME_OPTION_SWITCH, FIELD(cbFfbPhysics), false, NULL, NULL, 0, 1, false, raceTv},
    {"FFB_PHYSICS_STEERING", N_("Physics: steering weight"),
     // xgettext:no-c-format (shown as it is)
     N_("The wheel heavier with the speed, and the tyres' resistance, in %."),
     GAME_OPTION_RANGE, FIELD(cbFfbSteering), false, NULL, NULL, 0, 200, false, raceTv},
    {"FFB_PHYSICS_DRIFT", N_("Physics: drift"),
     // xgettext:no-c-format (shown as it is)
     N_("The wheel drawn towards the counter-steer while the car slides, and the tyres' scrub while they squeal, in %."),
     GAME_OPTION_RANGE, FIELD(cbFfbDrift), false, NULL, NULL, 0, 200, false, raceTv},
    {"FFB_PHYSICS_ROAD", N_("Physics: road"),
     // xgettext:no-c-format (shown as it is)
     N_("The asphalt's grain, and the dirt rumbling, pulling the wheel about and lighter to steer, in %."),
     GAME_OPTION_RANGE, FIELD(cbFfbRoad), false, NULL, NULL, 0, 200, false, raceTv},
    {"FFB_PHYSICS_ENGINE", N_("Physics: engine and gears"),
     // xgettext:no-c-format (shown as it is)
     N_("The engine's shake with its revs, the rev limiter, and the knock of each gear change, in %."),
     GAME_OPTION_RANGE, FIELD(cbFfbEngine), false, NULL, NULL, 0, 200, false, raceTv},
    {"FFB_PHYSICS_KERBS", N_("Physics: kerbs and bumps"),
     // xgettext:no-c-format (shown as it is)
     N_("The road's bumps, and a knock to its side when a front wheel goes onto another ground, in %."),
     GAME_OPTION_RANGE, FIELD(cbFfbKerbs), false, NULL, NULL, 0, 200, false, raceTv},
    {"FFB_PHYSICS_IMPACTS", N_("Physics: impacts"),
     // xgettext:no-c-format (shown as it is)
     N_("A knock from the side of each hit (a wall, another car) and its rattle, the landings of the jumps, and a "
        "shake at each crash, in %."),
     GAME_OPTION_RANGE, FIELD(cbFfbImpacts), false, NULL, NULL, 0, 200, false, raceTv},
    {"FFB_GAIN", N_("Force feedback gain"),
     N_("This game's force, in percent, on top of the Force feedback strength. 0 (Auto): the gain the game asks of its "
        "servo board made up for, as a real cabinet's strong motor would give it: a game asking 50 % gets 200 % (OutRun 2, "
        "Hummer); one asking its full gain, 100 %. The game's own force cap still applies."),
     GAME_OPTION_RANGE, FIELD(ffbGameGain), false, NULL, NULL, 0, 400, false, servoBoard},
    {"FFB_SPRING_GAIN", N_("Spring gain"),
     // xgettext:no-c-format (shown as it is)
     N_("This game's spring, in %: its stiffness and the most force it gives, the shocks left as they are. Read "
        "instead of FFB_SPRING_GAIN of [ForceFeedback]."),
     GAME_OPTION_RANGE, FIELD(ffbSpringGain), false, NULL, NULL, 0, 400, false, springBoard},
    {"FFB_CONSTANT_GAIN", N_("Torque gain"),
     // xgettext:no-c-format (shown as it is)
     N_("This game's torque, in %: the wheel's pull in bends, and the shocks most games send as a torque. Read instead "
        "of FFB_CONSTANT_GAIN of [ForceFeedback]."),
     GAME_OPTION_RANGE, FIELD(ffbConstantGain), false, NULL, NULL, 0, 400, false, servoBoard},
    {"FFB_DAMPER_GAIN", N_("Damper gain"),
     // xgettext:no-c-format (shown as it is)
     N_("This game's damper, in %: how much the wheel resists being turned. Read instead of FFB_DAMPER_GAIN of "
        "[ForceFeedback]."),
     GAME_OPTION_RANGE, FIELD(ffbDamperGain), false, NULL, NULL, 0, 400, false, springBoard},
    {"FFB_SINE_GAIN", N_("Vibration gain"),
     // xgettext:no-c-format (shown as it is)
     N_("This game's vibration, in %. Read instead of FFB_SINE_GAIN of [ForceFeedback]."),
     GAME_OPTION_RANGE, FIELD(ffbSineGain), false, NULL, NULL, 0, 400, false, vibrationBoard},
    {"FFB_CENTRING_SPRING", N_("Centring spring"),
     // xgettext:no-c-format (shown as it is)
     N_("Hummer asks its servo board to hold the wheel at a position (the centre in a race), with a force curve of its "
        "own, while the game has the servo on: this is how strongly. 100: as the cabinet feels, 3.5 times the game's "
        "curve. 0: none. Follows the Force feedback strength and gains."),
     GAME_OPTION_RANGE, FIELD(ffbCentringSpring), false, NULL, NULL, 0, 400, false, hummer},
    {"HUMMER_FLICKER_FIX", N_("Fix the flickering"), N_("A shader patch for the flickering some graphics cards show."),
     GAME_OPTION_SWITCH, FIELD(hummerFlickerFix), false, NULL, NULL, 0, 1, true, hummer},
    {"EMULATE_ID_CARDREADER", N_("Emulate the card reader"), N_("The players' cards kept in files (Cards section)."),
     GAME_OPTION_SWITCH, FIELD(emulateIDCardReader), false, NULL, NULL, 0, 1, true, initialD},
    {"ID_STEERING_REDUCTION_PERCENTAGE", N_("Steering travel used"),
     // xgettext:no-c-format (shown as it is)
     N_("In % of the wheel's travel: a smaller turn of the wheel for a full turn in the game. 0: the whole travel."),
     GAME_OPTION_RANGE, FIELD(idSteeringPercentageReduction), true, NULL, NULL, 0, 100, false, initialD},
    {"ID5_CHINESE_LANGUAGE", N_("Chinese language"), N_("The game in Chinese (DVP-0084 and DVP-0084A)."), GAME_OPTION_SWITCH,
     FIELD(id5ChineseLanguage), false, NULL, NULL, 0, 1, true, initialD5Chinese},
    {"EMULATE_HW210_CARDREADER", N_("Emulate the card reader"), N_("The HW210 IC card reader, its cards kept in files."),
     GAME_OPTION_SWITCH, FIELD(emulateHW210CardReader), false, NULL, NULL, 0, 1, true, hw210CardReader},
    {"CARD_READER", N_("Card reader"),
     N_("Emulated: the card key and the card files, as before. The others: a real card (Aime, Banapass, FeliCa) held to "
        "a real reader of the PC picks that player's card (a file of its own per access code, or ArcServer's when "
        "[Cards] ARCSERVER is set) and inserts it; taken off the reader, it is taken out. PC/SC: ACR122U, Sony "
        "RC-S300/RC-S380; PN532 and Sega: their serial port in CARD_READER_DEVICE; AIC Pico: found by itself."),
     GAME_OPTION_CHOICE, FIELD(cardReader), false, cardReaders, cardReaderLabels, 0, 4, true, realCardGame},
    {"LGJ_RENDER_WITH_MESA", N_("Render with the Mesa patches"), N_("The shaders patched as for Mesa's drivers."),
     GAME_OPTION_SWITCH, FIELD(lgjRenderWithMesa), false, NULL, NULL, 0, 1, true, letsGoJungle},
    {"PRIMEVAL_HUNT_SCREEN_MODE", N_("Screens"), N_("Where the touch screen goes beside the main one."), GAME_OPTION_CHOICE,
     FIELD(phScreenMode), false, phModes, phModeLabels, 0, 4, true, primevalHunt},
    {"PRIMEVAL_HUNT_TEST_SCREEN_SINGLE", N_("Test menu on one screen"), N_("The test menu on the main screen alone."),
     GAME_OPTION_SWITCH, FIELD(phTestScreenSingle), false, NULL, NULL, 0, 1, true, primevalHunt},
    {"MJ4_ENABLED_ALL_THE_TIME", N_("Playable at any time"), N_("The game also runs at the hours its servers refused."),
     GAME_OPTION_SWITCH, FIELD(mj4EnabledAtT), false, NULL, NULL, 0, 1, true, mahjong},
    {"RAMBO_GUNS_SWITCH", N_("Other gun display"), N_("The cabinet's switch that changes how the guns are shown."),
     GAME_OPTION_SWITCH, FIELD(ramboGunsSwitch), false, NULL, NULL, 0, 1, true, rambo},
    {"HARLEY_ANALOG_REMAP", N_("Swap handlebar and throttle"), N_("For JVS passthrough: the two analogue channels swapped."),
     GAME_OPTION_SWITCH, FIELD(harleyAnalogRemap), false, NULL, NULL, 0, 1, true, harley},
    {"GSEVO_CROSSHAIR_ALWAYS_ON", N_("Crosshairs always shown"), "", GAME_OPTION_SWITCH, FIELD(gsevoCrosshairAlwaysOn), false,
     NULL, NULL, 0, 1, true, ghostSquad},
    {"GSEVO_CROSSHAIR_ALWAYS_OFF", N_("Crosshairs always hidden"), "", GAME_OPTION_SWITCH, FIELD(gsevoCrosshairAlwaysOff),
     false, NULL, NULL, 0, 1, true, ghostSquad},
};

const int gameOptionCount = (int)(sizeof(gameOptionTable) / sizeof(gameOptionTable[0]));

static int launchValues[sizeof(gameOptionTable) / sizeof(gameOptionTable[0])];
static bool generalChanged[sizeof(gameOptionTable) / sizeof(gameOptionTable[0])];

// The drive board on the game's first serial port; OutRun's deluxe cabinet (SP SDX) has its motion board on the
// second
const GameBoard gameBoardTable[] = {
    {N_("Drive board"), "/dev/ttyS0", "EMULATE_DRIVEBOARD", "SERIAL_1_PATH", FIELD(emulateDriveboard), FIELD(serial1Path),
     driveBoard},
    {N_("Motion board"), "/dev/ttyS1", "EMULATE_MOTIONBOARD", "SERIAL_2_PATH", FIELD(emulateMotionboard), FIELD(serial2Path),
     outrun},
    {N_("JVS I/O board"), N_("base board"), "EMULATE_JVS", "JVS_PATH", FIELD(emulateJVS), FIELD(jvsPath), lindberghJvs},
};

const int gameBoardCount = (int)(sizeof(gameBoardTable) / sizeof(gameBoardTable[0]));

static struct
{
    int emulated;
    char path[MAX_PATH_LENGTH];
} launchBoards[sizeof(gameBoardTable) / sizeof(gameBoardTable[0])];

const char *gameOptionSection(void)
{
    static char section[96];
    const char *name = getConfig()->gameShortTitle;
    if (!name || !name[0])
        return "";
    snprintf(section, sizeof(section), "Game.%s", name);
    return section;
}

int gameOptionValue(const GameOption *option)
{
    char *field = (char *)getConfig() + option->field;
    return option->isFloat ? (int)(*(float *)field + 0.5f) : *(int *)field;
}

void gameOptionSetValue(const GameOption *option, int value)
{
    char *field = (char *)getConfig() + option->field;
    if (option->isFloat)
        *(float *)field = (float)value;
    else
        *(int *)field = value;
}

void gameOptionFormat(const GameOption *option, char *buffer, size_t size)
{
    int value = gameOptionValue(option);
    if (option->kind == GAME_OPTION_SWITCH)
        snprintf(buffer, size, "%s", value ? "true" : "false");
    else if (option->kind == GAME_OPTION_CHOICE && value >= 0 && value <= option->max && option->values[value])
        snprintf(buffer, size, "%s", option->values[value]);
    else
        snprintf(buffer, size, "%d", value);
}

bool gameOptionParse(const GameOption *option, const char *text)
{
    if (option->kind == GAME_OPTION_SWITCH)
    {
        if (sameText(text, "true") || strcmp(text, "1") == 0)
            gameOptionSetValue(option, 1);
        else if (sameText(text, "false") || strcmp(text, "0") == 0)
            gameOptionSetValue(option, 0);
        else
            return false;
        return true;
    }
    if (option->kind == GAME_OPTION_CHOICE)
    {
        for (int i = 0; option->values[i]; i++)
            if (sameText(text, option->values[i]))
            {
                gameOptionSetValue(option, i);
                return true;
            }
        return false;
    }
    char *end;
    long value = strtol(text, &end, 10);
    if (end == text)
        return false;
    gameOptionSetValue(option, (int)(value < option->min ? option->min : value > option->max ? option->max : value));
    return true;
}

void gameOptionsRemember(void)
{
    for (int i = 0; i < gameOptionCount; i++)
    {
        launchValues[i] = gameOptionValue(&gameOptionTable[i]);
        generalChanged[i] = false;
    }
    for (int i = 0; i < gameBoardCount; i++)
    {
        launchBoards[i].emulated = gameBoardEmulated(&gameBoardTable[i]);
        snprintf(launchBoards[i].path, sizeof(launchBoards[i].path), "%s", gameBoardPath(&gameBoardTable[i]));
    }
}

int gameOptionLaunchValue(const GameOption *option)
{
    return launchValues[option - gameOptionTable];
}

bool gameOptionToSave(const GameOption *option)
{
    if (option->field != FIELD(ffbConstantGain) && option->field != FIELD(ffbSpringGain) &&
        option->field != FIELD(ffbDamperGain) && option->field != FIELD(ffbSineGain))
        return true;
    // Once written, a value put back to the first one is written too
    bool *changed = &generalChanged[option - gameOptionTable];
    *changed = *changed || gameOptionValue(option) != gameOptionLaunchValue(option);
    return *changed;
}

bool gameBoardEmulated(const GameBoard *board)
{
    return *(int *)((char *)getConfig() + board->emulateField) != 0;
}

const char *gameBoardPath(const GameBoard *board)
{
    return (char *)getConfig() + board->pathField;
}

void gameBoardSet(const GameBoard *board, const char *port)
{
    *(int *)((char *)getConfig() + board->emulateField) = port == NULL;
    if (port)
        snprintf((char *)getConfig() + board->pathField, MAX_PATH_LENGTH, "%s", port);
}

void gameBoardLoad(const GameBoard *board, const char *emulate, const char *path)
{
    if (emulate && (sameText(emulate, "true") || strcmp(emulate, "1") == 0))
        *(int *)((char *)getConfig() + board->emulateField) = 1;
    else if (emulate && (sameText(emulate, "false") || strcmp(emulate, "0") == 0))
        *(int *)((char *)getConfig() + board->emulateField) = 0;
    if (path)
        snprintf((char *)getConfig() + board->pathField, MAX_PATH_LENGTH, "%s", path);
}

bool gameBoardChanged(const GameBoard *board)
{
    int i = (int)(board - gameBoardTable);
    bool emulated = gameBoardEmulated(board);
    return emulated != (launchBoards[i].emulated != 0) ||
           (!emulated && strcmp(gameBoardPath(board), launchBoards[i].path) != 0);
}
