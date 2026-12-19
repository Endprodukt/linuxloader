// A real NFC card held to the PC's reader picks the player's card and inserts it (realCard.h), as windowsloader's card
// unit does with its real readers (cardrw.cpp): the card's access code is the player's, in place of AIME_ACCESS_CODE.

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "realCard.h"
#include "nfcReader.h"
#include "cardReader.h"
#include "idCardServer.h"
#include "jvs.h"
#include "../namco/n2CardPrinter.h"
#include "../../config/config.h"
#include "../../graphics/overlayMsgs.h"
#include "../../input/sdlInput.h"
#include "../../log/log.h"

extern uint32_t gId;
extern int gGrp;

typedef enum
{
    GAME_NONE,
    GAME_INITIAL_D, // Initial D 4 and 5's file cards (idCardServer.c)
    GAME_HW210,     // Virtua Tennis 3, VF5, R-Tuned (cardReader.c)
    GAME_MT3        // Maximum Tune 3's reader-printer (n2CardPrinter.c)
} CardGame;

static CardGame game(void)
{
    EmulatorConfig *config = getConfig();
    if ((gGrp == GROUP_ID4_EXP || gGrp == GROUP_ID4_JAP || gGrp == GROUP_ID5) && config->emulateIDCardReader)
        return GAME_INITIAL_D;
    if (config->emulateHW210CardReader)
        return GAME_HW210;
    if (gId == WANGAN_MIDNIGHT_MT3 || gId == WANGAN_MIDNIGHT_MT3DX)
        return GAME_MT3;
    return GAME_NONE;
}

static char code[21];            // the card being picked or inserted
static unsigned lastSerial = 0;  // the reader's card it came from
static bool busy = false;        // its player's card being picked (selectThread)
static bool inserted = false;    // in the game
static SDL_AtomicInt done;       // selectThread finished: 1 picked, 2 not
static CardGame current = GAME_NONE;

// The player's card picked, on a thread of its own: ArcServer may take seconds
static int selectThread(void *unused)
{
    (void)unused;
    bool ok = false;
    switch (current)
    {
        case GAME_INITIAL_D:
            ok = idCardSelectPlayer(code);
            break;
        case GAME_HW210:
            cardReaderSelectPlayer(code);
            ok = true;
            break;
        case GAME_MT3:
            ok = n2CardPrinterSelectPlayer(code);
            break;
        default:
            break;
    }
    SDL_SetAtomicInt(&done, ok ? 1 : 2);
    return 0;
}

// A card the game may still write: another player's picked now would take its place, and its data
static bool cardInGame(void)
{
    switch (current)
    {
        case GAME_INITIAL_D:
            return idCardInGame();
        case GAME_MT3:
            return n2CardPrinterCardInside();
        default:
            return false;
    }
}

// The card in the game (true) or out of it, as the card key puts it
static void insert(bool in)
{
    switch (current)
    {
        case GAME_INITIAL_D:
            sdlInputAgentSet(PLAYER_1, LA_CardInsert, in ? 1.0f : 0.0f); // gTriggerInsertKey (sdlInput.c)
            break;
        case GAME_HW210:
            // R-Tuned's card switch is CardInsert, Virtua Tennis 3's and VF5's player 1's Card1Insert
            sdlInputAgentSet(PLAYER_1, gId == R_TUNED_SBQW ? LA_CardInsert : LA_Card1Insert, in ? 1.0f : 0.0f);
            break;
        case GAME_MT3:
            n2CardPrinterRealCard(in);
            break;
        default:
            break;
    }
    inserted = in;
}

void realCardPoll(void)
{
    static bool checked = false;
    if (!checked)
    {
        checked = true;
        current = nfcReaderMode() == NFC_READER_EMULATED ? GAME_NONE : game();
        if (nfcReaderMode() != NFC_READER_EMULATED && current == GAME_NONE)
            log_warn("nfc: CARD_READER is set, but this game reads no card the loader emulates (or its card reader "
                     "emulation is off): the real reader is not used");
    }
    if (current == GAME_NONE)
        return;

    NfcCard card;
    bool onReader = nfcReaderCard(&card);

    if (busy)
    {
        int result = SDL_GetAtomicInt(&done);
        if (!result)
            return;
        busy = false;
        if (result == 1 && onReader && card.serial == lastSerial)
            insert(true);
        else if (result != 1)
            log_warn("nfc: the card of %s could not be picked: not inserted", code);
    }

    if (onReader && card.serial != lastSerial)
    {
        // Another card (or the same one held again): the one in the game taken out, this one's player picked
        if (inserted)
            insert(false);
        static unsigned waitingSerial = 0;
        if (cardInGame())
        {
            if (card.serial != waitingSerial)
            {
                waitingSerial = card.serial;
                log_warn("nfc: a card held to the reader while the game has one in: picked once the game ejects it");
                overlayShowMessage("A card is in the game: wait for its end", 3000, OVERLAY_BOTTOM_LEFT);
            }
            return;
        }
        lastSerial = card.serial;
        nfcAccessDigits(&card, code);
        log_warn("nfc: card %s held to the reader: its player's card picked, then inserted", code);
        char message[64];
        snprintf(message, sizeof(message), "Card ...%s", code + 16);
        overlayShowMessage(message, 3000, OVERLAY_BOTTOM_LEFT);
        busy = true;
        SDL_SetAtomicInt(&done, 0);
        SDL_Thread *thread = SDL_CreateThread(selectThread, "realCard", NULL);
        if (thread)
            SDL_DetachThread(thread);
        else
            SDL_SetAtomicInt(&done, 2);
    }
    else if (!onReader && inserted)
    {
        log_warn("nfc: card %s taken off the reader: taken out", code);
        insert(false);
    }
}
