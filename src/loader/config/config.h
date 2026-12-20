#pragma once

// [Outputs] OUTPUTS_MODE: the outputs over the network (TCP/UDP, MAME's newer protocol), or as MAME's Windows version
// sends them, window messages to the tools that ask (MAMEHooker...), Windows only. One or the other.
#define OUTPUTS_MODE_NETWORK 0
#define OUTPUTS_MODE_WINDOWS 1

#include <SDL3/SDL_keycode.h>
#include "iniParser.h"
#include <stdint.h>
#include <sys/types.h>

#define MAX_PATH_LENGTH 1024

// ASPECT_RATIO: the frame the picture is shown in, and how the picture fills it
#define ASPECT_ORIGINAL 0      // the game's render resolution
#define ASPECT_4_3 1           // a 4:3 frame, the picture whole inside at its own shape (black bars)
#define ASPECT_16_9 2          // a 16:9 frame, likewise
#define ASPECT_4_3_LETTERBOX 3 // 4:3 (the older name)
#define ASPECT_4_3_STRETCH 4   // a 4:3 frame the picture fills, deformed (a 16:9 game squeezed)
#define ASPECT_16_9_STRETCH 5  // a 16:9 frame the picture fills, deformed (a 4:3 game widened)
#define ASPECT_4_3_CROP 6      // a 4:3 frame the picture fills, cut on the sides (CROP_POSITION)
#define ASPECT_16_9_CROP 7     // a 16:9 frame the picture fills, cut above and below (CROP_POSITION)
#define ASPECT_ULTRA_WIDE 8    // 21:9: as ORIGINAL; a game in ultraWideGame() with an internal resolution wider than 16:9
                               // shows more on the sides, in a frame of that shape (renderScale.c)

// DISPLAY_MODE
#define DISPLAY_WINDOW 0             // a window at the aspect ratio, square pixels
#define DISPLAY_WINDOW_STRETCH 1     // the picture fills the window
#define DISPLAY_FULLSCREEN 2         // full screen at the aspect ratio, the screen set to the game's resolution
#define DISPLAY_FULLSCREEN_STRETCH 3 // the picture fills the screen
#define DISPLAY_BORDERLESS 4         // a borderless window over the screen at the desktop's resolution, the aspect ratio
#define DISPLAY_BORDERLESS_STRETCH 5 // the picture fills it
#define INPUT_STRING_LENGTH 256

#define AFTER_BURNER_CLIMAX_SBLR 0xa3c246e2                       // DVP-0009
#define AFTER_BURNER_CLIMAX_SBLR_REVA 0xe657b1c0                  // DVP-0009A
#define AFTER_BURNER_CLIMAX_SBLR_REVB 0xdb9d8396                  // DVP-0009B
#define AFTER_BURNER_CLIMAX_SDX_SBMN 0xc042a0a2                   // DVP-0018
#define AFTER_BURNER_CLIMAX_SDX_SBMN_REVA 0xcb768831              // DVP-0018A
#define AFTER_BURNER_CLIMAX_SE_SBLR 0x86df4e64                    // DVP-0031
#define AFTER_BURNER_CLIMAX_SE_SBLR_REVA 0x684352f4               // DVP-0031A
#define DEAD_HEAT_RIDERS 0x5d3df1cd                               // Namco, DH RIDERS rev. 1247
#define DEAD_HEAT_US 0x7a3a5554                                   // Namco ES1, US DRIVE rev. 6273
#define GAELCO_TUNING_RACE 0x66c6a2e5                             // Gaelco PC, Championship Tuning Race
#define GHOST_SQUAD_EVOLUTION_SBNJ 0x455edaec                     // DVP-0029A
#define HARLEY_DAVIDSON_SBRG 0xb1dd1c12                           // DVP-5007
#define HUMMER_SBQN 0xf3778f44                                    // DVP-0057
#define HUMMER_SBQN_REVB 0x4e6d5c64                               // DVP-0057B
#define HUMMER_EXTREME_SBST 0x7129c32b                            // DVP-0079
#define HUMMER_EXTREME_MDX_SBTL 0xfeaf8484                        // DVP-0083
#define INITIALD_4_SBML_REVA 0x361d1cbe                           // DVP-0019A
#define INITIALD_4_SBML_REVB 0x606914be                           // DVP-0019B
#define INITIALD_4_SBML_REVC 0x50f1c269                           // DVP-0019C
#define INITIALD_4_SBML_REVD 0xba380f8a                           // DVP-0019D
#define INITIALD_4_SBML_REVG 0x6cb19701                           // DVP-0019G
#define INITIALD_4_SBML_REVZ 0xeda16488                           // DVP-0019Z
#define INITIALD_4_SBML_SERVERBOX 0x678f4320                      // DVP-0019
#define INITIALD_4_EXP_SBNK_REVB 0xd0c64f3                        // DVP-0030B
#define INITIALD_4_EXP_SBNK_REVC 0x65ea22e3                       // DVP-0030C
#define INITIALD_4_EXP_SBNK_REVD 0x62cc73a9                       // DVP-0030D
#define INITIALD_5_JAP_SBQZ_REVA 0xb3183112                       // DVP-0070A
#define INITIALD_5_JAP_SBQZ_REVC 0xda04e5e0                       // DVP-0070C
#define INITIALD_5_JAP_SBQZ_REVF 0xfc3dc85d                       // DVP-0070F
#define INITIALD_5_JAP_SBQZ_SERVERBOX 0x5fd379cd                  // DVP-0070A
#define INITIALD_5_EXP_SBRY 0x701b88cf                            // DVP-0075
#define INITIALD_5_EXP20_SBTS 0x77c6b58b                          // DVP-0084
#define INITIALD_5_EXP20_SBTS_REVA 0xd4910e75                     // DVP-0084A
#define LETS_GO_JUNGLE_SBLU 0xb1c8c901                            // DVP-0011
#define LETS_GO_JUNGLE_SBLU_REVA 0xc697c4fb                       // DVP-0011A
#define LETS_GO_JUNGLE_SBNR_SPECIAL 0x240beedc                    // DVP-0036A
#define MAXIMUM_HEAT_3D 0xf932e88e                                // Namco ES1, US DRIVE rev. 8807
#define NIRIN 0x71e72ff6                                          // Namco ES1, NRN100-4-NA-DAT0-A37
#define WANGAN_MIDNIGHT_MT3 0xec016afd                            // Namco N2, Maximum Tune 3 Export
#define WANGAN_MIDNIGHT_MT3DX 0x85a0e7ab                          // Namco N2, Maximum Tune 3DX+ Japan
#define MJ4_SBPN_REVG 0x57813a7                                   // DVP-0049G
#define MJ4_EVO_SBTA 0xb785a0e9                                   // DVP-0081
#define OUTRUN_2_SP_SDX_SBMB 0x92c196d5                           // DVP-0015
#define OUTRUN_2_SP_SDX_SBMB_REVA 0x4debd5f0                      // DVP-0015A
#define OUTRUN_2_SP_SDX_SBMB_REVA_TEST 0x6b2d5c46                 // DVP-0015A
#define OUTRUN_2_SP_SDX_SBMB_REVA_TEST2 0x4ee20716                // DVP-0015A
#define OUTRUN_2_SP_SDX_SBMB_TEST 0xf1c89eae                      // DVP-0015
#define PRIMEVAL_HUNT_SBPP 0x6868215c                             // DVP-0048A
#define QUIZ_AXA_SBMS 0x434dee4                                   // DVP-0025H
#define QUIZ_AXA_SBUR_LIVE 0x7103fafc                             // DVP-0087D
#define RAMBO_SBQL 0x48f49dd                                      // DVP-0069
#define RAMBO_SBSS_CHINA 0xad864fec                               // DVP-0078
#define RING_RIDERS 0xeb10f0c5                                    // Gaelco PC, Ring Riders
#define R_TUNED_SBQW 0xa68d053d                                   // DVP-0060
#define SEGABOOT 0x0027                                           // DVP-????
#define SEGABOOT_2_4 0x38d56318                                   // DVP-????
#define SEGABOOT_2_4_SYM 0xa518b18b                               // DVP-????
#define SEGABOOT_2_6 0x0030                                       // DVP-????
#define SEGA_RACE_TV_SBPF 0xb30ab16a                              // DVP-0044
#define TOKYO_COP 0x0bbe26aa                                      // Gaelco PC, Tokyo Cop
#define CRUISN_BLAST 0xddaf18ba                                   // Raw Thrills, Cruis'n Blast 1.25 (the dump of `game`)
#define THE_HOUSE_OF_THE_DEAD_4_SBLC_REVA 0x226281ad              // DVP-0003A
#define THE_HOUSE_OF_THE_DEAD_4_SBLC_REVA_TEST 0x1d1160aa         // DVP-0003A
#define THE_HOUSE_OF_THE_DEAD_4_SBLC_REVB 0xad652b5               // DVP-0003B
#define THE_HOUSE_OF_THE_DEAD_4_SBLC_REVB_TEST 0xbb24fef8         // DVP-0003B
#define THE_HOUSE_OF_THE_DEAD_4_SBLC_REVC 0xe213414d              // DVP-0003C
#define THE_HOUSE_OF_THE_DEAD_4_SBLC_REVC_TEST 0x6210582b         // DVP-0003C
#define THE_HOUSE_OF_THE_DEAD_4_SPECIAL_SBLS 0x8a7c4ac7           // DVP-0010
#define THE_HOUSE_OF_THE_DEAD_4_SPECIAL_SBLS_TEST 0xb896a44a      // DVP-0010
#define THE_HOUSE_OF_THE_DEAD_4_SPECIAL_SBLS_REVB 0x7d6ab3e3      // DVP-0010B
#define THE_HOUSE_OF_THE_DEAD_4_SPECIAL_SBLS_REVB_TEST 0xae47a9fc // DVP-0010B
#define THE_HOUSE_OF_THE_DEAD_EX_SBRC 0x20115a92                  // DVP-0063
#define THE_HOUSE_OF_THE_DEAD_EX_SBRC_TEST 0xd58a0053             // DVP-0063
#define TOO_SPICY_SBMV 0x46bb306e                                 // DVP-0027A
#define TOO_SPICY_SBMV_TEST 0x6510b2e6                            // DVP-0027A
#define UNKNOWN 0xFFFFFFFF                                        // ????????
#define VIRTUA_FIGHTER_5_SBLM 0x71722584                          // DVP-0008
#define VIRTUA_FIGHTER_5_SBQU_REVA 0x9745abb6                     // DVP-0008A
#define VIRTUA_FIGHTER_5_SBQU_REVB 0x8953bd52                     // DVP-0008B
#define VIRTUA_FIGHTER_5_SBQU_REVE 0x4c2edbf6                     // DVP-0008E
#define VIRTUA_FIGHTER_5_SBLM_EXPORT 0xec474630                   // DVP-0043
#define VIRTUA_FIGHTER_5_FINAL_SHOWDOWN_SBUV_REVA 0xbae2be62      // DVP-5019A
#define VIRTUA_FIGHTER_5_FINAL_SHOWDOWN_SBXX_REVB 0x7cee1d81      // DVP-5020
#define VIRTUA_FIGHTER_5_FINAL_SHOWDOWN_SBXX_REVB_6000 0x34c0d02  // DVP-5020 ver 6.00 (Weird public version)
#define VIRTUA_FIGHTER_5_SBQU_R 0x79db39d                         // DVP-5004
#define VIRTUA_FIGHTER_5_SBQU_R_REVD 0x443b6d07                   // DVP-5004D
#define VIRTUA_FIGHTER_5_SBQU_R_REVG 0x4702ae73                   // DVP-5004G
#define VIRTUA_TENNIS_3_SBKX 0x7a021b5                                 // DVP-0005
#define VIRTUA_TENNIS_3_SBKX_TEST 0x3bfbd11e                           // DVP-0005
#define VIRTUA_TENNIS_3_SBKX_REVA 0xa9a10e32                           // DVP-0005A
#define VIRTUA_TENNIS_3_SBKX_REVA_TEST 0xdbcf31c1                      // DVP-0005A
#define VIRTUA_TENNIS_3_SBKX_REVB 0x67776c01                           // DVP-0005B
#define VIRTUA_TENNIS_3_SBKX_REVB_TEST 0xc689beeb                      // DVP-0005B
#define VIRTUA_TENNIS_3_SBKX_REVC 0x55345ed0                           // DVP-0005C
#define VIRTUA_TENNIS_3_SBKX_REVC_TEST 0xdd7c4fea                      // DVP-0005C

typedef enum
{
    SATELLITE = 0x80,
    SERVER = 0x81,
    TV = 0x82,
    TERMINAL = 0x83
} VF5CabinetMode;

typedef enum
{
    YELLOW,
    RED,
    BLUE,
    SILVER,
    REDEX
} Colour;

typedef enum
{
    WORKING,
    NOT_WORKING
} GameStatus;

typedef enum
{
    NOREGION = -1,
    JP = 0,
    US = 1,
    EX = 2
} GameRegion;

typedef enum
{
    SHOOTING,
    DRIVING,
    DIGITAL,
    FLYING,
    MAHJONG
} GameType;

typedef enum
{
    GROUP_UNKNOWN,
    GROUP_ABC,
    GROUP_DEAD_HEAT, // Namco: Dead Heat, Maximum Heat 3D, Dead Heat Riders, Nirin, Maximum Tune 3
    GROUP_GAELCO,    // Gaelco PC: Ring Riders, Tokyo Cop, Championship Tuning Race
    GROUP_HOD4,
    GROUP_HOD4_TEST,
    GROUP_HOD4_SP,
    GROUP_HOD4_SP_TEST,
    GROUP_HUMMER,
    GROUP_ID4_EXP,
    GROUP_ID4_JAP,
    GROUP_ID5,
    GROUP_ID_SERVERBOX,
    GROUP_LGJ,
    GROUP_OUTRUN,
    GROUP_OUTRUN_TEST,
    GROUP_RAMBO,
    GROUP_VF5,
    GROUP_VT3,
    GROUP_VT3_TEST
} GameGroup;

typedef enum
{
    AUTO_DETECT_GPU,
    NVIDIA_GPU,
    AMD_GPU,
    ATI_GPU,
    INTEL_GPU,
    UNKNOWN_GPU,
    ERROR_GPU
} GpuType;

typedef struct
{
    unsigned int service;
    unsigned int start;
    unsigned int coin;
    unsigned int up;
    unsigned int down;
    unsigned int left;
    unsigned int right;
    unsigned int button1;
    unsigned int button2;
    unsigned int button3;
    unsigned int button4;
    unsigned int button5;
    unsigned int button6;
    unsigned int button7;
    unsigned int button8;
} PlayerKeyMapping;

typedef struct
{
    unsigned int test;
    PlayerKeyMapping player1;
    PlayerKeyMapping player2;
} KeyMapping;

typedef enum
{
    SEGA_TYPE_1,
    SEGA_TYPE_3
} JVSIOType;

typedef struct
{
    // Test button
    char test[INPUT_STRING_LENGTH];

    // Exit game
    char exit_game[INPUT_STRING_LENGTH];

    // Player 1 controls
    char player1_button_start[INPUT_STRING_LENGTH];
    char player1_button_service[INPUT_STRING_LENGTH];
    char player1_button_up[INPUT_STRING_LENGTH];
    char player1_button_down[INPUT_STRING_LENGTH];
    char player1_button_left[INPUT_STRING_LENGTH];
    char player1_button_right[INPUT_STRING_LENGTH];
    char player1_button_1[INPUT_STRING_LENGTH];
    char player1_button_2[INPUT_STRING_LENGTH];
    char player1_button_3[INPUT_STRING_LENGTH];
    char player1_button_4[INPUT_STRING_LENGTH];
    char player1_button_5[INPUT_STRING_LENGTH];
    char player1_button_6[INPUT_STRING_LENGTH];
    char player1_button_7[INPUT_STRING_LENGTH];
    char player1_button_8[INPUT_STRING_LENGTH];
    char player1_button_9[INPUT_STRING_LENGTH];
    char player1_button_10[INPUT_STRING_LENGTH];
    char player1_coin[INPUT_STRING_LENGTH];

    // Player 2 controls
    char player2_button_start[INPUT_STRING_LENGTH];
    char player2_button_service[INPUT_STRING_LENGTH];
    char player2_button_up[INPUT_STRING_LENGTH];
    char player2_button_down[INPUT_STRING_LENGTH];
    char player2_button_left[INPUT_STRING_LENGTH];
    char player2_button_right[INPUT_STRING_LENGTH];
    char player2_button_1[INPUT_STRING_LENGTH];
    char player2_button_2[INPUT_STRING_LENGTH];
    char player2_button_3[INPUT_STRING_LENGTH];
    char player2_button_4[INPUT_STRING_LENGTH];
    char player2_button_5[INPUT_STRING_LENGTH];
    char player2_button_6[INPUT_STRING_LENGTH];
    char player2_button_7[INPUT_STRING_LENGTH];
    char player2_button_8[INPUT_STRING_LENGTH];
    char player2_button_9[INPUT_STRING_LENGTH];
    char player2_button_10[INPUT_STRING_LENGTH];
    char player2_coin[INPUT_STRING_LENGTH];

    // Analogue inputs
    char analogue_1[INPUT_STRING_LENGTH];
    char analogue_2[INPUT_STRING_LENGTH];
    char analogue_3[INPUT_STRING_LENGTH];
    char analogue_4[INPUT_STRING_LENGTH];
    char analogue_5[INPUT_STRING_LENGTH];
    char analogue_6[INPUT_STRING_LENGTH];
    char analogue_7[INPUT_STRING_LENGTH];
    char analogue_8[INPUT_STRING_LENGTH];

    int analogue_deadzone_start[8];
    int analogue_deadzone_middle[8];
    int analogue_deadzone_end[8];
} ArcadeInputs;

typedef struct
{
    int emulateRideboard;
    int emulateDriveboard;
    int emulateMotionboard;
    int emulateHW210CardReader;
    int emulateIDCardReader;
    int idCardFileAutoload;
    int emulateTouchscreen;
    char cardFile1[MAX_PATH_LENGTH];
    char cardFile2[MAX_PATH_LENGTH];
    char idCardFolder[MAX_PATH_LENGTH];
    char arcServer[MAX_PATH_LENGTH];  // [Cards] ARCSERVER: host[:port] keeping the Initial D 4/5 and Maximum Tune 3 cards
    char aimeAccessCode[32];           // [Cards] AIME_ACCESS_CODE: the 20 digits picking the player's card
    int cardReader;                    // [Cards] CARD_READER: NfcReaderMode, EMULATED (0) or a real reader (nfcReader.h)
    char cardReaderDevice[128];        // [Cards] CARD_READER_DEVICE: the reader's name part or its serial port
    int emulateJVS;
    int fullscreen;
    int aspectRatio; // ASPECT_*
    int cropPosition; // CROP_POSITION, the part kept by the cropped aspect ratios: -100 left or top, 0 the middle, 100
                      // right or bottom
    int cropBarrel;   // CROP_BARREL: the cropped aspect ratios bend the parts they would cut onto the frame's edges, as
                      // on a cylinder seen from the front, instead of cutting them
    int barrelCenter; // BARREL_CENTER, the frame's middle shown undistorted, in % of the frame (0 to 100)
    int barrelRadius; // BARREL_RADIUS, the cylinder's radius in % of the frame: small bends hard at the edge, large
                      // compresses evenly
    int internalWidth;  // WIDTH as the ini gives it, the game's render width; 0 for AUTO, the game's native one
    int internalHeight; // HEIGHT, likewise
    int displayMode; // DISPLAY_*, -1 when only FULLSCREEN was given
    int displayIndex; // DISPLAY_INDEX, the screen the window opens on: 0 the first
    char eepromPath[MAX_PATH_LENGTH];
    char sramPath[MAX_PATH_LENGTH];
    char libCgPath[MAX_PATH_LENGTH];
    char jvsPath[MAX_PATH_LENGTH];
    char serial1Path[MAX_PATH_LENGTH];
    char serial2Path[MAX_PATH_LENGTH];
    char tempWrites[1024]; // [Paths] TEMP_WRITES: the files still written when the write folder is refused (writeDir.c)
    int width;
    int height;
    int boostRenderRes;
    Colour lindberghColour;
    GameStatus gameStatus;
    GameType gameType;
    GameGroup gameGroup;
    KeyMapping keymap;
    uint32_t crc32;
    GameRegion region;
    int freeplay;
    int showDebugMessages;
    int logFile; // LOG_FILE: the console's lines of a run also in linuxloader.log (log/logFile.c), at its start
    int useAltJvsPassthrough;
    char *gameID;
    char *gameTitle;
    char *gameShortTitle;
    char *gameDVP;
    Colour gameLindberghColour;
    char *gameReleaseYear;
    char *gameNativeResolutions;
    GpuType GPUVendor;
    char *GPUVendorString;
    JVSIOType jvsIOType;
    int hummerFlickerFix;
    int keepAspectRatio;
    int scalingFilterNearest;
    int fpsLimiter;
    float fpsTarget;
    int vsync;
    int lgjRenderWithMesa;
    int ramboGunsSwitch;
    int harleyAnalogRemap;
    int id5ChineseLanguage;
    float idSteeringPercentageReduction;
    int phScreenMode;
    int phTestScreenSingle;
    VF5CabinetMode vf5CabinetMode;
    int disableBuiltinFont;
    int disableBuiltinLogos;
    int hideCursor;
    int customCursorEnabled;
    char customCursor[MAX_PATH_LENGTH];
    int customCursorWidth;
    int customCursorHeight;
    char touchCursor[MAX_PATH_LENGTH];
    int touchCursorWidth;
    int touchCursorHeight;
    int mj4EnabledAtT;
    int enableNetworkPatches;
    int outputsNetwork; // [Outputs] OUTPUTS_NETWORK: the outputs sent, the way OUTPUTS_MODE says
    int outputsMode;    // [Outputs] OUTPUTS_MODE: OUTPUTS_MODE_NETWORK or OUTPUTS_MODE_WINDOWS
    int outputsNetworkPort;
    int outputsNetworkUdpPort;
    int ffbStrength;
    int ffbInvert; // [ForceFeedback] FFB_INVERT: the drive board's torque pushes the other way
    // [ForceFeedback] FFB_CONSTANT_GAIN, FFB_SPRING_GAIN, FFB_DAMPER_GAIN, FFB_SINE_GAIN: each effect's own gain, in
    // percent, on top of FFB_STRENGTH
    int ffbConstantGain;
    int ffbSpringGain;
    int ffbDamperGain;
    int ffbSineGain;
    int ffbGameGain; // [Game.<short name>] FFB_GAIN: this game's force in percent; 0 (AUTO) makes up for the gain it
                     // asks of its servo board (83: 50 % gives 200 %)
    int ffbCentringSpring; // [Game.<short name>] FFB_CENTRING_SPRING: the force Hummer's board holds the wheel at the
                           // position the game sends (87) with, in percent; 100 is 3.5 times the force curve the game
                           // asks (F1), as the cabinet feels; Hummer: 100 by default, else 0
    // [Game.<short name>] SOUND_MUSIC, SOUND_EFFECTS, SOUND_VOICES, SOUND_CARS: OutRun 2 SP SDX Rev A's mix, each group
    // in percent of the game's own level (patch.c, or2SoundMixer); no sound goes above the full scale
    int or2SoundMusic;
    int or2SoundEffects;
    int or2SoundVoices;
    int or2SoundCars;
    // [Game.<short name>] FFB_PHYSICS: OutRun 2 SP SDX Rev A's own force feedback, worked out from the car instead of
    // the drive board's frames (outrunFfb.c); FFB_PHYSICS_STEERING, _DRIFT, _ROAD, _ENGINE, _IMPACTS, _MENU: each
    // part's force in percent
    int ffbPhysics;
    int ffbPhysicsSteering;
    int ffbPhysicsDrift;
    int ffbPhysicsRoad;
    int ffbPhysicsEngine;
    int ffbPhysicsImpacts;
    int ffbPhysicsMenu;
    // [Game.<short name>] FFB_PHYSICS for Cruis'n Blast, SEGA Race TV and Hummer Extreme (the same keys as OutRun's, off
    // by default): their effects worked out from the car, on top of the game's own force feedback
    // (rawthrills/cruisnBlastFfb.c, lindbergh/srtvFfb.c) or instead of it (lindbergh/hummerFfb.c);
    // FFB_PHYSICS_STEERING, _DRIFT, _ROAD, _ENGINE, _KERBS, _IMPACTS, _MENU (not Race TV's):
    // each part's force in percent
    int cbFfbPhysics;
    int cbFfbSteering;
    int cbFfbDrift;
    int cbFfbRoad;
    int cbFfbEngine;
    int cbFfbKerbs;
    int cbFfbImpacts;
    int cbFfbMenu;
    char ffbDevice[128]; // [ForceFeedback] FFB_DEVICE: AUTO or the name of the device the effects go to
    char gamesDir[MAX_PATH_LENGTH]; // [Launcher] GAMES_DIR: the folder the game picker lists
    char language[16];              // [Launcher] LANGUAGE: auto, en or a lang/*.po's name (fr)
    int settingsMenu;               // [Launcher] SETTINGS_MENU: Tab opens the settings over a running game
    char idIpSeat1[16];
    char idIpSeat2[16];
    char idSeat[16]; // Initial D 4 / 5: the seat (S, 1, 2), empty: the test menu's
    char nicName[20];
    char or2IP[16];
    char or2Netmask[16];
    char IpCab1[16];
    char IpCab2[16];
    char IpCab3[16];
    char IpCab4[16];
    char tooSpicyIpCab1[16];
    char tooSpicyIpCab2[16];
    char srtvIP[16];
    char localLinkIP[16]; // [Network] LOCAL_LINK_ADDRESS: this copy's address on a link on one PC (127.0.0.2...)
    int linkId;           // [Network] LINK_ID: this cabinet's number in the link, written into the game's settings; 0 none
    int linkCabinets;     // [Network] LINK_CABINETS: how many cabinets the link has, likewise; 0 none
    float cpuFreqGhz;
    ArcadeInputs arcadeInputs;
    int inputMode; // 0 = both, 1 = SDL, 2 = EVDEV only
    int buttonsFromOne; // the controls page numbers a joystick's buttons from 1 (Windows, vJoy), controls.ini from 0 (SDL)
    int skipOutrunCabinetCheck;
    int outrunWideScreen; // [Game.<short name>] WIDE_SCREEN: OutRun 2 SP SDX drawn wider than its 5:3 (patchResolution.c)
    float whiteBorderPercentage;
    float blackBorderPercentage;
    int borderEnabled;
    int enableCrosshairs;
    int gsevoCrosshairAlwaysOn;
    int gsevoCrosshairAlwaysOff;
    int noCardReader; // Maximum Tune 3: played as with CARD R/W OFF; 0: the test menu decides, reader-printer emulated
    int lanLink;      // [Game.<short name>] LINK: 0 OFF (the test menu decides), 1 AUTO (redirections/lanLink.c)
    int lanLinkWait;  // LINK = AUTO: the launch window, from the first cabinet started, in ms
    // Dead Heat and Maximum Heat 3D's camera, [Game.<short name>] CAMERA: AUTO (the PC's first camera, else the still
    // picture), PICTURE (always the still picture), OFF (no camera), or a camera's name; CAMERA_PICTURE: the
    // still picture, a JPG or PNG (none: black)
    char camera[MAX_PATH_LENGTH];
    char cameraPicture[MAX_PATH_LENGTH];
    int stereo3d; // Maximum Heat 3D: its stereoscopic picture (lines for each eye in turn), off: 2D
    char p1CrossHairPath[MAX_PATH_LENGTH];
    char p2CrossHairPath[MAX_PATH_LENGTH];
    int customCrossHairWidth;
    int customCrossHairHeight;
    int fpsOverlayEnabled;
    int fpsOverlayPosition;
} EmulatorConfig;

#ifdef __cplusplus
extern "C" {
#endif

int initConfig(const char *configFilePath);
// --set SECTION.KEY=VALUE on the command line: applied over the ini file's values (initConfig)
void configAddOverride(const char *assignment);
// Those settings written over an ini's values: initConfig's, and the log file's choice before the game starts
void configApplyOverrides(IniConfig *ini);
// The ini file the game's settings came from: the one given, or <short name>.ini beside linuxloader.ini for this game
const char *getConfigFilePath(void);
void setDefaultValues(EmulatorConfig *cfg);
EmulatorConfig *getConfig();
int loadConfigFile(const char *configFilePath);
// The settings of the game crc32 names as it reads them from configFilePath, [Game.<short name>] included (the picker's
// "Game options" window): 1 for a game not known
int loadGameConfigFile(const char *configFilePath, uint32_t crc32);
// A game whose ultra wide picture (an internal resolution wider than 16:9) was tested; the others keep the size set,
// without more shown on the sides
int ultraWideGame(void);
char *getGameName();
char *getDvpName();
void formatWindowTitle(char *buffer, size_t size, double fps);
const char *buildEdition(void);
char *getGameId();
int getGameLindberghColour();
char *getGameReleaseYear();
char *getGameNativeResolutions();
const char *getLindberghColourString(Colour lindberghColour);
const char *getGameRegionString(GameRegion region);
const char *getGpuTypeString(GpuType gpuType);
extern SDL_Keycode getSDLKeycode(const char *input);

#ifdef __cplusplus
}
#endif
