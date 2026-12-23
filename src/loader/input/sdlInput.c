#ifdef _MSC_VER
#include <windows.h> // MSVC's GL/gl.h needs WINGDIAPI/APIENTRY
#endif
#include <GL/gl.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_joystick.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_scancode.h>
#include <libgen.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "../graphics/blitStretching.h"
#include "../agent/agent.h"
#include "../config/config.h"
#include "../graphics/crossHair.h"
#include "../hardware/lindbergh/forceFeedback.h"
#include "../config/iniParser.h"
#include "sdlInput.h"
#include "../hardware/lindbergh/jvs.h"
#include "../log/log.h"
#include "../redirections/writeDir.h"
#include "../hardware/lindbergh/touchScreen.h"
#include "../graphics/sdlCalls.h"
#include "../mainShared.h"
#include "../graphics/overlayMsgs.h"
#include "wiimoteEvdev.h"
#include "../hardware/namco/deadHeatIo.h"
#include "../hardware/namco/n2CardPrinter.h"

// --- GLOBAL STATE AND MAPPINGS ---
ActionState gActionStates[MAX_ENTITIES][NUM_LOGICAL_ACTIONS];
JVSActionMapping gJvsMap[MAX_ENTITIES][NUM_LOGICAL_ACTIONS];
static SDL_AtomicInt gKeypad; // the cabinet keypad's keys held, bit k for key k (JVS_CALL_KEYPAD)

static void setKeypadKey(int key, bool held)
{
    int bit = 1 << key, keys;
    do
        keys = SDL_GetAtomicInt(&gKeypad);
    while (!SDL_CompareAndSwapAtomicInt(&gKeypad, keys, held ? keys | bit : keys & ~bit));
}

int sdlInputKeypad(void)
{
    return SDL_GetAtomicInt(&gKeypad);
}
static char gLoadedControlsPath[1024] = ""; // the controls.ini the bindings came from, empty for the built-in ones
ChangedAction gChangedActions[NUM_LOGICAL_ACTIONS * MAX_ENTITIES];
LogicalActionProperties gActionProperties[MAX_ENTITIES][NUM_LOGICAL_ACTIONS];
int gNumChangedActions = 0;
// ExitGame pressed since the last processChangedActions. A frozen or loading game reads the press and the release
// together, and the action's state alone no longer shows the press
static bool gExitPressed = false;
SDLControllers sdlJoysticks;
float gLastGunNormX[MAX_ENTITIES];
float gLastGunNormY[MAX_ENTITIES];
int gLastGunXDir[MAX_ENTITIES];
int gLastGunYDir[MAX_ENTITIES];
float gShakeValue[MAX_ENTITIES];
float gShakeIncreaseRate = 10.0f;
float gShakeDecayRate = 0.95f;
float gShakeMinScreenFraction = 0.15f;

ComboGroup gComboGroups[MAX_COMBINATION_GROUPS] = {0};
int gNumComboGroups = 0;

// --- NEW GLOBALS FOR GUID MAPPING ---
char gPlayerGUIDs[MAX_PLAYERS + 1][33]; // +1 for SYSTEM, 33 for 32 chars + null terminator
bool gPlayerGUIDsDirty = false;         // Flag to check if we need to save the INI

// Direct lookup tables for high-performance event handling
BindingPair gKeyBindings[SDL_SCANCODE_COUNT];
BindingPair gMouseButtonBindings[MAX_MOUSE_BUTTONS];
ControlBinding gMouseAxisBindings[2]; // 0=X, 1=Y
BindingPair gJoyAxisBindings[MAX_JOYSTICKS][MAX_JOY_AXES];
BindingPair gJoyButtonBindings[MAX_JOYSTICKS][MAX_JOY_BUTTONS];
BindingPair gControllerAxisBindings[MAX_JOYSTICKS][SDL_GAMEPAD_AXIS_COUNT];
BindingPair gControllerButtonBindings[MAX_JOYSTICKS][SDL_GAMEPAD_BUTTON_COUNT];
HatBinding gJoyHatBindings[MAX_JOYSTICKS][MAX_JOY_HATS];
bool gTriggerInsertKey = false;

extern uint32_t gId;
extern int gGrp;
extern int gWidth;
extern int gHeight;
int widthOri;
int heightOri;
extern SDL_Window *g_SdlWindow;
extern bool sdlInputInitialized;

extern Dest dest;

extern int phX, phY, phW, phH;
extern int phYWin;
int phIsDragging = 0;

extern bool eloMousePressed;
int eloMouseX = 0;
int eloMouseY = 0;
extern int drawableW;
extern int drawableH;
extern bool eloTouchedInsideScreen;

extern bool gTriggerInsertKey;

int jvsAnalogueMaxValue;
int jvsAnalogueCenterValue;

GameType gameType;

// Map between string names and LogicalAction enums for INI parsing.
const struct
{
    const char *name;
    LogicalAction action;
} gActionNameMap[] = {{"Test", LA_Test},
                      {"Coin", LA_Coin},
                      {"GearUp", LA_GearUp},
                      {"GearDown", LA_GearDown},
                      {"ViewChange", LA_ViewChange},
                      {"MusicChange", LA_MusicChange},
                      {"Boost", LA_Boost},
                      {"BoostRight", LA_BoostRight},
                      {"Start", LA_Start},
                      {"Service", LA_Service},
                      {"Up", LA_Up},
                      {"Down", LA_Down},
                      {"Left", LA_Left},
                      {"Right", LA_Right},
                      {"Button1", LA_Button1},
                      {"Button2", LA_Button2},
                      {"Button3", LA_Button3},
                      {"Button4", LA_Button4},
                      {"Button5", LA_Button5},
                      {"Button6", LA_Button6},
                      {"Button7", LA_Button7},
                      {"Button8", LA_Button8},
                      {"Button9", LA_Button9},
                      {"Button10", LA_Button10},
                      {"Trigger", LA_Trigger},
                      {"OutOfScreen", LA_OutOfScreen},
                      {"Reload", LA_Reload},
                      {"GunButton", LA_GunButton},
                      {"ActionButton", LA_ActionButton},
                      {"PedalLeft", LA_PedalLeft},
                      {"PedalRight", LA_PedalRight},
                      {"Steer", LA_Steer},
                      {"Gas", LA_Gas},
                      {"Brake", LA_Brake},
                      {"GunX", LA_GunX},
                      {"GunY", LA_GunY},
                      {"Steer_Left", LA_Steer_Left},
                      {"Steer_Right", LA_Steer_Right},
                      {"Gas_Digital", LA_Gas_Digital},
                      {"Brake_Digital", LA_Brake_Digital},
                      {"Flying_X", LA_Flying_X},
                      {"Flying_Left", LA_Flying_Left},
                      {"Flying_Right", LA_Flying_Right},
                      {"Flying_Y", LA_Flying_Y},
                      {"Flying_Up", LA_Flying_Up},
                      {"Flying_Down", LA_Flying_Down},
                      {"GunTrigger", LA_GunTrigger},
                      {"MissileTrigger", LA_MissileTrigger},
                      {"ClimaxSwitch", LA_ClimaxSwitch},
                      {"Throttle", LA_Throttle},
                      {"Throttle_Accelerate", LA_Throttle_Accelerate},
                      {"Throttle_Slowdown", LA_Throttle_Slowdown},
                      {"CardInsert", LA_CardInsert},
                      {"Card1Insert", LA_Card1Insert},
                      {"Card2Insert", LA_Card2Insert},
                      {"ButtonA", LA_A},
                      {"ButtonB", LA_B},
                      {"ButtonC", LA_C},
                      {"ButtonD", LA_D},
                      {"ButtonE", LA_E},
                      {"ButtonF", LA_F},
                      {"ButtonG", LA_G},
                      {"ButtonH", LA_H},
                      {"ButtonI", LA_I},
                      {"ButtonJ", LA_J},
                      {"ButtonK", LA_K},
                      {"ButtonL", LA_L},
                      {"ButtonM", LA_M},
                      {"ButtonN", LA_N},
                      {"ButtonReach", LA_Reach},
                      {"ButtonChi", LA_Chi},
                      {"ButtonPon", LA_Pon},
                      {"ButtonKan", LA_Kan},
                      {"ButtonAgari", LA_Agari},
                      {"ButtonCancel", LA_Cancel},
                      {"Keypad0", LA_Keypad0},
                      {"Keypad1", LA_Keypad1},
                      {"Keypad2", LA_Keypad2},
                      {"Keypad3", LA_Keypad3},
                      {"Keypad4", LA_Keypad4},
                      {"Keypad5", LA_Keypad5},
                      {"Keypad6", LA_Keypad6},
                      {"Keypad7", LA_Keypad7},
                      {"Keypad8", LA_Keypad8},
                      {"Keypad9", LA_Keypad9},
                      {"KeypadStar", LA_KeypadStar},
                      {"KeypadHash", LA_KeypadHash},
                      {"ExitGame", LA_ExitGame}};

const int NUM_ACTION_NAMES = sizeof(gActionNameMap) / sizeof(gActionNameMap[0]);

// An action's name in controls.ini, for the log
static const char *actionName(LogicalAction action)
{
    for (int i = 0; i < NUM_ACTION_NAMES; i++)
        if (gActionNameMap[i].action == action)
            return gActionNameMap[i].name;
    return "?";
}

// --- Default Bindings ---
// These arrays define the built-in control schemes that are used when controls.ini is not found.
// They are also used by createDefaultControlsIni() to generate a fresh INI file.
extern const ControlBinding gDefaultCommonBindings[];
extern const ControlBinding gDefaultDigitalBindings[];
extern const ControlBinding gDefaultDrivingBindings[];
extern const ControlBinding gDefaultFlyingBindings[];
extern const ControlBinding gDefaultShootingBindings[];
extern const ControlBinding gDefaultMahjongBindings[];

extern const size_t gDefaultCommonBindingsSize;
extern const size_t gDefaultDigitalBindingsSize;
extern const size_t gDefaultDrivingBindingsSize;
extern const size_t gDefaultFlyingBindingsSize;
extern const size_t gDefaultShootingBindingsSize;
extern const size_t gDefaultMahjongBindingsSize;

#ifndef COMPILING_LINUXLOADER_ELF

// Forward declaration
void saveGuidsToIni();

static int loadProfileForGame(const IniConfig *ini, const char *name);

/**
 * @brief Initializes the entire SDL input system.
 * This function initializes SDL subsystems, detects attached controllers,
 * loads control schemes from controls.ini, or applies hardcoded defaults.
 * It is the main entry point for setting up all input handling.
 * @return 0 on success, non-zero on failure.
 */
int initSdlInput(const char *controlsPath)
{
    if (getConfig()->inputMode == 2)
        return 0;

    // Initialize GameController subsystem
    if (!SDL_Init(SDL_INIT_GAMEPAD))
        log_warn("Could not initialize SDL_GameController: %s\n", SDL_GetError());

    // Load official and community-sourced controller mappings from a database file.
    char *envDbPath = getenv("LINUX_LOADER_CONTROLS_DB_PATH");
    if (envDbPath)
    {
        if (SDL_AddGamepadMappingsFromFile(envDbPath) > 0)
            printf("%s loaded as a controller database.\n", myBasename(envDbPath));
        else
            printf("Failed to load %s as a controller database.\n", myBasename(envDbPath));
    }

    gameType = getConfig()->gameType;
    jvsAnalogueMaxValue = (1 << getJVSIO()->capabilities.analogueInBits) - 1;
    jvsAnalogueCenterValue = jvsAnalogueMaxValue / 2;
    memset(gPlayerGUIDs, 0, sizeof(gPlayerGUIDs));

    // Set initial analog values for specific games that require it.
    if (gGrp == GROUP_HOD4 || gGrp == GROUP_HOD4_TEST)
    {
        setAnalogue(ANALOGUE_5, jvsAnalogueCenterValue);
        setAnalogue(ANALOGUE_6, jvsAnalogueCenterValue);
        setAnalogue(ANALOGUE_7, jvsAnalogueCenterValue);
        setAnalogue(ANALOGUE_8, jvsAnalogueCenterValue);
    }
    else if (gId == HARLEY_DAVIDSON_SBRG)
    {
        setAnalogue(ANALOGUE_2, jvsAnalogueCenterValue);
    }
    else if (gameType == DRIVING)
    {
        setAnalogue(ANALOGUE_1, jvsAnalogueCenterValue);
        setAnalogue(ANALOGUE_5, jvsAnalogueCenterValue);
    }

    // Initialize all mappings and properties.
    initJvsMappings();
    remapPerGame(); // before the bindings: a trigger is a button or a pedal by what its action is in this game
    initActionProperties();

    // Load control bindings from specified file on tries to load it from the current folder, otherwise use defaults.
    IniConfig *ini;
    int isProfileLoaded = 0;
    if (fileExists(controlsPath))
    {
        log_debug("controls config file loaded from %s\n", controlsPath);
        ini = iniLoad(controlsPath);
        if (ini)
            snprintf(gLoadedControlsPath, sizeof(gLoadedControlsPath), "%s", controlsPath);
    }
    else
    {
        log_debug("controls config file \"controls.ini\" loaded from current folder\n");
        ini = iniLoad("controls.ini");
        if (ini)
            snprintf(gLoadedControlsPath, sizeof(gLoadedControlsPath), "controls.ini");
    }

    if (ini)
    {
        printf("Found controls.ini, loading custom configuration...\n");
        loadGlobalConfig(ini);
        loadProfileForGame(ini, "Common");
        if (gameType == DRIVING)
            isProfileLoaded = loadProfileForGame(ini, "Driving");
        else if (gameType == DIGITAL)
            isProfileLoaded = loadProfileForGame(ini, "Digital");
        else if (gameType == SHOOTING)
            isProfileLoaded = loadProfileForGame(ini, "Shooting");
        else if (gameType == FLYING)
            isProfileLoaded = loadProfileForGame(ini, "Flying");
        else if (gameType == MAHJONG)
            isProfileLoaded = loadProfileForGame(ini, "Mahjong");

        iniFree(ini);
    }

    if (!isProfileLoaded)
    {
        setDefaultMappings();
    }

    // --- NEW GUID-BASED CONTROLLER MAPPING ---
    int numJoysticks;
    SDL_JoystickID *joystics = SDL_GetJoysticks(&numJoysticks);
    int playerToDeviceIndex[MAX_PLAYERS + 1];
    for (int i = 0; i <= MAX_PLAYERS; i++)
        playerToDeviceIndex[i] = -1; // -1 means unassigned

    if (joystics)
    {
        bool deviceIsClaimed[MAX_JOYSTICKS] = {false};
        SDL_JoystickID instanceId;
        // First Pass: Match saved GUIDs to available hardware
        printf("Attempting to map controllers by saved GUIDs...\n");
        for (int player = 1; player <= MAX_PLAYERS; player++)
        {
            if (strlen(gPlayerGUIDs[player]) > 0 && isProfileLoaded)
            {
                for (int i = 0; i < numJoysticks; i++)
                {
                    if (deviceIsClaimed[i])
                        continue;

                    instanceId = joystics[i];
                    SDL_GUID guid = SDL_GetJoystickGUIDForID(instanceId);
                    char device_guid_str[33];
                    SDL_GUIDToString(guid, device_guid_str, sizeof(device_guid_str));
                    device_guid_str[4] = '0';
                    device_guid_str[5] = '0';
                    device_guid_str[6] = '0';
                    device_guid_str[7] = '0';
                    if (strcmp(gPlayerGUIDs[player], device_guid_str) == 0)
                    {
                        printf("  - Matched P%d to device %d ('%s') via GUID.\n", player, i, SDL_GetJoystickNameForID(instanceId));
                        playerToDeviceIndex[player] = instanceId;
                        deviceIsClaimed[i] = true;
                        break;
                    }
                }
            }
        }

        // Second Pass: Assign remaining players to unclaimed controllers
        printf("Assigning remaining players to available controllers...\n");
        for (int player = 1; player <= MAX_PLAYERS; player++)
        {
            if (playerToDeviceIndex[player] == -1) // If this player is still unassigned
            {
                for (int i = 0; i < numJoysticks; i++)
                {
                    if (!deviceIsClaimed[i]) // Find the first unclaimed device
                    {
                        instanceId = joystics[i];
                        printf("  - Assigned P%d to first available device %d ('%s').\n", player, i, SDL_GetJoystickNameForID(instanceId));
                        playerToDeviceIndex[player] = instanceId;
                        deviceIsClaimed[i] = true;

                        // Get its GUID and mark for saving.
                        SDL_GUID guid = SDL_GetJoystickGUIDForID(instanceId);
                        SDL_GUIDToString(guid, gPlayerGUIDs[player], sizeof(gPlayerGUIDs[player]));
                        gPlayerGUIDs[player][4] = '0';
                        gPlayerGUIDs[player][5] = '0';
                        gPlayerGUIDs[player][6] = '0';
                        gPlayerGUIDs[player][7] = '0';
                        gPlayerGUIDsDirty = true;
                        break;
                    }
                }
            }
        }

        // Now, open devices in player-centric order.
        // The index `i` in sdlJoysticks (0..MAX_JOYSTICKS-1) now corresponds to Player (i+1).
        // This makes JOY0_, GC0_ always refer to P1, etc.
        sdlJoysticks.joysticksCount = 0;
        for (int player = 1; player <= MAX_PLAYERS; player++)
        {
            int deviceIndex = playerToDeviceIndex[player];
            int internal_index = player - 1;

            if (deviceIndex != -1)
            {
                if (SDL_IsGamepad(deviceIndex))
                {
                    sdlJoysticks.controllers[internal_index] = SDL_OpenGamepad(deviceIndex);
                }
                else
                {
                    sdlJoysticks.joysticks[internal_index] = SDL_OpenJoystick(deviceIndex);
                }

                if (sdlJoysticks.controllers[internal_index] || sdlJoysticks.joysticks[internal_index])
                {
                    sdlJoysticks.joysticksCount++;
                }
                else // its inputs never reach the game (a device another program holds: a loader left running)
                {
                    log_error("Controller of P%d ('%s') not opened: %s", player, SDL_GetJoystickNameForID(deviceIndex),
                              SDL_GetError());
                }
            }
        }
        SDL_free(joystics);
    }

    // The agent mode without a controller still keeps the board model, for its journal (ffb, tel)
    if (sdlJoysticks.joysticksCount > 0 || agentActive())
    {
        sdlFfbInit();
    }

#ifdef __linux__
    findAndOpenWiiMotes(&sdlJoysticks);
    startWiimoteThreads();
#endif

    // Save any new GUID assignments back to the INI file.
    if (isProfileLoaded)
        saveGuidsToIni();

    // After loading all bindings, scan them to identify combined axes.
    detectCombinedAxes();

    // Initialize centering axes to center (0.5f) and add them to dirty list so they are sent to JVS on start
    for (int p = 0; p < MAX_ENTITIES; p++)
    {
        for (int i = 0; i < NUM_LOGICAL_ACTIONS; i++)
        {
            if (gActionProperties[p][i].isCentering)
            {
                gActionStates[p][i].analogValue = 0.5f;
                JVSActionMapping *map = &gJvsMap[p][i];
                if (map->call_type == JVS_CALL_ANALOGUE)
                {
                    setAnalogue(map->jvsInput, jvsAnalogueCenterValue);
                }
                addActionToDirtyList((JVSPlayer)p, (LogicalAction)i);
            }
        }
    }

    sdlInputInitialized = true;
    return 0;
}

/**
 * @brief Parses a logical action key from the INI file (e.g., "P1_Start").
 * @param key The string key from the INI file.
 * @param out_player Pointer to store the parsed JVSPlayer.
 * @param out_action Pointer to store the parsed LogicalAction.
 * @return True if parsing was successful, false otherwise.
 */
bool parseActionKey(const char *key, JVSPlayer *out_player, LogicalAction *out_action)
{
    char genericKey[64];
    int p_num;
    if (sscanf(key, "P%d_%s", &p_num, genericKey) == 2)
    {
        if (p_num >= 1 && p_num <= MAX_PLAYERS)
            *out_player = (JVSPlayer)p_num;
        else
            return false;
    }
    else
    {
        *out_player = PLAYER_1;
        strcpy(genericKey, key);
        if (strcmp(genericKey, "Test") == 0||strcmp(genericKey, "ExitGame") == 0)
            *out_player = SYSTEM;
    }
    for (int i = 0; i < NUM_ACTION_NAMES; i++)
    {
        if (strcmp(gActionNameMap[i].name, genericKey) == 0)
        {
            *out_action = gActionNameMap[i].action;
            return true;
        }
    }
    return false;
}

/**
 * @brief Initializes the mapping from LogicalActions to JVS inputs.
 * This function sets up the default JVS configuration for all players and actions,
 * defining whether an action corresponds to a switch, an analog input, or a coin drop.
 */
void initJvsMappings()
{
    for (int p = 0; p < MAX_ENTITIES; p++)
    {
        for (int i = 0; i < NUM_LOGICAL_ACTIONS; i++)
            gJvsMap[p][i] = (JVSActionMapping){JVS_CALL_NONE, NONE};
    }

    gJvsMap[SYSTEM][LA_Test] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_TEST};

    for (int p = 1; p <= MAX_PLAYERS; p++)
    {
        gJvsMap[p][LA_Start] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_START};
        gJvsMap[p][LA_Service] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_SERVICE};
        gJvsMap[p][LA_Coin] = (JVSActionMapping){JVS_CALL_COIN, COIN};

        int shootingPlayerIdx = (p - 1) * 2;

        if (gameType == DIGITAL)
        {
            gJvsMap[p][LA_Up] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_UP};
            gJvsMap[p][LA_Down] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_DOWN};
            gJvsMap[p][LA_Left] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_LEFT};
            gJvsMap[p][LA_Right] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_RIGHT};
            gJvsMap[p][LA_Button1] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_1};
            gJvsMap[p][LA_Button2] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_2};
            gJvsMap[p][LA_Button3] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_3};
        }
        else if (gameType == SHOOTING)
        {
            gJvsMap[p][LA_GunX] = (JVSActionMapping){JVS_CALL_ANALOGUE, (JVSInput)(ANALOGUE_1 + shootingPlayerIdx)};
            gJvsMap[p][LA_GunY] = (JVSActionMapping){JVS_CALL_ANALOGUE, (JVSInput)(ANALOGUE_2 + shootingPlayerIdx)};
            gJvsMap[p][LA_Trigger] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_1};
            gJvsMap[p][LA_Reload] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_2};
            gJvsMap[p][LA_GunButton] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_3};
            gJvsMap[p][LA_ActionButton] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_4};
            gJvsMap[p][LA_ChangeButton] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_5};
            gJvsMap[p][LA_PedalLeft] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_LEFT};
            gJvsMap[p][LA_PedalRight] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_RIGHT};
        }
    }

    switch ((int)gameType)
    {
        case DRIVING:
        {
            gJvsMap[PLAYER_1][LA_ViewChange] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_DOWN};
            gJvsMap[PLAYER_2][LA_GearUp] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_UP};
            gJvsMap[PLAYER_2][LA_GearDown] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_DOWN};
            gJvsMap[PLAYER_2][LA_Boost] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_1};
            gJvsMap[PLAYER_1][LA_CardInsert] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_UP};

            gJvsMap[PLAYER_1][LA_Steer] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_1};
            gJvsMap[PLAYER_1][LA_Gas] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_2};
            gJvsMap[PLAYER_1][LA_Brake] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_3};
            gJvsMap[PLAYER_1][LA_Gas_Digital] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_2};
            gJvsMap[PLAYER_1][LA_Brake_Digital] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_3};
            gJvsMap[PLAYER_1][LA_Steer_Left] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_1};
            gJvsMap[PLAYER_1][LA_Steer_Right] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_1};
            gJvsMap[PLAYER_1][LA_Up] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_UP};
            gJvsMap[PLAYER_1][LA_Down] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_DOWN};
            gJvsMap[PLAYER_1][LA_Left] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_LEFT};
            gJvsMap[PLAYER_1][LA_Right] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_RIGHT};

            gJvsMap[PLAYER_2][LA_Steer] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_5};
            gJvsMap[PLAYER_2][LA_Gas] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_6};
            gJvsMap[PLAYER_2][LA_Brake] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_7};
            gJvsMap[PLAYER_2][LA_Gas_Digital] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_6};
            gJvsMap[PLAYER_2][LA_Brake_Digital] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_7};
            gJvsMap[PLAYER_2][LA_Steer_Left] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_5};
            gJvsMap[PLAYER_2][LA_Steer_Right] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_5};
        }
        break;
        case FLYING:
        {
            gJvsMap[PLAYER_1][LA_Flying_X] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_1};
            gJvsMap[PLAYER_1][LA_Flying_Left] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_1};
            gJvsMap[PLAYER_1][LA_Flying_Right] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_1};
            gJvsMap[PLAYER_1][LA_Flying_Y] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_2};
            gJvsMap[PLAYER_1][LA_Flying_Up] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_2};
            gJvsMap[PLAYER_1][LA_Flying_Down] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_2};
            gJvsMap[PLAYER_1][LA_Throttle] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_3};
            gJvsMap[PLAYER_1][LA_Throttle_Accelerate] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_3};
            gJvsMap[PLAYER_1][LA_Throttle_Slowdown] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_3};
            gJvsMap[PLAYER_1][LA_GunTrigger] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_1};
            gJvsMap[PLAYER_1][LA_MissileTrigger] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_2};
            gJvsMap[PLAYER_1][LA_ClimaxSwitch] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_3};
        }
        break;
        case MAHJONG:
        {
            gJvsMap[PLAYER_1][LA_A] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_RIGHT};
            gJvsMap[PLAYER_1][LA_B] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_LEFT};
            gJvsMap[PLAYER_1][LA_C] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_UP};
            gJvsMap[PLAYER_1][LA_D] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_DOWN};
            gJvsMap[PLAYER_1][LA_E] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_1};
            gJvsMap[PLAYER_1][LA_F] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_2};
            gJvsMap[PLAYER_1][LA_G] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_3};
            gJvsMap[PLAYER_1][LA_H] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_4};
            gJvsMap[PLAYER_1][LA_I] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_5};
            gJvsMap[PLAYER_1][LA_J] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_6};
            gJvsMap[PLAYER_1][LA_K] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_7};
            gJvsMap[PLAYER_2][LA_L] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_RIGHT};
            gJvsMap[PLAYER_2][LA_M] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_LEFT};
            gJvsMap[PLAYER_2][LA_N] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_UP};
            gJvsMap[PLAYER_2][LA_Chi] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_DOWN};
            gJvsMap[PLAYER_2][LA_Pon] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_1};
            gJvsMap[PLAYER_2][LA_Kan] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_2};
            gJvsMap[PLAYER_2][LA_Reach] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_3};
            gJvsMap[PLAYER_2][LA_Agari] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_4};
            gJvsMap[PLAYER_2][LA_Cancel] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_5};
            gJvsMap[PLAYER_2][LA_CardInsert] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_7};
        }
        break;
    }
    gJvsMap[PLAYER_1][LA_Card1Insert] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_4};
    gJvsMap[PLAYER_2][LA_Card2Insert] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_4};
}

/**
 * @brief Applies specific JVS mapping overrides for certain games.
 * After the default mappings are set up, this function can patch them with
 * game-specific exceptions (e.g., if a game uses an unusual button layout).
 */
void remapPerGame()
{
    if (gId == R_TUNED_SBQW)
    {
        gJvsMap[PLAYER_1][LA_BoostRight] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_RIGHT};
        gJvsMap[PLAYER_1][LA_CardInsert] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_UP};
    }
    else if (gGrp == GROUP_HUMMER)
        gJvsMap[PLAYER_2][LA_Boost] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_DOWN};
    else if (gGrp == GROUP_ID4_EXP || gGrp == GROUP_ID4_JAP || gGrp == GROUP_ID5)
        gJvsMap[PLAYER_1][LA_ViewChange] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_1};
    else if (gId == LETS_GO_JUNGLE_SBLU || gId == LETS_GO_JUNGLE_SBLU_REVA)
    {
        gJvsMap[PLAYER_1][LA_GunX] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_2};
        gJvsMap[PLAYER_1][LA_GunY] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_1};
        gJvsMap[PLAYER_2][LA_GunX] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_2};
        gJvsMap[PLAYER_2][LA_GunY] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_1};
    }
    else if (gId == HARLEY_DAVIDSON_SBRG)
    {
        gJvsMap[PLAYER_1][LA_Steer] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_2};
        gJvsMap[PLAYER_1][LA_Steer_Left] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_2};
        gJvsMap[PLAYER_1][LA_Steer_Right] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_2};
        gJvsMap[PLAYER_1][LA_Gas] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_1};
        gJvsMap[PLAYER_1][LA_Gas_Digital] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_1};
        gJvsMap[PLAYER_1][LA_Brake] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_4};
        gJvsMap[PLAYER_1][LA_Brake_Digital] = (JVSActionMapping){JVS_CALL_ANALOGUE, ANALOGUE_4};
        gJvsMap[PLAYER_1][LA_MusicChange] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_1};
        gJvsMap[PLAYER_1][LA_ViewChange] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_2};
        gJvsMap[PLAYER_1][LA_GearUp] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_3};
        gJvsMap[PLAYER_1][LA_GearDown] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_4};
    }
    else if (gGrp == GROUP_DEAD_HEAT)
    {
        // Namco's N2 I/O board (hardware/namco/deadHeatIo.c): Start is the test menu's Enter, the game starts with
        // the accelerator; nitro, view and the gears on player 1's buttons, the gears turned into the lever's four
        gJvsMap[PLAYER_1][LA_Start] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_1};
        gJvsMap[PLAYER_1][LA_Boost] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_4};
        gJvsMap[PLAYER_1][LA_ViewChange] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_5};
        gJvsMap[PLAYER_1][LA_GearUp] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_2};
        gJvsMap[PLAYER_1][LA_GearDown] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_10};
        gJvsMap[PLAYER_1][LA_CardInsert] = (JVSActionMapping){JVS_CALL_NONE, NONE};
        gJvsMap[PLAYER_1][LA_Card1Insert] = (JVSActionMapping){JVS_CALL_NONE, NONE};
        gJvsMap[PLAYER_2][LA_Boost] = (JVSActionMapping){JVS_CALL_NONE, NONE};
        gJvsMap[PLAYER_2][LA_GearUp] = (JVSActionMapping){JVS_CALL_NONE, NONE};
        gJvsMap[PLAYER_2][LA_GearDown] = (JVSActionMapping){JVS_CALL_NONE, NONE};
        if (gId == MAXIMUM_HEAT_3D) // its 2D/3D button
            gJvsMap[PLAYER_1][LA_MusicChange] = (JVSActionMapping){JVS_CALL_SWITCH, (JVSInput)SWITCH_2D3D};
        if (gId == NIRIN)
        {
            // Its shift up and shift down on buttons 3 and 4 (its switch test), no nitro, no gear lever
            gJvsMap[PLAYER_1][LA_GearUp] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_3};
            gJvsMap[PLAYER_1][LA_GearDown] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_4};
            gJvsMap[PLAYER_1][LA_ViewChange] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_2};
            gJvsMap[PLAYER_1][LA_Boost] = (JVSActionMapping){JVS_CALL_NONE, NONE};
        }
        if (gId == WANGAN_MIDNIGHT_MT3 || gId == WANGAN_MIDNIGHT_MT3DX)
        {
            // Gear up and gear down move its H shifter (buttons 7 and 8, deadHeatIo.c); view change on button 9, its
            // intrude change (the other players' challenges) on button 10 as Boost (its switch test)
            gJvsMap[PLAYER_1][LA_GearUp] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_7};
            gJvsMap[PLAYER_1][LA_GearDown] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_8};
            gJvsMap[PLAYER_1][LA_ViewChange] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_9};
            gJvsMap[PLAYER_1][LA_Boost] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_10};
            // The card key: the card offered at the card reader-printer's slot (n2CardPrinter.c)
            gJvsMap[PLAYER_1][LA_CardInsert] = (JVSActionMapping){JVS_CALL_SWITCH, NONE};
        }
    }
    else if (gGrp == GROUP_GAELCO)
    {
        // Gaelco's interface board (hardware/gaelco/gaelcoIo.c): its switches from player 1's buttons
        gJvsMap[PLAYER_1][LA_MusicChange] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_1};
        gJvsMap[PLAYER_1][LA_ViewChange] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_2};
        gJvsMap[PLAYER_1][LA_GearUp] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_3};
        gJvsMap[PLAYER_1][LA_GearDown] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_4};
        gJvsMap[PLAYER_1][LA_Boost] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_5};
        gJvsMap[PLAYER_1][LA_BoostRight] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_6};
    }
    else if (gId == CRUISN_BLAST)
    {
        // Raw Thrills' cabinet board (hardware/rawthrills/cruisnBlast.c): View on button 2, Tunes on button 3, as its
        // switch test names them; Up and Down stay its Vol + and Vol -, the operator menu's Scroll Up and Scroll Down.
        // No card reader, no joystick, no second player (player 2's coin is its second coin slot)
        gJvsMap[PLAYER_1][LA_ViewChange] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_2};
        gJvsMap[PLAYER_1][LA_MusicChange] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_3};
        gJvsMap[PLAYER_1][LA_CardInsert] = (JVSActionMapping){JVS_CALL_NONE, NONE};
        gJvsMap[PLAYER_1][LA_Card1Insert] = (JVSActionMapping){JVS_CALL_NONE, NONE};
        gJvsMap[PLAYER_1][LA_Left] = (JVSActionMapping){JVS_CALL_NONE, NONE};
        gJvsMap[PLAYER_1][LA_Right] = (JVSActionMapping){JVS_CALL_NONE, NONE};
        static const LogicalAction player2[] = {LA_Start,      LA_Service,     LA_Boost,       LA_GearUp,
                                                LA_GearDown,   LA_Card2Insert, LA_Steer,       LA_Gas,
                                                LA_Brake,      LA_Gas_Digital, LA_Brake_Digital, LA_Steer_Left,
                                                LA_Steer_Right};
        for (size_t i = 0; i < sizeof(player2) / sizeof(player2[0]); i++)
            gJvsMap[PLAYER_2][player2[i]] = (JVSActionMapping){JVS_CALL_NONE, NONE};
        // Its PIN pad (the players' accounts), read by cruisnBlast.c
        for (int key = 0; key <= LA_KeypadHash - LA_Keypad0; key++)
            gJvsMap[PLAYER_1][LA_Keypad0 + key] = (JVSActionMapping){JVS_CALL_KEYPAD, (JVSInput)key};
    }
    else if (gId == PRIMEVAL_HUNT_SBPP)
    {
        gJvsMap[PLAYER_1][LA_Reload] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_2};
        gJvsMap[PLAYER_1][LA_GunButton] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_3};
        gJvsMap[PLAYER_2][LA_Reload] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_2};
        gJvsMap[PLAYER_2][LA_GunButton] = (JVSActionMapping){JVS_CALL_SWITCH, BUTTON_3};
    }
}

/**
 * @brief Initializes special properties for certain logical actions.
 * For example, it defines which analog actions should auto-center (like a joystick)
 * and which should not (like a gas pedal).
 */
void initActionProperties()
{
    for (int p = 0; p < MAX_ENTITIES; p++)
    {
        for (int i = 0; i < NUM_LOGICAL_ACTIONS; i++)
        {
            gActionProperties[p][i].isCentering = false;
            gActionProperties[p][i].isCombinedAxis = false;
            // Default deadzone for most actions is a sensible 8000
            gActionProperties[p][i].deadzone = 8000;
        }
        // Explicitly define which actions are centering (like sticks)
        gActionProperties[p][LA_Steer].isCentering = true;

        // Set smaller default deadzones for non-centering actions
        gActionProperties[p][LA_Gas].deadzone = 500;
        gActionProperties[p][LA_Brake].deadzone = 500;
        
        // Default card insert actions to toggle behavior
        gActionProperties[p][LA_CardInsert].isToggle = true;
        gActionProperties[p][LA_Card1Insert].isToggle = true;
        gActionProperties[p][LA_Card2Insert].isToggle = true;
    }
    gActionProperties[PLAYER_1][LA_Flying_X].isCentering = true;
    gActionProperties[PLAYER_1][LA_Flying_Y].isCentering = true;
    gActionProperties[PLAYER_1][LA_Throttle].isCentering = true;
    // Namco's cabinets have a test switch that stays on: the test menu lasts while it is on.
    // Maximum Tune 3's and 3DX+'s Test is a button, their menu's Enter
    if (gGrp == GROUP_DEAD_HEAT && gId != WANGAN_MIDNIGHT_MT3 && gId != WANGAN_MIDNIGHT_MT3DX)
        gActionProperties[SYSTEM][LA_Test].isToggle = true;
}

// SDL names the keypad keys "Keypad 7", "Keypad +"... which can't be written in controls.ini
// ('+' and ',' are separators), so they are also accepted as KEY_KP_7, KEY_KP_PLUS...
static const struct
{
    const char *name;
    SDL_Scancode scancode;
} gKeypadNames[] = {
    {"KP_0", SDL_SCANCODE_KP_0},         {"KP_1", SDL_SCANCODE_KP_1},           {"KP_2", SDL_SCANCODE_KP_2},
    {"KP_3", SDL_SCANCODE_KP_3},         {"KP_4", SDL_SCANCODE_KP_4},           {"KP_5", SDL_SCANCODE_KP_5},
    {"KP_6", SDL_SCANCODE_KP_6},         {"KP_7", SDL_SCANCODE_KP_7},           {"KP_8", SDL_SCANCODE_KP_8},
    {"KP_9", SDL_SCANCODE_KP_9},         {"KP_PLUS", SDL_SCANCODE_KP_PLUS},     {"KP_MINUS", SDL_SCANCODE_KP_MINUS},
    {"KP_MULTIPLY", SDL_SCANCODE_KP_MULTIPLY}, {"KP_DIVIDE", SDL_SCANCODE_KP_DIVIDE}, {"KP_PERIOD", SDL_SCANCODE_KP_PERIOD},
    {"KP_COMMA", SDL_SCANCODE_KP_COMMA}, {"KP_ENTER", SDL_SCANCODE_KP_ENTER},   {"KP_EQUALS", SDL_SCANCODE_KP_EQUALS},
};

/**
 * @brief Converts the name after KEY_ to a scancode. Accepts SDL scancode names, the KP_ keypad
 * names above, and '_' in place of spaces (e.g. Left_Shift).
 * @return The scancode, or SDL_SCANCODE_UNKNOWN if the name is not recognised.
 */
SDL_Scancode keyNameToScancode(const char *name)
{
    if (SDL_strcasecmp(name, "Comma") == 0)
        return SDL_SCANCODE_COMMA;

    for (size_t i = 0; i < sizeof(gKeypadNames) / sizeof(gKeypadNames[0]); i++)
    {
        if (SDL_strcasecmp(name, gKeypadNames[i].name) == 0)
            return gKeypadNames[i].scancode;
    }

    SDL_Scancode scancode = SDL_GetScancodeFromName(name);
    if (scancode == SDL_SCANCODE_UNKNOWN && strchr(name, '_'))
    {
        char spaced[64];
        snprintf(spaced, sizeof(spaced), "%s", name);
        for (char *p = spaced; *p; p++)
        {
            if (*p == '_')
                *p = ' ';
        }
        scancode = SDL_GetScancodeFromName(spaced);
    }
    return scancode;
}

/**
 * @brief Returns the name to use after KEY_ for a scancode, the KP_ name for keypad keys.
 */
const char *scancodeToKeyName(SDL_Scancode scancode)
{
    for (size_t i = 0; i < sizeof(gKeypadNames) / sizeof(gKeypadNames[0]); i++)
    {
        if (gKeypadNames[i].scancode == scancode)
            return gKeypadNames[i].name;
    }
    return SDL_GetScancodeName(scancode);
}

/**
 * @brief Adds a new control binding to the appropriate lookup table.
 * It also checks for and reports any conflicts where a single physical input
 * is mapped to two different logical actions. For axes, it allows up to two
 * bindings to support split-axis configurations.
 * @param binding The ControlBinding to add.
 */
void addBinding(ControlBinding binding)
{
    char name1[128], name2[128];
    char inputName[64] = "Unknown";

    // Handle non-axis types: buttons, keys, mouse buttons.
    // These now use BindingPair to allow a combo and a standalone binding on the same physical input.
    if (binding.type != INPUT_TYPE_JOY_AXIS && binding.type != INPUT_TYPE_GAMEPAD_AXIS)
    {
        BindingPair *pair = NULL;
        switch (binding.type)
        {
            case INPUT_TYPE_KEY:
                if (binding.sdlId < SDL_SCANCODE_COUNT)
                {
                    pair = &gKeyBindings[binding.sdlId];
                    snprintf(inputName, sizeof(inputName), "KEY_%s", scancodeToKeyName((SDL_Scancode)binding.sdlId));
                }
                break;
            case INPUT_TYPE_MOUSE_BUTTON:
                if (binding.sdlId < MAX_MOUSE_BUTTONS)
                {
                    pair = &gMouseButtonBindings[binding.sdlId];
                    snprintf(inputName, sizeof(inputName), "MOUSE_BUTTON_%d", binding.sdlId);
                }
                break;
            case INPUT_TYPE_MOUSE_AXIS:
                if (binding.sdlId < 2)
                {
                    // Mouse axes are special — keep single binding behavior
                    ControlBinding *existing = &gMouseAxisBindings[binding.sdlId];
                    snprintf(inputName, sizeof(inputName), "MOUSE_AXIS_%d", binding.sdlId);
                    if (existing->type != INPUT_TYPE_NONE && existing->action != binding.action)
                    {
                        getLogicalActionString(existing, name1, sizeof(name1), "");
                        getLogicalActionString(&binding, name2, sizeof(name2), "");
                        fprintf(stderr, "ERROR: Input assignment conflict for '%s'.\n", inputName);
                        fprintf(stderr, "       It is mapped to both '%s' and '%s'. Please fix controls.ini.\n", name1, name2);
                    }
                    else
                    {
                        *existing = binding;
                    }
                    return;
                }
                break;
            case INPUT_TYPE_JOY_BUTTON:
                if (binding.deviceIndex < MAX_JOYSTICKS && binding.sdlId < MAX_JOY_BUTTONS)
                {
                    pair = &gJoyButtonBindings[binding.deviceIndex][binding.sdlId];
                    snprintf(inputName, sizeof(inputName), "JOY%d_BUTTON_%d", binding.deviceIndex, binding.sdlId);
                }
                break;
            case INPUT_TYPE_GAMEPAD_BUTTON:
                if (binding.deviceIndex < MAX_JOYSTICKS && binding.sdlId < SDL_GAMEPAD_BUTTON_COUNT)
                {
                    pair = &gControllerButtonBindings[binding.deviceIndex][binding.sdlId];
                    snprintf(inputName, sizeof(inputName), "GC%d_BUTTON_%s", binding.deviceIndex,
                             SDL_GetGamepadStringForButton((SDL_GamepadButton)binding.sdlId));
                }
                break;
            default:
                break;
        }

        if (pair)
        {
            // A free slot, else the one of the same action (given again, the binding replaces it)
            int slot = -1;
            for (int i = 0; i < MAX_INPUT_BINDINGS && slot < 0; i++)
                if (pair->bindings[i].type == INPUT_TYPE_NONE)
                    slot = i;
            for (int i = 0; i < MAX_INPUT_BINDINGS && slot < 0; i++)
                if (pair->bindings[i].action == binding.action && pair->bindings[i].player == binding.player)
                    slot = i;
            if (slot >= 0)
                pair->bindings[slot] = binding;
            else
                fprintf(stderr, "ERROR: Cannot bind more than %d actions to '%s'. Please fix controls.ini.\n",
                        MAX_INPUT_BINDINGS, inputName);
        }
        return;
    }

    if (binding.type == INPUT_TYPE_JOY_HAT)
    {
        if (binding.deviceIndex < MAX_JOYSTICKS && binding.sdlId < MAX_JOY_HATS)
        {
            HatBinding *hat = &gJoyHatBindings[binding.deviceIndex][binding.sdlId];
            ControlBinding *targetSlot = NULL;

            // Determine which directional slot to use
            if (binding.axisThreshold == SDL_HAT_UP)
                targetSlot = &hat->up;
            else if (binding.axisThreshold == SDL_HAT_DOWN)
                targetSlot = &hat->down;
            else if (binding.axisThreshold == SDL_HAT_LEFT)
                targetSlot = &hat->left;
            else if (binding.axisThreshold == SDL_HAT_RIGHT)
                targetSlot = &hat->right;

            if (targetSlot)
            {
                if (targetSlot->type != INPUT_TYPE_NONE && targetSlot->action != binding.action)
                {
                    if (targetSlot->comboGroupId != -1 || binding.comboGroupId != -1)
                    {
                        // Suppress conflict error if it involves a combination
                    }
                    else
                    {
                        printf("Conflict detection\n");
                    }
                }
                else
                    *targetSlot = binding;
            }
        }
        return;
    }

    // Axes: up to MAX_INPUT_BINDINGS bindings per physical axis (the steering and the menus' left and right...)
    BindingPair *pair = NULL;
    int devIdx = binding.deviceIndex;
    int axisId = binding.sdlId;

    if (binding.type == INPUT_TYPE_JOY_AXIS)
    {
        if (devIdx < MAX_JOYSTICKS && axisId < MAX_JOY_AXES)
        {
            pair = &gJoyAxisBindings[devIdx][axisId];
            snprintf(inputName, sizeof(inputName), "JOY%d_AXIS_%d", devIdx, axisId);
        }
    }
    else if (binding.type == INPUT_TYPE_GAMEPAD_AXIS)
    {
        if (devIdx < MAX_JOYSTICKS && axisId < SDL_GAMEPAD_AXIS_COUNT)
        {
            pair = &gControllerAxisBindings[devIdx][axisId];
            snprintf(inputName, sizeof(inputName), "GC%d_AXIS_%s", devIdx, SDL_GetGamepadStringForAxis((SDL_GamepadAxis)axisId));
        }
    }

    if (pair)
    {
        int slot = -1;
        for (int i = 0; i < MAX_INPUT_BINDINGS && slot < 0; i++)
            if (pair->bindings[i].type == INPUT_TYPE_NONE)
                slot = i;
        if (slot < 0)
        {
            fprintf(stderr, "ERROR: Cannot bind more than %d actions to axis '%s'. Please fix controls.ini.\n",
                    MAX_INPUT_BINDINGS, inputName);
            return;
        }
        for (int i = 0; i < slot; i++)
            if (pair->bindings[i].action == binding.action)
            {
                getLogicalActionString(&binding, name1, sizeof(name1), "");
                fprintf(stderr, "WARNING: Redundant binding for '%s' on action '%s'. Check controls.ini.\n", inputName, name1);
                break;
            }
        pair->bindings[slot] = binding;
    }
}

JVSPlayer fixPlayerForAction(LogicalAction action, int player);

/**
 * @brief Adds an array of default bindings. Their combinations (ExitGame: JOY0_BUTTON_11 + JOY0_BUTTON_10...) number
 * their groups locally; each gets a group of its own here, as parseAndApplyBindings does for controls.ini. Without
 * it the group would stay empty, its action LA_Test for SYSTEM, and releasing one of its inputs would press Test.
 */
static void addDefaultBindings(const ControlBinding *bindings, size_t count)
{
    int groups[MAX_COMBINATION_GROUPS];
    for (int i = 0; i < MAX_COMBINATION_GROUPS; i++)
        groups[i] = -1;

    for (size_t i = 0; i < count; i++)
    {
        ControlBinding binding = bindings[i];
        // The tables give player 2's buttons, the Lindbergh games'; the player depends on the game, as with a controls.ini
        if (binding.action == LA_Boost || binding.action == LA_GearUp || binding.action == LA_GearDown)
            binding.player = fixPlayerForAction(binding.action, PLAYER_1);
        if (binding.comboGroupId >= 0 && binding.comboGroupId < MAX_COMBINATION_GROUPS)
        {
            int *group = &groups[binding.comboGroupId];
            if (*group < 0)
            {
                if (gNumComboGroups >= MAX_COMBINATION_GROUPS)
                    continue;
                *group = gNumComboGroups++;
                gComboGroups[*group].action = binding.action;
                gComboGroups[*group].player = binding.player;
                gComboGroups[*group].numInputs = 0;
                gComboGroups[*group].activeCount = 0;
            }
            if (gComboGroups[*group].numInputs >= MAX_INPUTS_PER_COMBO)
                continue;
            binding.comboGroupId = *group;
            binding.comboInputIndex = gComboGroups[*group].numInputs++;
        }
        addBinding(binding);
    }
}

/**
 * @brief Applies the default control mappings if controls.ini is not found.
 * Iterates through the default binding arrays and adds them to the system.
 */
void setDefaultMappings()
{
    log_warn("Applying default mappings...\n");

    // Add common bindings
    addDefaultBindings(gDefaultCommonBindings, gDefaultCommonBindingsSize);

    // Add game-specific bindings
    const ControlBinding *game_bindings = NULL;
    size_t bindingsCount = 0;

    if (gameType == DIGITAL)
    {
        game_bindings = gDefaultDigitalBindings;
        bindingsCount = gDefaultDigitalBindingsSize;
    }
    else if (gameType == DRIVING)
    {
        game_bindings = gDefaultDrivingBindings;
        bindingsCount = gDefaultDrivingBindingsSize;
    }
    else if (gameType == FLYING)
    {
        game_bindings = gDefaultFlyingBindings;
        bindingsCount = gDefaultFlyingBindingsSize;
    }
    else if (gameType == SHOOTING)
    {
        game_bindings = gDefaultShootingBindings;
        bindingsCount = gDefaultShootingBindingsSize;
    }
    else if (gameType == MAHJONG)
    {
        game_bindings = gDefaultMahjongBindings;
        bindingsCount = gDefaultMahjongBindingsSize;
    }

    if (game_bindings)
    {
        addDefaultBindings(game_bindings, bindingsCount);
    }
}

// A pedal on one side of an axis (_POSITIVE_SIDE, _NEGATIVE_SIDE): 0 at rest in the centre, 1 at that side's end; the
// other side counts as at rest. How the cabinets' wheel software presents the pedals (gas on Y-, brake on Z-).
static float axisSideValue(int value, int deadZone, AxisMode mode)
{
    float side = mode == AXIS_MODE_NEGATIVE_SIDE ? -(float)value / 32768.0f : (float)value / 32767.0f;
    if (abs(value) < deadZone || side < 0.0f)
        return 0.0f;
    return side > 1.0f ? 1.0f : side;
}

/**
 * @brief Parses a single input source string (e.g., "KEY_A", "JOY0_AXIS_0_NEGATIVE")
 * and creates a ControlBinding for it.
 * @param token The string token representing the physical input.
 * @param player The player this binding belongs to.
 * @param action The logical action this input should trigger.
 */
void parseSdlSource(const char *token, JVSPlayer player, LogicalAction action, int comboGroupId, int comboInputIndex)
{
    ControlBinding map;
    memset(&map, 0, sizeof(map));
    map.action = action;
    map.player = player;
    map.type = INPUT_TYPE_NONE;
    map.comboGroupId = comboGroupId;
    map.comboInputIndex = comboInputIndex;
    char mutableToken[128];
    strncpy(mutableToken, token, 127);
    mutableToken[127] = '\0';
    char *invertedStr = strstr(mutableToken, "_INVERTED");
    if (invertedStr)
    {
        map.isInverted = true;
        *invertedStr = '\0';
    }
    else
    {
        map.isInverted = false;
    }

    if (strncmp(mutableToken, "KEY_", 4) == 0)
    {
        map.sdlId = keyNameToScancode(mutableToken + 4);
        if (map.sdlId != SDL_SCANCODE_UNKNOWN)
            map.type = INPUT_TYPE_KEY;
    }
    else if (strncmp(mutableToken, "GC", 2) == 0)
    {
        int devId;
        char typeStr[32], nameStr[64];
        if (sscanf(mutableToken, "GC%d_%[^_]_%[^_]", &devId, typeStr, nameStr) == 3)
        {
            map.deviceIndex = devId;
            if (strcmp(typeStr, "BUTTON") == 0)
            {
                SDL_GamepadButton button = SDL_GetGamepadButtonFromString(nameStr);
                if (button != SDL_GAMEPAD_BUTTON_INVALID)
                {
                    map.type = INPUT_TYPE_GAMEPAD_BUTTON;
                    map.sdlId = button;
                }
            }
            else if (strcmp(typeStr, "AXIS") == 0 && SDL_GetGamepadAxisFromString(nameStr) != SDL_GAMEPAD_AXIS_INVALID)
            {
                map.type = INPUT_TYPE_GAMEPAD_AXIS;
                map.sdlId = SDL_GetGamepadAxisFromString(nameStr);
                bool isTrigger = (map.sdlId == SDL_GAMEPAD_AXIS_LEFT_TRIGGER || map.sdlId == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
                // Check for axis mode suffixes
                if (strstr(mutableToken, "_POSITIVE_SIDE"))
                {
                    map.axisMode = AXIS_MODE_POSITIVE_SIDE;
                }
                else if (strstr(mutableToken, "_NEGATIVE_SIDE"))
                {
                    map.axisMode = AXIS_MODE_NEGATIVE_SIDE;
                }
                else if (strstr(mutableToken, "_POSITIVE_HALF"))
                {
                    map.axisMode = AXIS_MODE_POSITIVE_HALF;
                }
                else if (strstr(mutableToken, "_NEGATIVE_HALF"))
                {
                    map.axisMode = AXIS_MODE_NEGATIVE_HALF;
                }
                else if (strstr(mutableToken, "_POSITIVE"))
                {
                    map.axisMode = AXIS_MODE_DIGITAL;
                    map.axisThreshold = 1;
                }
                else if (strstr(mutableToken, "_NEGATIVE"))
                {
                    map.axisMode = AXIS_MODE_DIGITAL;
                    map.axisThreshold = -1;
                }
                else if (isTrigger && gJvsMap[player][action].call_type == JVS_CALL_SWITCH)
                {
                    // A trigger bound to a button acts as a button press (same as _POSITIVE)
                    map.axisMode = AXIS_MODE_DIGITAL;
                    map.axisThreshold = 1;
                }
                else
                {
                    map.axisMode = AXIS_MODE_FULL;
                }
            }
        }
    }
    else if (strncmp(mutableToken, "JOY", 3) == 0)
    {
        int devId, compId;
        char dirStr[32];
        if (sscanf(mutableToken, "JOY%d_BUTTON_%d", &devId, &compId) == 2)
        {
            map.type = INPUT_TYPE_JOY_BUTTON;
            map.deviceIndex = devId;
            map.sdlId = compId;
        }
        else if (sscanf(mutableToken, "JOY%d_AXIS_%d", &devId, &compId) == 2)
        {
            map.type = INPUT_TYPE_JOY_AXIS;
            map.deviceIndex = devId;
            map.sdlId = compId;
            if (strstr(mutableToken, "_POSITIVE_SIDE"))
                map.axisMode = AXIS_MODE_POSITIVE_SIDE;
            else if (strstr(mutableToken, "_NEGATIVE_SIDE"))
                map.axisMode = AXIS_MODE_NEGATIVE_SIDE;
            else if (strstr(mutableToken, "_POSITIVE_HALF"))
                map.axisMode = AXIS_MODE_POSITIVE_HALF;
            else if (strstr(mutableToken, "_NEGATIVE_HALF"))
                map.axisMode = AXIS_MODE_NEGATIVE_HALF;
            else if (strstr(mutableToken, "_POSITIVE"))
            {
                map.axisMode = AXIS_MODE_DIGITAL;
                map.axisThreshold = 1;
            }
            else if (strstr(mutableToken, "_NEGATIVE"))
            {
                map.axisMode = AXIS_MODE_DIGITAL;
                map.axisThreshold = -1;
            }
            else
                map.axisMode = AXIS_MODE_FULL;
        }
        else if (sscanf(mutableToken, "JOY%d_HAT%d_%s", &devId, &compId, dirStr) == 3)
        {
            map.type = INPUT_TYPE_JOY_HAT;
            map.deviceIndex = devId;
            map.sdlId = compId;
            if (strcmp(dirStr, "UP") == 0)
                map.axisThreshold = SDL_HAT_UP;
            else if (strcmp(dirStr, "DOWN") == 0)
                map.axisThreshold = SDL_HAT_DOWN;
            else if (strcmp(dirStr, "LEFT") == 0)
                map.axisThreshold = SDL_HAT_LEFT;
            else if (strcmp(dirStr, "RIGHT") == 0)
                map.axisThreshold = SDL_HAT_RIGHT;
        }
    }
    else if (strncmp(mutableToken, "MOUSE_", 6) == 0)
    {
        const char *mouseToken = mutableToken + 6;
        if (strcmp(mouseToken, "AXIS_X") == 0)
        {
            map.type = INPUT_TYPE_MOUSE_AXIS;
            map.sdlId = 0;
        }
        else if (strcmp(mouseToken, "AXIS_Y") == 0)
        {
            map.type = INPUT_TYPE_MOUSE_AXIS;
            map.sdlId = 1;
        }
        else if (strcmp(mouseToken, "LEFT_BUTTON") == 0)
        {
            map.type = INPUT_TYPE_MOUSE_BUTTON;
            map.sdlId = SDL_BUTTON_LEFT;
        }
        else if (strcmp(mouseToken, "RIGHT_BUTTON") == 0)
        {
            map.type = INPUT_TYPE_MOUSE_BUTTON;
            map.sdlId = SDL_BUTTON_RIGHT;
        }
        else if (strcmp(mouseToken, "MIDDLE_BUTTON") == 0)
        {
            map.type = INPUT_TYPE_MOUSE_BUTTON;
            map.sdlId = SDL_BUTTON_MIDDLE;
        }
    }
    if (map.type != INPUT_TYPE_NONE)
        addBinding(map);
    else
        log_warn("Unknown input '%s' in controls file, it will be ignored.", token);
}

/**
 * @brief Finds the internal player-centric index for a GameController from an SDL_JoystickID.
 * The internal index (0, 1, 2...) corresponds to the player number (P1, P2, P3...).
 * @param instance_id The SDL_JoystickID from an SDL_Event.
 * @return The internal player-centric index, or -1 if not found.
 */
int getControllerID(SDL_JoystickID instance_id)
{
    for (int i = 0; i < MAX_JOYSTICKS; i++)
    {
        if (sdlJoysticks.controllers[i])
        {
            SDL_Joystick *joy = SDL_GetGamepadJoystick(sdlJoysticks.controllers[i]);
            if (joy && SDL_GetJoystickID(joy) == instance_id)
                return i;
        }
    }
    return -1;
}

/**
 * @brief Finds the internal player-centric index for a raw Joystick from an SDL_JoystickID.
 * @param instance_id The SDL_JoystickID from an SDL_Event.
 * @return The internal player-centric index, or -1 if not found.
 */
int getJoystickID(SDL_JoystickID instance_id)
{
    for (int i = 0; i < MAX_JOYSTICKS; i++)
    {
        if (sdlJoysticks.joysticks[i])
        {
            if (SDL_GetJoystickID(sdlJoysticks.joysticks[i]) == instance_id)
                return i;
        }
    }
    return -1;
}

// A controller plugged in again has a new number in SDL: without its place given back, its inputs are nobody's until the
// game's next start. Two of one model are told apart by the first place left empty
static void controllerPluggedIn(SDL_JoystickID id)
{
    static SDL_GUID left[MAX_JOYSTICKS]; // the place of one that could not be opened kept for the next try
    static enum { PLACE_NONE, PLACE_JOYSTICK, PLACE_GAMEPAD } place[MAX_JOYSTICKS];
    if (getJoystickID(id) != -1 || getControllerID(id) != -1)
        return;
    SDL_GUID guid = SDL_GetJoystickGUIDForID(id);
    for (int i = 0; i < MAX_JOYSTICKS; i++)
    {
        SDL_Gamepad *pad = sdlJoysticks.controllers[i];
        SDL_Joystick *joy = pad ? SDL_GetGamepadJoystick(pad) : sdlJoysticks.joysticks[i];
        if (joy && SDL_JoystickConnected(joy))
            continue;
        if (joy)
        {
            left[i] = SDL_GetJoystickGUID(joy);
            place[i] = pad ? PLACE_GAMEPAD : PLACE_JOYSTICK;
        }
        if (place[i] == PLACE_NONE || memcmp(&left[i], &guid, sizeof(guid)) != 0)
            continue;
        // The old one closed first: it may still hold the device's exclusive access
        if (pad)
            SDL_CloseGamepad(pad);
        else if (joy)
            SDL_CloseJoystick(joy);
        sdlJoysticks.controllers[i] = place[i] == PLACE_GAMEPAD ? SDL_OpenGamepad(id) : NULL;
        sdlJoysticks.joysticks[i] = place[i] == PLACE_JOYSTICK ? SDL_OpenJoystick(id) : NULL;
        if (sdlJoysticks.controllers[i] || sdlJoysticks.joysticks[i])
        {
            place[i] = PLACE_NONE;
            log_warn("Controller of P%d ('%s') plugged in again", i + 1, SDL_GetJoystickNameForID(id));
        }
        else
            log_error("Controller of P%d ('%s') not opened again: %s", i + 1, SDL_GetJoystickNameForID(id), SDL_GetError());
        return;
    }
}

/**
 * @brief Applies game-specific logic to determine the correct player for an action.
 * Some actions are hardcoded to a specific player (e.g., P2_GearUp).
 * @param action The logical action being assigned.
 * @param player The player parsed from the INI file.
 * @return The corrected JVSPlayer.
 */
JVSPlayer fixPlayerForAction(LogicalAction action, int player)
{
    // Namco's N2 board and Gaelco's board read player 1's buttons only: remapPerGame puts these actions there
    if (gGrp == GROUP_DEAD_HEAT || gGrp == GROUP_GAELCO)
        return (JVSPlayer)player;

    if (action == LA_Boost)
        return PLAYER_2;

    if ((action == LA_GearUp || action == LA_GearDown) && gId != HARLEY_DAVIDSON_SBRG)
        return PLAYER_2;

    return (JVSPlayer)player;
}

/**
 * @brief Determines if a Mahjong action belongs to Player 2.
 * @param action The logical action to check.
 * @return True if it's a Player 2 mahjong action, false otherwise.
 */
bool isMahjongP2(LogicalAction action)
{
    switch (action)
    {
        case LA_L:
        case LA_M:
        case LA_N:
        case LA_Chi:
        case LA_Pon:
        case LA_Kan:
        case LA_Reach:
        case LA_Agari:
        case LA_Cancel:
        case LA_CardInsert:
            return true;
        default:
            return false;
    }
}

/**
 * @brief Loads and applies all control bindings from a given INI section.
 * @param section Pointer to the IniSection to parse.
 */
static void parseAndApplyBindings(const char *value, JVSPlayer player, LogicalAction action)
{
    char *value_copy = strdup(value);
    char *orSavePtr;
    char *orToken = strtok_r(value_copy, ",", &orSavePtr);
    while (orToken != NULL)
    {
        if (strchr(orToken, '+') != NULL)
        {
            int comboId = gNumComboGroups++;
            if (comboId >= MAX_COMBINATION_GROUPS)
                break;

            gComboGroups[comboId].action = action;
            gComboGroups[comboId].player = player;
            gComboGroups[comboId].numInputs = 0;
            gComboGroups[comboId].activeCount = 0;

            char *andSavePtr;
            char *andToken = strtok_r(orToken, "+", &andSavePtr);
            while (andToken != NULL && gComboGroups[comboId].numInputs < MAX_INPUTS_PER_COMBO)
            {
                while (*andToken == ' ')
                    andToken++;
                char *end = andToken + strlen(andToken) - 1;
                while (end > andToken && *end == ' ')
                {
                    *end = '\0';
                    end--;
                }

                if (strlen(andToken) > 0)
                {
                    parseSdlSource(andToken, player, action, comboId, gComboGroups[comboId].numInputs++);
                }
                andToken = strtok_r(NULL, "+", &andSavePtr);
            }
        }
        else
        {
            while (*orToken == ' ')
                orToken++;
            char *end = orToken + strlen(orToken) - 1;
            while (end > orToken && *end == ' ')
            {
                *end = '\0';
                end--;
            }

            if (strlen(orToken) > 0)
            {
                parseSdlSource(orToken, player, action, -1, 0);
            }
        }

        orToken = strtok_r(NULL, ",", &orSavePtr);
    }
    free(value_copy);
}

// A controls.ini without the keypad's keys (an older version's) gets the numeric keypad's, as a new file has them
// (controlIniGen.c)
static const char *const gKeypadDefaults[] = {"KEY_KP_0", "KEY_KP_1", "KEY_KP_2", "KEY_KP_3",        "KEY_KP_4",
                                              "KEY_KP_5", "KEY_KP_6", "KEY_KP_7", "KEY_KP_8",        "KEY_KP_9",
                                              "KEY_KP_MULTIPLY", "KEY_KP_ENTER, KEY_KP_PERIOD"};
static int gKeypadBound; // the keypad's keys the profile's sections name, bit k for key k

int loadProfileFromIni(const IniSection *section)
{
    if (!section)
        return 0;

    bool exitGameFound = false;
    if (strcmp(section->name, "Common") == 0)
        gKeypadBound = 0;

    for (int i = 0; i < section->numPairs; i++)
    {
        JVSPlayer player;
        LogicalAction action;
        if (!parseActionKey(section->pairs[i].key, &player, &action))
        {
            printf("Warning: Unknown action '%s'\n", section->pairs[i].key);
            continue;
        }

        if (action == LA_ExitGame)
            exitGameFound = true;
        if (action >= LA_Keypad0 && action <= LA_KeypadHash)
            gKeypadBound |= 1 << (action - LA_Keypad0);

        if (player != SYSTEM && (action != LA_Card1Insert && action != LA_Card2Insert))
            player = fixPlayerForAction(action, player);

        if (action == LA_Card2Insert && gameType == DIGITAL)
            player = PLAYER_2;

        if (strcmp(section->name, "Mahjong") == 0 && isMahjongP2(action))
            player = PLAYER_2;

        parseAndApplyBindings(section->pairs[i].value, player, action);
    }

    if (strcmp(section->name, "Driving") == 0)
        for (int key = 0; key <= LA_KeypadHash - LA_Keypad0; key++)
            if (!(gKeypadBound & (1 << key)))
                parseAndApplyBindings(gKeypadDefaults[key], PLAYER_1, (LogicalAction)(LA_Keypad0 + key));

    if (strcmp(section->name, "Common") == 0 && !exitGameFound)
    {
        parseAndApplyBindings("KEY_Escape, GC0_BUTTON_START + GC0_BUTTON_BACK, JOY0_BUTTON_11 + JOY0_BUTTON_10", SYSTEM, LA_ExitGame);
    }

    return 1;
}

// A profile's section, then [<section>.<short name>] over it: a key there replaces the section's own for this game
// alone, as windowsloader reads its controls.ini. The menus that need a button of their own (Dead Heat's test menu on
// Up and Down) then leave the other games as they are
static int loadProfileForGame(const IniConfig *ini, const char *name)
{
    IniSection *base = iniGetSection(ini, name);
    const char *game = getConfig()->gameShortTitle;
    char overName[96];
    IniSection *over = NULL;
    if (game && game[0])
    {
        snprintf(overName, sizeof(overName), "%s.%s", name, game);
        for (int i = 0; ini && i < ini->numSections && !over; i++)
            if (SDL_strcasecmp(ini->sections[i].name, overName) == 0)
                over = &ini->sections[i];
    }
    // Without the section itself, the built-in controls stay: a game's few keys alone would leave it no wheel
    if (!over || !base)
        return loadProfileFromIni(base);

    int baseCount = base->numPairs;
    IniKeyValuePair *pairs = (IniKeyValuePair *)malloc(sizeof(*pairs) * (size_t)(baseCount + over->numPairs + 1));
    if (!pairs)
        return loadProfileFromIni(base);
    int count = 0;
    for (int i = 0; i < baseCount; i++)
    {
        pairs[count] = base->pairs[i];
        for (int j = 0; j < over->numPairs; j++)
            if (SDL_strcasecmp(over->pairs[j].key, base->pairs[i].key) == 0)
                pairs[count].value = over->pairs[j].value;
        count++;
    }
    for (int j = 0; j < over->numPairs; j++)
    {
        bool inBase = false;
        for (int i = 0; i < baseCount && !inBase; i++)
            inBase = SDL_strcasecmp(over->pairs[j].key, base->pairs[i].key) == 0;
        if (!inBase)
            pairs[count++] = over->pairs[j];
    }
    // The section's name, which loadProfileFromIni goes by (Driving's keypad, Common's Escape)
    IniSection merged = {(char *)name, pairs, count};
    log_warn("Controls: [%s] read over [%s]", overName, name);
    int loaded = loadProfileFromIni(&merged);
    free(pairs);
    return loaded;
}

/**
 * @brief Loads global configuration settings from the [Config] section of the INI.
 * This now includes loading saved controller GUIDs for player mapping.
 * @param ini Pointer to the loaded IniConfig.
 */
void loadGlobalConfig(const IniConfig *ini)
{
    const IniSection *configSection = iniGetSection(ini, "Config");
    if (configSection)
    {
        printf("Loading global settings from [Config] section...\n");
        for (int i = 0; i < configSection->numPairs; i++)
        {
            const char *key = configSection->pairs[i].key;
            const char *value = configSection->pairs[i].value;
            int p_num = -1;
            char actionKeyBuffer[64];

            // Check for player-specific prefix like "P1_"
            if (sscanf(key, "P%d_%s", &p_num, actionKeyBuffer) == 2)
            {
                // Player-specific key found (e.g., "P1_Steer_DeadZone")
                char *deadzoneSuffix = strstr(actionKeyBuffer, "_DeadZone");
                if (deadzoneSuffix)
                {
                    *deadzoneSuffix = '\0'; // Trim to just the action name
                    for (int j = 0; j < NUM_ACTION_NAMES; j++)
                    {
                        if (strcmp(gActionNameMap[j].name, actionKeyBuffer) == 0)
                        {
                            LogicalAction action = gActionNameMap[j].action;
                            if (p_num >= 1 && p_num <= MAX_PLAYERS)
                            {
                                gActionProperties[p_num][action].deadzone = atoi(value);
                                printf("  Set P%d_%s DeadZone to %d\n", p_num, actionKeyBuffer, gActionProperties[p_num][action].deadzone);
                            }
                            break;
                        }
                    }
                }
                
                char *toggleSuffix = strstr(actionKeyBuffer, "_Toggle");
                if (toggleSuffix)
                {
                    *toggleSuffix = '\0'; // Trim to just the action name
                    for (int j = 0; j < NUM_ACTION_NAMES; j++)
                    {
                        if (strcmp(gActionNameMap[j].name, actionKeyBuffer) == 0)
                        {
                            LogicalAction action = gActionNameMap[j].action;
                            if (p_num >= 1 && p_num <= MAX_PLAYERS)
                            {
                                gActionProperties[p_num][action].isToggle = (atoi(value) != 0);
                                printf("  Set P%d_%s Toggle to %d\n", p_num, actionKeyBuffer, gActionProperties[p_num][action].isToggle);
                            }
                            break;
                        }
                    }
                }

                char *centeringSuffix = strstr(actionKeyBuffer, "_Centering");
                if (centeringSuffix)
                {
                    *centeringSuffix = '\0';
                    for (int j = 0; j < NUM_ACTION_NAMES; j++)
                    {
                        if (strcmp(gActionNameMap[j].name, actionKeyBuffer) == 0)
                        {
                            LogicalAction action = gActionNameMap[j].action;
                            if (p_num >= 1 && p_num <= MAX_PLAYERS)
                            {
                                gActionProperties[p_num][action].isCentering = (atoi(value) != 0);
                                printf("  Set P%d_%s Centering to %d\n", p_num, actionKeyBuffer, gActionProperties[p_num][action].isCentering);
                            }
                            break;
                        }
                    }
                }
            }
            else
            {
                // Handle generic keys and other settings
                char *deadzonePos = strstr(key, "_DeadZone");
                if (deadzonePos != NULL)
                {
                    // Generic key found (e.g., "Steer_DeadZone")
                    // Apply this setting to ALL players as a default
                    size_t actionNameLen = deadzonePos - key;
                    strncpy(actionKeyBuffer, key, actionNameLen);
                    actionKeyBuffer[actionNameLen] = '\0';

                    for (int j = 0; j < NUM_ACTION_NAMES; j++)
                    {
                        if (strcmp(gActionNameMap[j].name, actionKeyBuffer) == 0)
                        {
                            LogicalAction action = gActionNameMap[j].action;
                            int deadzoneVal = atoi(value);
                            for (int p = 1; p <= MAX_PLAYERS; p++)
                            {
                                // Set this only if a player-specific one wasn't already set
                                // (This requires ordering in the INI, or a second pass - for simplicity, we just set it)
                                gActionProperties[p][action].deadzone = deadzoneVal;
                            }
                            printf("  Set %s DeadZone to %d for all players (default)\n", actionKeyBuffer, deadzoneVal);
                            break;
                        }
                    }
                }
                
                char *togglePos = (char *)strstr(key, "_Toggle");
                if (togglePos != NULL)
                {
                    size_t actionNameLen = togglePos - key;
                    strncpy(actionKeyBuffer, key, actionNameLen);
                    actionKeyBuffer[actionNameLen] = '\0';

                    for (int j = 0; j < NUM_ACTION_NAMES; j++)
                    {
                        if (strcmp(gActionNameMap[j].name, actionKeyBuffer) == 0)
                        {
                            LogicalAction action = gActionNameMap[j].action;
                            bool toggleVal = (atoi(value) != 0);
                            for (int p = 0; p < MAX_ENTITIES; p++)
                            {
                                gActionProperties[p][action].isToggle = toggleVal;
                            }
                            printf("  Set %s Toggle to %d for all players (default)\n", actionKeyBuffer, toggleVal);
                            break;
                        }
                    }
                }

                char *centeringPos = (char *)strstr(key, "_Centering");
                if (centeringPos != NULL)
                {
                    size_t actionNameLen = centeringPos - key;
                    strncpy(actionKeyBuffer, key, actionNameLen);
                    actionKeyBuffer[actionNameLen] = '\0';
                    for (int j = 0; j < NUM_ACTION_NAMES; j++)
                    {
                        if (strcmp(gActionNameMap[j].name, actionKeyBuffer) == 0)
                        {
                            LogicalAction action = gActionNameMap[j].action;
                            bool centeringVal = (atoi(value) != 0);
                            for (int p = 0; p < MAX_ENTITIES; p++)
                            {
                                gActionProperties[p][action].isCentering = centeringVal;
                            }
                            printf("  Set %s Centering to %d for all players (default)\n", actionKeyBuffer, centeringVal);
                            break;
                        }
                    }
                }
                else if (strcmp(key, "ShakeIncreaseRate") == 0)
                {
                    gShakeIncreaseRate = atof(value);
                    printf("  Set ShakeIncreaseRate to %f\n", gShakeIncreaseRate);
                }
                else if (strcmp(key, "ShakeDecayRate") == 0)
                {
                    gShakeDecayRate = atof(value);
                    printf("  Set ShakeDecayRate to %f\n", gShakeDecayRate);
                }
                else if (strcmp(key, "ShakeMinScreenFraction") == 0)
                {
                    gShakeMinScreenFraction = atof(value);
                    printf("  Set ShakeMinScreenFraction to %f\n", gShakeMinScreenFraction);
                }
            }
        }
    }

    // Load saved controller GUIDs
    const IniSection *guidSection = iniGetSection(ini, "ControllerGUIDs");
    if (guidSection)
    {
        printf("Loading saved controller GUIDs...\n");
        for (int i = 0; i < guidSection->numPairs; i++)
        {
            int p_num;
            if (sscanf(guidSection->pairs[i].key, "P%d_GUID", &p_num) == 1)
            {
                if (p_num >= 1 && p_num <= MAX_PLAYERS)
                {
                    strncpy(gPlayerGUIDs[p_num], guidSection->pairs[i].value, 32);
                    gPlayerGUIDs[p_num][32] = '\0';
                    printf("  - Loaded P%d GUID: %s\n", p_num, gPlayerGUIDs[p_num]);
                }
            }
        }
    }
}

/**
 * @brief Adds an action to a list of "dirty" actions that need processing.
 * This prevents redundant processing if an action's state changes multiple
 * times between frames.
 * @param player The player associated with the action.
 * @param action The action that has changed state.
 */
void addActionToDirtyList(JVSPlayer player, LogicalAction action)
{
    if (action == LA_ExitGame && gActionStates[player][action].isActive)
        gExitPressed = true;
    for (int i = 0; i < gNumChangedActions; i++)
    {
        if (gChangedActions[i].player == player && gChangedActions[i].action == action)
            return; // Already dirty
    }
    gChangedActions[gNumChangedActions++] = (ChangedAction){player, action};
}

void updateBindingState(ControlBinding *binding, bool isActive, float analogValue)
{
    if (!binding || binding->type == INPUT_TYPE_NONE)
        return;

    if (binding->comboGroupId == -1)
    {
        bool isToggle = gActionProperties[binding->player][binding->action].isToggle;
        ActionState *state = &gActionStates[binding->player][binding->action];

        if (isToggle)
        {
            if (isActive && !state->isPhysicalActive)
            {
                state->isActive = !state->isActive;
                state->analogValue = state->isActive ? 1.0f : 0.0f;
                addActionToDirtyList(binding->player, binding->action);
            }
            state->isPhysicalActive = isActive;
        }
        else
        {
            if (state->isActive != isActive)
            {
                state->isActive = isActive;
                state->analogValue = analogValue;
                addActionToDirtyList(binding->player, binding->action);
            }
        }
    }
    else
    {
        ComboGroup *combo = &gComboGroups[binding->comboGroupId];
        if (combo->inputStates[binding->comboInputIndex] != isActive)
        {
            combo->inputStates[binding->comboInputIndex] = isActive;
            combo->activeCount += isActive ? 1 : -1;

            bool actionActive = (combo->activeCount == combo->numInputs);
            bool isToggle = gActionProperties[combo->player][combo->action].isToggle;
            ActionState *state = &gActionStates[combo->player][combo->action];

            if (isToggle)
            {
                if (actionActive && !state->isPhysicalActive)
                {
                    state->isActive = !state->isActive;
                    state->analogValue = state->isActive ? 1.0f : 0.0f;
                    addActionToDirtyList(combo->player, combo->action);
                }
                state->isPhysicalActive = actionActive;
            }
            else
            {
                if (state->isActive != actionActive)
                {
                    state->isActive = actionActive;
                    state->analogValue = actionActive ? 1.0f : 0.0f;
                    addActionToDirtyList(combo->player, combo->action);
                }
            }
        }
    }
}

/**
 * @brief Processes an SDL event and updates internal action states.
 * This is the main event handling function. It checks the event type and
 * updates the internal state of the corresponding logical action.
 * @param e Pointer to the SDL_Event to process.
 */
void processSdlEvent(const SDL_Event *e)
{
#ifdef __linux__
    // Make sure to use the variable, not the macro name
    if (e->type == SDL_WIIMOTION_EVENT)
    {
        int controllerIndex = e->user.code;
        int irX = (intptr_t)e->user.data1;
        int irY = (intptr_t)e->user.data2;

        if (irX == 0 || irX == 1023 || irY == 0 || irY == 767)
        {
            gActionStates[controllerIndex + 1][LA_Reload].isActive = true;
            addActionToDirtyList(controllerIndex + 1, LA_Reload);
        }
        else
        {
            gActionStates[controllerIndex + 1][LA_Reload].isActive = false;
            addActionToDirtyList(controllerIndex + 1, LA_Reload);
        }

        // The Wii Remote IR gives 0-1023 for X and 0-767 for Y.
        // We can normalize this to 0.0 - 1.0 to behave like our mouse input.
        float posX = 1.0f - (irX / 1023.0f);
        float posY = irY / 767.0f;

        // printf("idx: %d, x: %f, y: %f\n", controller_index, posX, posY);

        ActionState *stateX = &gActionStates[controllerIndex + 1][LA_GunX];
        if (fabs(stateX->analogValue - posX) > 0.001f)
        {
            stateX->analogValue = posX;
            addActionToDirtyList(controllerIndex + 1, LA_GunX);
        }

        ActionState *stateY = &gActionStates[controllerIndex + 1][LA_GunY];
        if (fabs(stateY->analogValue - posY) > 0.001f)
        {
            stateY->analogValue = posY;
            addActionToDirtyList(controllerIndex + 1, LA_GunY);
        }

        return; // Event handled
    }
#endif
    switch (e->type)
    {
        case SDL_EVENT_JOYSTICK_ADDED:
            controllerPluggedIn(e->jdevice.which);
            sdlFfbControllersChanged(true);
            break;
        case SDL_EVENT_JOYSTICK_REMOVED:
            sdlFfbControllersChanged(false);
            break;
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
        {
            log_debug("Key: %s, %d", SDL_GetScancodeName(e->key.scancode), e->key.scancode);
            BindingPair *keyPair = &gKeyBindings[e->key.scancode];
            for (int i = 0; i < MAX_INPUT_BINDINGS; i++)
            {
                ControlBinding *binding = &keyPair->bindings[i];
                if (binding->type != INPUT_TYPE_NONE)
                {
                    bool isActive = (e->type == SDL_EVENT_KEY_DOWN);
                    updateBindingState(binding, isActive, isActive ? 1.0f : 0.0f);
                }
            }
        }
        break;
        case SDL_EVENT_JOYSTICK_BUTTON_DOWN:
        case SDL_EVENT_JOYSTICK_BUTTON_UP:
        {
            log_debug("Joy Button: %s, %d", SDL_GetJoystickNameForID(e->jdevice.which), e->jbutton.button);
            int devIdx = getJoystickID(e->jdevice.which);
            if (devIdx != -1 && e->jbutton.button < MAX_JOY_BUTTONS)
            {
                BindingPair *joyBtnPair = &gJoyButtonBindings[devIdx][e->jbutton.button];
                for (int i = 0; i < MAX_INPUT_BINDINGS; i++)
                {
                    ControlBinding *binding = &joyBtnPair->bindings[i];
                    if (binding->type != INPUT_TYPE_NONE)
                    {
                        bool is_active = (e->type == SDL_EVENT_JOYSTICK_BUTTON_DOWN);
                        updateBindingState(binding, is_active, is_active ? 1.0f : 0.0f);
                    }
                }
            }
        }
        break;
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        case SDL_EVENT_GAMEPAD_BUTTON_UP:
        {
            log_debug("GC Button: %s, %d, %d", SDL_GetGamepadStringForButton(e->gbutton.button), e->gbutton.button, e->gbutton.which);
            int devIdx = getControllerID(e->gbutton.which);
            if (devIdx != -1 && e->gbutton.button < SDL_GAMEPAD_BUTTON_COUNT)
            {
                BindingPair *gcBtnPair = &gControllerButtonBindings[devIdx][e->gbutton.button];
                for (int i = 0; i < MAX_INPUT_BINDINGS; i++)
                {
                    ControlBinding *binding = &gcBtnPair->bindings[i];
                    if (binding->type != INPUT_TYPE_NONE)
                    {
                        bool is_active = (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN);
                        updateBindingState(binding, is_active, is_active ? 1.0f : 0.0f);
                    }
                }
            }
        }
        break;
        case SDL_EVENT_JOYSTICK_AXIS_MOTION:
        {
            // The value SDL gives and the JOYn it lands on (-1: no device of the bindings), to see what an axis carries
            int devIdx = getJoystickID(e->jaxis.which);
            log_debug("Joy Axis: %s, JOY%d axis %d = %d", SDL_GetJoystickNameForID(e->jaxis.which), devIdx, e->jaxis.axis,
                      e->jaxis.value);
            if (devIdx != -1 && e->jaxis.axis < MAX_JOY_AXES)
            {
                BindingPair *pair = &gJoyAxisBindings[devIdx][e->jaxis.axis];
                for (int i = 0; i < MAX_INPUT_BINDINGS; i++)
                {
                    ControlBinding *binding = &pair->bindings[i];
                    if (binding->type == INPUT_TYPE_NONE)
                        continue;

                    // UPDATED: Get deadzone from the action's properties
                    const int dead_zone = gActionProperties[binding->player][binding->action].deadzone;
                    ActionState *state = &gActionStates[binding->player][binding->action];
                    bool state_did_change = false;
                    float newVal;

                    if (binding->axisMode == AXIS_MODE_DIGITAL)
                    {
                        bool is_active = (abs(e->jaxis.value) > dead_zone)
                                             ? ((binding->axisThreshold > 0) ? (e->jaxis.value > 16384) : (e->jaxis.value < -16384))
                                             : false;

                        if (state->isActive != is_active)
                        {
                            state->isActive = is_active;
                            state_did_change = true;
                        }
                    }
                    else
                    {
                        if (binding->axisMode == AXIS_MODE_POSITIVE_SIDE || binding->axisMode == AXIS_MODE_NEGATIVE_SIDE)
                        {
                            newVal = axisSideValue(e->jaxis.value, dead_zone, binding->axisMode);
                        }
                        else if (gActionProperties[binding->player][binding->action].isCentering)
                        {
                            newVal = (abs(e->jaxis.value) < dead_zone) ? 0.5f : (float)(e->jaxis.value + 32768) / 65535.0f;
                        }
                        else
                        {
                            // For non-centering axes, the deadzone check is different.
                            // We check if the value has moved sufficiently from its resting point (-32768).
                            if (abs(e->jaxis.value - (-32768)) < dead_zone)
                            {
                                newVal = 0.0f;
                            }
                            else
                            {
                                newVal = (float)(e->jaxis.value + 32768) / 65535.0f;
                            }
                        }

                        if (binding->isInverted)
                            newVal = 1.0f - newVal;

                        if (binding->axisMode == AXIS_MODE_POSITIVE_HALF)
                        {
                            if (fabs(state->positiveContribution - newVal) > 0.001f)
                            {
                                state->positiveContribution = newVal;
                                state_did_change = true;
                            }
                        }
                        else if (binding->axisMode == AXIS_MODE_NEGATIVE_HALF)
                        {
                            if (fabs(state->negativeContribution - newVal) > 0.001f)
                            {
                                state->negativeContribution = newVal;
                                state_did_change = true;
                            }
                        }
                        else
                        { // AXIS_MODE_FULL
                            if (fabs(state->analogValue - newVal) > 0.001f)
                            {
                                state->analogValue = newVal;
                                state_did_change = true;
                            }
                        }
                    }
                    if (state_did_change)
                        addActionToDirtyList(binding->player, binding->action);
                }
            }
        }
        break;
        case SDL_EVENT_GAMEPAD_AXIS_MOTION:
        {
            int devIdx = getControllerID(e->gaxis.which);
            log_debug("Pad Axis: %s, GC%d %s = %d", SDL_GetGamepadNameForID(e->gaxis.which), devIdx,
                      SDL_GetGamepadStringForAxis((SDL_GamepadAxis)e->gaxis.axis), e->gaxis.value);
            if (devIdx != -1 && e->gaxis.axis < SDL_GAMEPAD_AXIS_COUNT)
            {
                BindingPair *pair = &gControllerAxisBindings[devIdx][e->gaxis.axis];
                for (int i = 0; i < MAX_INPUT_BINDINGS; i++)
                {
                    ControlBinding *binding = &pair->bindings[i];
                    if (binding->type == INPUT_TYPE_NONE)
                        continue;

                    // UPDATED: Get deadzone from the action's properties
                    const int deadZone = gActionProperties[binding->player][binding->action].deadzone;
                    ActionState *state = &gActionStates[binding->player][binding->action];
                    bool stateDidChange = false;
                    float newVal;

                    if (binding->axisMode == AXIS_MODE_DIGITAL)
                    {
                        bool isActive = (abs(e->gaxis.value) > deadZone)
                                            ? ((binding->axisThreshold > 0) ? (e->gaxis.value > 16384) : (e->gaxis.value < -16384))
                                            : false;
                        if (state->isActive != isActive)
                        {
                            state->isActive = isActive;
                            stateDidChange = true;
                        }
                    }
                    else
                    {
                        bool isTrigger =
                            (e->gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER || e->gaxis.axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);

                        if (binding->axisMode == AXIS_MODE_POSITIVE_SIDE || binding->axisMode == AXIS_MODE_NEGATIVE_SIDE)
                        {
                            newVal = axisSideValue(e->gaxis.value, deadZone, binding->axisMode);
                        }
                        else if (gActionProperties[binding->player][binding->action].isCentering && !isTrigger)
                        {
                            newVal = (abs(e->gaxis.value) < deadZone) ? 0.5f : (float)(e->gaxis.value + 32768) / 65535.0f;
                        }
                        else // This path is for triggers and other non-centering axes
                        {
                            newVal = (abs(e->gaxis.value) < deadZone) ? 0.0f : (float)e->gaxis.value / 32767.0f;
                        }

                        if (binding->isInverted)
                            newVal = 1.0f - newVal;

                        if (binding->axisMode == AXIS_MODE_POSITIVE_HALF)
                        {
                            if (fabs(state->positiveContribution - newVal) > 0.001f)
                            {
                                state->positiveContribution = newVal;
                                stateDidChange = true;
                            }
                        }
                        else if (binding->axisMode == AXIS_MODE_NEGATIVE_HALF)
                        {
                            if (fabs(state->negativeContribution - newVal) > 0.001f)
                            {
                                state->negativeContribution = newVal;
                                stateDidChange = true;
                            }
                        }
                        else
                        { // AXIS_MODE_FULL
                            if (fabs(state->analogValue - newVal) > 0.001f)
                            {
                                state->analogValue = newVal;
                                stateDidChange = true;
                            }
                        }
                    }

                    if (stateDidChange)
                        addActionToDirtyList(binding->player, binding->action);
                }
            }
        }
        break;
        case SDL_EVENT_JOYSTICK_HAT_MOTION:
        {
            int devIdx = getJoystickID(e->jhat.which);
            if (devIdx != -1 && e->jhat.hat < MAX_JOY_HATS)
            {
                HatBinding *hat = &gJoyHatBindings[devIdx][e->jhat.hat];

                // An array of the 4 directional bindings for easy iteration
                ControlBinding *directions[] = {&hat->up, &hat->down, &hat->left, &hat->right};

                for (int i = 0; i < 4; i++)
                {
                    ControlBinding *binding = directions[i];
                    if (binding->type == INPUT_TYPE_NONE)
                        continue;

                    // Check if the current hat state activates this direction
                    bool is_active = (e->jhat.value & binding->axisThreshold) != 0;
                    updateBindingState(binding, is_active, is_active ? 1.0f : 0.0f);
                }
            }
        }
        break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
        {
            if (e->button.button < MAX_MOUSE_BUTTONS)
            {
                BindingPair *mouseBtnPair = &gMouseButtonBindings[e->button.button];
                for (int mi = 0; mi < MAX_INPUT_BINDINGS; mi++)
                {
                    ControlBinding *binding = &mouseBtnPair->bindings[mi];
                    if (binding->type != INPUT_TYPE_NONE)
                    {
                        bool isActive = (e->type == SDL_EVENT_MOUSE_BUTTON_DOWN);
                        updateBindingState(binding, isActive, isActive ? 1.0f : 0.0f);
                        // Special behavior for shooting games requiring explicit mouse clicks
                        int x, y;
                        float touchX = 0.0f, touchY = 0.0f;
                        blitWindowToRender(e->motion.x, e->motion.y, &touchX, &touchY);
                        if (gId == PRIMEVAL_HUNT_SBPP && getConfig()->emulateTouchscreen &&
                            phIsInsideTouchScreen(touchX, touchY, &x, &y))
                        {
                            phTouchClick(x, y, e->type);
                            phIsDragging = isActive;
                        }
                        else
                        {
                            if (e->button.button == SDL_BUTTON_RIGHT && gId == TOO_SPICY_SBMV && isActive)
                            {
                                ActionState *state = &gActionStates[binding->player][LA_GunX];
                                state->analogValue = -1;
                                addActionToDirtyList(binding->player, LA_GunX);
                                state = &gActionStates[binding->player][LA_GunY];
                                state->analogValue = -1;
                                addActionToDirtyList(binding->player, LA_GunY);
                                gActionStates[binding->player][LA_Reload].isActive = isActive;
                                addActionToDirtyList(binding->player, LA_Reload);
                            }
                            else
                            {
                                addActionToDirtyList(binding->player, binding->action);
                            }
                        }
                    }
                }
                if (gameType == MAHJONG && getConfig()->emulateTouchscreen)
                    handleEloTouch(e, drawableW, drawableH);
                if (gGrp == GROUP_VF5 && getConfig()->vf5CabinetMode == TERMINAL)
                    handleEloTouch(e, drawableW, drawableH);
            }
        }
        break;
        case SDL_EVENT_MOUSE_MOTION:
        {
            float mX = e->motion.x;
            float mY = e->motion.y;
            float posX = 0.0f, posY = 0.0f;

            if (gId == PRIMEVAL_HUNT_SBPP)
            {
                float tX = mX, tY = mY;
                blitWindowToRender(mX, mY, &tX, &tY);
                int x, y;
                if (phIsDragging && phIsInsideTouchScreen(tX, tY, &x, &y))
                    phTouchClick(x, y, e->type);

                int motX = tX, motY = tY;
                phTouchScreenCursor(tX, tY, &motX, &motY);
                /* phYWin, not phY: phY is the GL viewport offset (bottom-up), the mouse is top-down. */
                int gunW = phW > 0 ? phW : renderWidth;
                int gunH = phH > 0 ? phH : renderHeight;
                posX = ((float)(motX - phX) / (float)gunW);
                posY = ((float)(motY - phYWin) / (float)gunH);
            }
            else
            {
                if (mX <= dest.X)
                    posX = 0;
                else if (mX >= (dest.W + dest.X - 5))
                    posX = dest.W;
                else
                    posX = mX - dest.X;

                if (mY <= dest.Y)
                    posY = 0;
                else if (mY >= (dest.H + dest.Y - 5))
                    posY = dest.H;
                else
                    posY = mY - dest.Y;

                posX /= dest.W;
                posY /= dest.H;
            }

            ControlBinding *bindingX = &gMouseAxisBindings[0]; // X-Axis
            ControlBinding *bindingY = &gMouseAxisBindings[1]; // Y-Axis
            static bool outOfBounds[MAX_PLAYERS + 1] = {false};
            JVSPlayer reloadPlayer = (bindingX->type != INPUT_TYPE_NONE) ? bindingX->player : PLAYER_1;
            if (gameType == SHOOTING && (posX <= 0.01 || posX >= 0.99 || posY <= 0.01 || posY >= 0.99))
            {
                outOfBounds[reloadPlayer] = true;
                if (gId == TOO_SPICY_SBMV)
                {
                    if (bindingX->type != INPUT_TYPE_NONE)
                    {
                        ActionState *state = &gActionStates[bindingX->player][LA_GunX];
                        state->analogValue = -1;
                        addActionToDirtyList(bindingX->player, LA_GunX);
                    }
                    if (bindingY->type != INPUT_TYPE_NONE)
                    {
                        ActionState *state = &gActionStates[bindingY->player][LA_GunY];
                        state->analogValue = -1;
                        addActionToDirtyList(bindingY->player, LA_GunY);
                    }
                }
                gActionStates[reloadPlayer][LA_Reload].isActive = true;
                addActionToDirtyList(reloadPlayer, LA_Reload);
                break;
            }
            else
            {
                if (outOfBounds[reloadPlayer])
                {
                    gActionStates[reloadPlayer][LA_Reload].isActive = false;
                    addActionToDirtyList(reloadPlayer, LA_Reload);
                    outOfBounds[reloadPlayer] = false;
                }
            }

            if (bindingX->type != INPUT_TYPE_NONE)
            {
                ActionState *state = &gActionStates[bindingX->player][bindingX->action];
                if (fabs(state->analogValue - posX) > 0.001f)
                {
                    if (bindingX->isInverted)
                        state->analogValue = 1.0 - posX;
                    else
                        state->analogValue = posX;
                    addActionToDirtyList(bindingX->player, bindingX->action);
                }
            }

            if (bindingY->type != INPUT_TYPE_NONE)
            {
                ActionState *state = &gActionStates[bindingY->player][bindingY->action];
                if (fabs(state->analogValue - posY) > 0.001f)
                {
                    if (bindingY->isInverted)
                        state->analogValue = 1.0 - posY;
                    else
                        state->analogValue = posY;
                    addActionToDirtyList(bindingY->player, bindingY->action);
                }
            }
        }
        break;
        case SDL_EVENT_WINDOW_MOUSE_LEAVE:
        case SDL_EVENT_WINDOW_MOUSE_ENTER:
        {
            Uint32 flags = SDL_GetWindowFlags(g_SdlWindow);
            if (!(flags & SDL_WINDOW_FULLSCREEN) && gId == GHOST_SQUAD_EVOLUTION_SBNJ)
            {
                if (e->type == SDL_EVENT_WINDOW_MOUSE_LEAVE)
                {
                    gActionStates[PLAYER_1][LA_Reload].isActive = true;
                    addActionToDirtyList(PLAYER_1, LA_Reload);
                }
                else // This case must be SDL_EVENT_WINDOW_ENTER
                {
                    gActionStates[PLAYER_1][LA_Reload].isActive = false;
                    addActionToDirtyList(PLAYER_1, LA_Reload);
                }
            }
        }
        break;
    }
}

/**
 * @brief Helper function to scan a pair of axis bindings and update detection flags.
 * @param pair The BindingPair to scan.
 * @param has_full_axis Array to track actions with full axis bindings.
 * @param has_half_axis Array to track actions with half axis bindings.
 * @param has_positive Array to track actions with positive half bindings.
 * @param has_negative Array to track actions with negative half bindings.
 */
static void scan_axis_bindings(BindingPair *pair, bool hasFullAxis[], bool hasHalfSxis[], bool hasPositive[][NUM_LOGICAL_ACTIONS],
                               bool hasNegative[][NUM_LOGICAL_ACTIONS])
{
    for (int k = 0; k < MAX_INPUT_BINDINGS; k++)
    {
        ControlBinding *binding = &pair->bindings[k];
        if (binding->type == INPUT_TYPE_NONE)
            continue;

        if (binding->axisMode == AXIS_MODE_FULL || binding->axisMode == AXIS_MODE_POSITIVE_SIDE ||
            binding->axisMode == AXIS_MODE_NEGATIVE_SIDE)
        {
            hasFullAxis[binding->action] = true;
        }
        else if (binding->axisMode == AXIS_MODE_POSITIVE_HALF)
        {
            hasHalfSxis[binding->action] = true;
            hasPositive[binding->player][binding->action] = true;
        }
        else if (binding->axisMode == AXIS_MODE_NEGATIVE_HALF)
        {
            hasHalfSxis[binding->action] = true;
            hasNegative[binding->player][binding->action] = true;
        }
    }
}

/**
 * @brief Scans all loaded bindings to detect combined axes and potential conflicts.
 * It checks if any logical action is bound to both a full axis (like a stick)
 * and a half-axis (like a trigger), which would cause a conflict. It then flags
 * actions that are correctly configured as combined axes.
 */
void detectCombinedAxes()
{
    // --- Use local variables for detection ---
    bool hasFullAxis[NUM_LOGICAL_ACTIONS] = {false};
    bool hasHalfAxis[NUM_LOGICAL_ACTIONS] = {false};
    bool hasPositive[MAX_ENTITIES][NUM_LOGICAL_ACTIONS] = {false};
    bool hasNegative[MAX_ENTITIES][NUM_LOGICAL_ACTIONS] = {false};

    // --- Pass 1: Scan all axis bindings and flag their types ---
    for (int i = 0; i < MAX_JOYSTICKS; i++)
    {
        for (int j = 0; j < MAX_JOY_AXES; j++)
        {
            scan_axis_bindings(&gJoyAxisBindings[i][j], hasFullAxis, hasHalfAxis, hasPositive, hasNegative);
        }
        for (int j = 0; j < SDL_GAMEPAD_AXIS_COUNT; j++)
        {
            scan_axis_bindings(&gControllerAxisBindings[i][j], hasFullAxis, hasHalfAxis, hasPositive, hasNegative);
        }
    }

    // --- Pass 2: Check for conflicts and print warnings ---
    for (int i = 0; i < NUM_LOGICAL_ACTIONS; i++)
    {
        if (hasFullAxis[i] && hasHalfAxis[i])
        {
            const char *action_name = "Unknown";
            for (int j = 0; j < NUM_ACTION_NAMES; j++)
            {
                if (gActionNameMap[j].action == i)
                {
                    action_name = gActionNameMap[j].name;
                    break;
                }
            }
            printf("The action '%s' is mapped to both a full axis (e.g., a stick) and half-axes (e.g., triggers).\n", action_name);
            printf("         The half-axis bindings will take priority and may override the full axis input.\n");
        }
    }

    // --- Pass 3: Flag actions that are correctly combined ---
    for (int p = 0; p < MAX_ENTITIES; p++)
    {
        for (int i = 0; i < NUM_LOGICAL_ACTIONS; i++)
        {
            if (hasPositive[p][i] && hasNegative[p][i])
            {
                gActionProperties[p][i].isCombinedAxis = true;
            }
        }
    }
}

/**
 * @brief Updates the analog value for any action flagged as a combined axis.
 * This is called every frame to calculate a single analog value from the
 * positive and negative contributions of two separate half-axes.
 */
void updateCombinedAxes()
{
    for (int p = PLAYER_1; p <= MAX_PLAYERS; p++)
    {
        for (int i = 0; i < NUM_LOGICAL_ACTIONS; i++)
        {
            if (gActionProperties[p][i].isCombinedAxis)
            {
                ActionState *state = &gActionStates[p][i];
                // Combine the two halves into a single -1 to 1 value, represented as 0.0 to 1.0
                float finalVal = 0.5f + (state->positiveContribution * 0.5f) - (state->negativeContribution * 0.5f);
                if (finalVal > 1.0f)
                    finalVal = 1.0f;
                if (finalVal < 0.0f)
                    finalVal = 0.0f;
                if (fabs(state->analogValue - finalVal) > 0.001f)
                {
                    state->analogValue = finalVal;
                    addActionToDirtyList((JVSPlayer)p, (LogicalAction)i);
                }
            }
        }
    }
}

// The key alone ends the game (controls.ini's ExitGame), not as a part of a combination
bool keyExitsGame(SDL_Scancode key)
{
    for (int i = 0; i < MAX_INPUT_BINDINGS; i++)
    {
        const ControlBinding *binding = &gKeyBindings[key].bindings[i];
        if (binding->type == INPUT_TYPE_KEY && binding->action == LA_ExitGame && binding->comboGroupId == -1)
            return true;
    }
    return false;
}

/**
 * @brief Processes all actions that have changed state since the last frame.
 * It iterates through the "dirty list", reads the current state of each action,
 * and sends the appropriate update to the JVS IO board.
 */
void processChangedActions()
{
    // Exit game triggers a clean shutdown via sdlQuit()
    if (gExitPressed)
    {
        gExitPressed = false;
        sdlQuit();
    }

    for (int i = 0; i < gNumChangedActions; i++)
    {
        JVSPlayer player = gChangedActions[i].player;
        LogicalAction actionId = gChangedActions[i].action;

        JVSActionMapping *map = &gJvsMap[player][actionId];
        ActionState *state = &gActionStates[player][actionId];
        switch (map->call_type)
        {
            case JVS_CALL_SWITCH:
                if ((gId == WANGAN_MIDNIGHT_MT3 || gId == WANGAN_MIDNIGHT_MT3DX) && actionId == LA_CardInsert)
                {
                    // Each press of the card key: a toggle's two states, a button's press
                    if (state->isActive || gActionProperties[player][actionId].isToggle)
                        n2CardPrinterKey();
                    break;
                }
                if ((gGrp == GROUP_ID4_EXP || gGrp == GROUP_ID4_JAP || gGrp == GROUP_ID5) && actionId == LA_CardInsert)
                {
                    if (state->isActive)
                    {
                        gTriggerInsertKey = true;
                        overlayShowMessage("Card Inserted", 3000, OVERLAY_BOTTOM_LEFT);
                    }
                    else
                    {
                        gTriggerInsertKey = false;
                        overlayShowMessage("Card Removed", 3000, OVERLAY_BOTTOM_LEFT);
                    }
                    break;
                }

                if ((actionId == LA_Card1Insert || actionId == LA_Card2Insert || actionId == LA_CardInsert)) // && (getConfig()->emulateHW210CardReader))
                {
                    char msg[32];
                    int cardNum = (actionId == LA_Card1Insert) ? 1 : 2;
                    OverlayPosition pos = (actionId == LA_Card1Insert) ? OVERLAY_BOTTOM_LEFT : OVERLAY_BOTTOM_RIGHT;

                    if (state->isActive)
                        snprintf(msg, sizeof(msg), "Card %d Inserted", cardNum);
                    else
                        snprintf(msg, sizeof(msg), "Card %d Removed", cardNum);

                    overlayShowMessage(msg, 3000, pos);
                }
                if (gGrp == GROUP_DEAD_HEAT && actionId == LA_Test)
                    overlayShowMessage(state->isActive ? "Test switch on" : "Test switch off", 3000, OVERLAY_BOTTOM_LEFT);
                setSwitch(player, map->jvsInput, state->isActive);
                break;
            case JVS_CALL_ANALOGUE:
                // Special handling for digital actions that control an analog JVS input
                switch ((int)actionId)
                {
                    case LA_Gas_Digital:
                    case LA_Brake_Digital:
                        state->analogValue = state->isActive ? 1.0f : 0.0f;
                        break;
                    case LA_Steer_Left:
                    case LA_Flying_Left:
                    case LA_Flying_Up:
                    case LA_Throttle_Slowdown:
                        state->analogValue = state->isActive ? 0.0f : 0.5f;
                        break;
                    case LA_Steer_Right:
                    case LA_Flying_Right:
                    case LA_Flying_Down:
                    case LA_Throttle_Accelerate:
                        state->analogValue = state->isActive ? 1.0f : 0.5f;
                        break;
                }

                if (getConfig()->idSteeringPercentageReduction > 0.0f && map->jvsInput == ANALOGUE_1 &&
                    (gGrp == GROUP_ID4_EXP || gGrp == GROUP_ID4_JAP || gGrp == GROUP_ID5))
                    state->analogValue = (state->analogValue - 0.5f) * (getConfig()->idSteeringPercentageReduction / 100.0f) + 0.5f;

                if (p1CrossHairInitialized && (map->jvsInput == ANALOGUE_1 || map->jvsInput == ANALOGUE_2))
                {
                    static float lastAnalogue1 = 0.5f;
                    static float lastAnalogue2 = 0.5f;
                    if (map->jvsInput == ANALOGUE_1)
                        lastAnalogue1 = state->analogValue;
                    else
                        lastAnalogue2 = state->analogValue;

                    float xPos = map->jvsInput == ANALOGUE_1 ? state->analogValue : lastAnalogue1;
                    float yPos = map->jvsInput == ANALOGUE_2 ? state->analogValue : lastAnalogue2;

                    updateCrosshairPosition(player - 1, xPos, yPos);
                }

                if (p2CrossHairInitialized && (map->jvsInput == ANALOGUE_3 || map->jvsInput == ANALOGUE_4))
                {
                    static float lastAnalogue3 = 0.5f;
                    static float lastAnalogue4 = 0.5f;
                    if (map->jvsInput == ANALOGUE_3)
                        lastAnalogue3 = state->analogValue;
                    else
                        lastAnalogue4 = state->analogValue;

                    float xPos = map->jvsInput == ANALOGUE_3 ? state->analogValue : lastAnalogue3;
                    float yPos = map->jvsInput == ANALOGUE_4 ? state->analogValue : lastAnalogue4;

                    updateCrosshairPosition(player - 1, xPos, yPos);
                }

                setAnalogue(map->jvsInput, (int)(state->analogValue * jvsAnalogueMaxValue));
                log_debug("JVS analogue %d = %d (P%d %s)", map->jvsInput, (int)(state->analogValue * jvsAnalogueMaxValue),
                          player, actionName(actionId));
                break;
            case JVS_CALL_COIN:
                if (state->isActive)
                    incrementCoin(player, 1);
                break;
            case JVS_CALL_KEYPAD:
                setKeypadKey((int)map->jvsInput, state->isActive);
                break;
            case JVS_CALL_NONE:
                break;
        }
    }
    gNumChangedActions = 0; // Clear the list for the next frame
}

/**
 * @brief Calculates and updates the gun shake effect for HOD4.
 * This function is called every frame for games that support it.
 * The direction threshold is based on the game's native resolution
 * (blitWidth/blitHeight) to ensure consistent sensitivity regardless
 * of window size, screen resolution, or letterboxing.
 */
void updateGunShake()
{
    // Screen fraction threshold — a direct fraction of the game's native resolution.
    // Default gShakeMinScreenFraction=0.15 means 15% of screen width/height,
    // which is consistent across any game resolution.
    float thresholdX = (blitWidth > 0) ? gShakeMinScreenFraction : 0.15f;
    float thresholdY = (blitHeight > 0) ? gShakeMinScreenFraction : 0.15f;

    for (int p = PLAYER_1; p <= PLAYER_2; p++)
    {
        // Work in normalized 0.0-1.0 space (already resolution-independent
        // because mouse coords are normalized by dest.W/dest.H in processSdlEvent)
        float normX = gActionStates[p][LA_GunX].analogValue;
        float normY = gActionStates[p][LA_GunY].analogValue;

        float deltaX = normX - gLastGunNormX[p];
        float deltaY = normY - gLastGunNormY[p];

        // Direction detection using game-native-pixel threshold.
        // With default threshold gShakeMinScreenFraction=0.15, the gun must
        // move 15% of the screen width/height before a direction reversal is registered.
        int currentDirX = (deltaX > thresholdX) ? 1 :
                          ((deltaX < -thresholdX) ? -1 : 0);
        int currentDirY = (deltaY > thresholdY) ? 1 :
                          ((deltaY < -thresholdY) ? -1 : 0);

        // Accumulate shake on direction reversal.
        // Multiply by jvsAnalogueMaxValue to maintain the existing scale
        // for ShakeIncreaseRate (since deltas are now in 0-1 normalized space
        // instead of 0-jvsAnalogueMaxValue JVS unit space).
        if (currentDirX != 0 && currentDirX == -gLastGunXDir[p])
            gShakeValue[p] += fabsf(deltaX) * gShakeIncreaseRate * jvsAnalogueMaxValue;

        if (currentDirY != 0 && currentDirY == -gLastGunYDir[p])
            gShakeValue[p] += fabsf(deltaY) * gShakeIncreaseRate * jvsAnalogueMaxValue;

        // Apply decay
        gShakeValue[p] *= gShakeDecayRate;
        if (gShakeValue[p] < 1.0f)
            gShakeValue[p] = 0.0f;

        // Clamp the shake value to the max internal range (0-512)
        if (gShakeValue[p] > 512.0f)
            gShakeValue[p] = 512.0f;

        // Map the 0-512 shake value to the final 512-1024 JVS output range
        int jvsOutputValue = 512 + (int)gShakeValue[p];

        // Send the analog values
        if (p == PLAYER_1)
        {
            setAnalogue(ANALOGUE_5, jvsOutputValue);
            setAnalogue(ANALOGUE_6, jvsOutputValue);
        }
        else if (p == PLAYER_2)
        {
            setAnalogue(ANALOGUE_7, jvsOutputValue);
            setAnalogue(ANALOGUE_8, jvsOutputValue);
        }

        // Update last known positions and directions for the next frame
        gLastGunNormX[p] = normX;
        gLastGunNormY[p] = normY;
        if (currentDirX != 0)
            gLastGunXDir[p] = currentDirX;
        if (currentDirY != 0)
            gLastGunYDir[p] = currentDirY;
    }
}

/**
 * @brief Saves the controller GUIDs back to controls.ini if they have changed.
 * This is called during initialization if a new controller was assigned to a player.
 */
void saveGuidsToIni()
{
    if (!gPlayerGUIDsDirty)
    {
        return;
    }

    // Into the controls.ini that was loaded. With none (the built-in bindings), nothing is written: a file holding
    // only the GUIDs, in the game's folder, would be the one the settings' Controls page reads, with no binding to map.
    if (!gLoadedControlsPath[0])
        return;
    // A write folder refused: controls.ini is the loader's own, only read
    if (writeDirRefused())
    {
        log_warn("write folder refused: the controllers' GUIDs not written into %s", gLoadedControlsPath);
        return;
    }
    printf("Saving updated controller GUIDs to %s...\n", gLoadedControlsPath);
    IniConfig *ini = iniLoad(gLoadedControlsPath);
    if (!ini)
        return;

    // Set the GUID value for each player. iniSetValue will create the section/key if needed.
    for (int player = 1; player <= MAX_PLAYERS; player++)
    {
        if (strlen(gPlayerGUIDs[player]) > 0)
        {
            char key[16];
            snprintf(key, sizeof(key), "P%d_GUID", player);
            iniSetValue(ini, "ControllerGUIDs", key, gPlayerGUIDs[player]);
        }
    }

    if (iniSave(ini, gLoadedControlsPath) > 0) // 1 on success, -1 on failure
    {
        printf("Successfully saved %s with updated GUIDs.\n", gLoadedControlsPath);
    }
    else
    {
        fprintf(stderr, "ERROR: Failed to save %s.\n", gLoadedControlsPath);
    }

    iniFree(ini);
    gPlayerGUIDsDirty = false;
}

/**
 * @brief Loads the bindings again from the controls file, for a game already running (the Tab controls page).
 * The devices stay as they were opened; only the bindings, the combinations and the [Config] settings change.
 */
void sdlReloadBindings(const char *controlsPath)
{
    memset(gKeyBindings, 0, sizeof(gKeyBindings));
    memset(gMouseButtonBindings, 0, sizeof(gMouseButtonBindings));
    memset(gMouseAxisBindings, 0, sizeof(gMouseAxisBindings));
    memset(gJoyAxisBindings, 0, sizeof(gJoyAxisBindings));
    memset(gJoyButtonBindings, 0, sizeof(gJoyButtonBindings));
    memset(gControllerAxisBindings, 0, sizeof(gControllerAxisBindings));
    memset(gControllerButtonBindings, 0, sizeof(gControllerButtonBindings));
    memset(gJoyHatBindings, 0, sizeof(gJoyHatBindings));
    memset(gComboGroups, 0, sizeof(gComboGroups));
    gNumComboGroups = 0;
    initActionProperties();

    IniConfig *ini = iniLoad(controlsPath && controlsPath[0] ? controlsPath : "controls.ini");
    int isProfileLoaded = 0;
    if (ini)
    {
        loadGlobalConfig(ini);
        loadProfileForGame(ini, "Common");
        if (gameType == DRIVING)
            isProfileLoaded = loadProfileForGame(ini, "Driving");
        else if (gameType == DIGITAL)
            isProfileLoaded = loadProfileForGame(ini, "Digital");
        else if (gameType == SHOOTING)
            isProfileLoaded = loadProfileForGame(ini, "Shooting");
        else if (gameType == FLYING)
            isProfileLoaded = loadProfileForGame(ini, "Flying");
        else if (gameType == MAHJONG)
            isProfileLoaded = loadProfileForGame(ini, "Mahjong");
        iniFree(ini);
    }
    if (!isProfileLoaded)
        setDefaultMappings();
    detectCombinedAxes();
}

#endif

bool needsPlayer(LogicalAction action, const char *name)
{
    switch ((int)action)
    {
        case LA_Boost:
        case LA_BoostRight:
        case LA_GearUp:
        case LA_GearDown:
        case LA_ViewChange:
        case LA_MusicChange:
        case LA_Flying_X:
        case LA_Flying_Y:
        case LA_Flying_Left:
        case LA_Flying_Right:
        case LA_Flying_Up:
        case LA_Flying_Down:
        case LA_Throttle:
        case LA_Throttle_Accelerate:
        case LA_Throttle_Slowdown:
        case LA_GunTrigger:
        case LA_MissileTrigger:
        case LA_ClimaxSwitch:
        case LA_CardInsert:
        case LA_Keypad0:
        case LA_Keypad1:
        case LA_Keypad2:
        case LA_Keypad3:
        case LA_Keypad4:
        case LA_Keypad5:
        case LA_Keypad6:
        case LA_Keypad7:
        case LA_Keypad8:
        case LA_Keypad9:
        case LA_KeypadStar:
        case LA_KeypadHash:
            return false;
        case LA_Up:
        case LA_Down:
        case LA_Left:
        case LA_Right:
            if (strcmp(name, "Driving") == 0)
                return false;
            else
                return true;
        default:
            if (strcmp(name, "Mahjong") == 0)
                return false;
            else
                return true;
    }
}

/**
 * @brief Helper to get the full "P1_Action" string for a binding.
 * Used for creating user-friendly error messages.
 * @param binding Pointer to the ControlBinding.
 * @param out_str Buffer to store the resulting string.
 * @param str_size Size of the output buffer.
 */
void getLogicalActionString(const ControlBinding *binding, char *outStr, size_t strSize, const char *name)
{
    const char *actionName = "Unknown";
    for (int i = 0; i < NUM_ACTION_NAMES; i++)
    {
        if (gActionNameMap[i].action == binding->action)
        {
            actionName = gActionNameMap[i].name;
            break;
        }
    }

    if (binding->player == SYSTEM)
    {
        snprintf(outStr, strSize, "%s", actionName);
    }
    else
    {
        if (needsPlayer(binding->action, name))
            snprintf(outStr, strSize, "P%d_%s", binding->player, actionName);
        else
            snprintf(outStr, strSize, "%s", actionName);
    }
}

int listSdlControllers(void)
{
    if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD))
    {
        fprintf(stderr, "Could not initialize SDL: %s\n", SDL_GetError());
        return 1;
    }

    int numJoysticks;
    SDL_JoystickID *joysticks = SDL_GetJoysticks(&numJoysticks);
    printf("Found %d controller(s)\n", numJoysticks);

    if (joysticks)
    {
        for (int i = 0; i < numJoysticks; i++)
        {
            SDL_JoystickID instanceId = joysticks[i];
            const char *name = SDL_GetJoystickNameForID(instanceId);
            SDL_GUID guid = SDL_GetJoystickGUIDForID(instanceId);
            char guidStr[33];
            SDL_GUIDToString(guid, guidStr, sizeof(guidStr));

            int count = 0;
            int index = 0;
            for (int j = 0; j < numJoysticks; j++)
            {
                instanceId = joysticks[j];
                const char *otherName = SDL_GetJoystickNameForID(instanceId);
                SDL_GUID other_guid = SDL_GetJoystickGUIDForID(instanceId);
                char other_guid_str[33];
                SDL_GUIDToString(other_guid, other_guid_str, sizeof(other_guid_str));
                if (strcmp(name, otherName) == 0 && strcmp(guidStr, other_guid_str) == 0)
                {
                    if (j < i)
                    {
                        index++;
                    }
                    count++;
                }
            }

            guidStr[4] = '0';
            guidStr[5] = '0';
            guidStr[6] = '0';
            guidStr[7] = '0';
            if (count > 1)
            {
                printf("  - %s %d: %s", name, index, guidStr);
            }
            else
            {
                printf("  - %s: %s", name, guidStr);
            }
            printf("\n");
        }
        SDL_free(joysticks);
    }
    SDL_Quit();
    return 0;
}

// The agent mode's inputs: by the names of controls.ini (Test, P1_Coin, P2_Start, ViewChange...), or the ones
// Supermodel's and sm2-emu's agent modes give a wheel (Steering, Accelerator). Only an action the game reads (its JVS
// mapping) is found.
bool sdlInputAgentFind(const char *name, int *player, int *action, AgentInputKind *kind)
{
    if (strcmp(name, "Steering") == 0)
        name = "Steer";
    else if (strcmp(name, "Accelerator") == 0)
        name = "Gas";
    JVSPlayer jvsPlayer;
    LogicalAction logicalAction;
    if (!parseActionKey(name, &jvsPlayer, &logicalAction))
        return false;
    const JVSActionMapping *map = &gJvsMap[jvsPlayer][logicalAction];
    if (map->call_type == JVS_CALL_NONE)
        return false;
    *player = jvsPlayer;
    *action = logicalAction;
    if (map->call_type != JVS_CALL_ANALOGUE)
        *kind = AGENT_INPUT_SWITCH;
    else
        *kind = logicalAction == LA_Steer ? AGENT_INPUT_AXIS : AGENT_INPUT_ANALOG;
    return true;
}

// Held as a controller would: a switch pressed when value is not 0, an analogue control 0..1 (the steering already
// turned into its 0..1, 0 at the left), applied with the frame's other changes
void sdlInputAgentSet(int player, int action, float value)
{
    ActionState *state = &gActionStates[player][action];
    if (gJvsMap[player][action].call_type == JVS_CALL_ANALOGUE)
    {
        state->isActive = true;
        state->analogValue = SDL_clamp(value, 0.0f, 1.0f);
    }
    else
    {
        state->isActive = value != 0.0f;
        state->analogValue = state->isActive ? 1.0f : 0.0f;
    }
    addActionToDirtyList((JVSPlayer)player, (LogicalAction)action);
}

// The value the game reads, written as is: a switch's state, an analogue channel's count
void sdlInputAgentSetRaw(int player, int action, int raw)
{
    const JVSActionMapping *map = &gJvsMap[player][action];
    if (map->call_type == JVS_CALL_ANALOGUE)
        setAnalogue(map->jvsInput, raw);
    else if (map->call_type == JVS_CALL_SWITCH)
        setSwitch((JVSPlayer)player, map->jvsInput, raw != 0);
    else if (map->call_type == JVS_CALL_COIN && raw > 0)
        incrementCoin((JVSPlayer)player, raw);
    else if (map->call_type == JVS_CALL_KEYPAD)
        setKeypadKey((int)map->jvsInput, raw != 0);
}

// What the game reads now: 1 for a pressed switch, an analogue channel's count, a player's coins
int sdlInputAgentGet(int player, int action)
{
    const JVSActionMapping *map = &gJvsMap[player][action];
    JVSIO *io = getJVSIO();
    switch (map->call_type)
    {
        case JVS_CALL_SWITCH:
            return (io->state.inputSwitch[player] & map->jvsInput) != 0;
        case JVS_CALL_ANALOGUE:
            return io->state.analogueChannel[map->jvsInput];
        case JVS_CALL_COIN:
            return player >= 1 ? io->state.coinCount[player - 1] : 0;
        case JVS_CALL_KEYPAD:
            return (sdlInputKeypad() >> (int)map->jvsInput) & 1;
        default:
            return 0;
    }
}

// Every input the game reads, under the name `set` takes: P2_ for player 2, no prefix for player 1 and the system
void sdlInputAgentList(void (*emit)(const char *name, AgentInputKind kind, void *context), void *context)
{
    for (int player = SYSTEM; player <= PLAYER_2; player++)
    {
        for (int i = 0; i < NUM_ACTION_NAMES; i++)
        {
            LogicalAction action = gActionNameMap[i].action;
            const JVSActionMapping *map = &gJvsMap[player][action];
            if (map->call_type == JVS_CALL_NONE || action == LA_ExitGame)
                continue;
            char name[80];
            if (player == PLAYER_2)
                snprintf(name, sizeof(name), "P2_%s", gActionNameMap[i].name);
            else
                snprintf(name, sizeof(name), "%s", gActionNameMap[i].name);
            AgentInputKind kind = map->call_type != JVS_CALL_ANALOGUE ? AGENT_INPUT_SWITCH
                                  : action == LA_Steer                ? AGENT_INPUT_AXIS
                                                                       : AGENT_INPUT_ANALOG;
            emit(name, kind, context);
        }
    }
}

// Every input the game reads, in its table's order, with the value it reads now: after the bindings, dead zones and
// inversions, or as the agent holds it. The name is controls.ini's without the player
void sdlInputGameInputs(void (*emit)(int player, const char *name, GameInputKind kind, int value, void *context), void *context)
{
    for (int player = SYSTEM; player <= PLAYER_2; player++)
    {
        for (int i = 0; i < NUM_ACTION_NAMES; i++)
        {
            LogicalAction action = gActionNameMap[i].action;
            const JVSActionMapping *map = &gJvsMap[player][action];
            if (map->call_type == JVS_CALL_NONE || action == LA_ExitGame)
                continue;
            GameInputKind kind = map->call_type == JVS_CALL_ANALOGUE ? GAME_INPUT_ANALOGUE
                                 : map->call_type == JVS_CALL_COIN   ? GAME_INPUT_COIN
                                                                     : GAME_INPUT_SWITCH;
            emit(player, gActionNameMap[i].name, kind, sdlInputAgentGet(player, action), context);
        }
    }
}
