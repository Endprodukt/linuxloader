#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

// Initial D 4 and 5 cards kept on ArcServer ([Cards] ARCSERVER and AIME_ACCESS_CODE). The game runs with its own file
// card (cFileCardIF, InidCrdNNN.crd); the card file lives in a folder of its own, filled from the server when the
// loader starts and sent back each time the game writes it. The access code only picks the player's card, as Initial
// D Zero's Aime does.

#ifdef __cplusplus
extern "C"
{
#endif

    // After initPatch (idCardSize known). Points ID_CARDFOLDER at the server card's folder when the server is set.
    void idCardServerInit(void);
    bool idCardServerActive(void);
    // sharedFopen's card branch: a card file opened for writing is sent to the server when it is closed
    void idCardServerOpened(FILE *file, const char *path, const char *mode);
    // sharedFclose, after the file is closed
    void idCardServerClosed(FILE *file);

    // A real card held to the reader (nfcReader.h): that access code's card becomes the game's (ArcServer's with
    // ARCSERVER, else <ID_CARDFOLDER>/nfc-cards/<family>-<code>); blocking. false when no real reader is chosen
    bool idCardSelectPlayer(const char *code);
    // The game's file card reader asks for a card to take (false), or has one inside (true): checkTrgOn (patch.c)
    void idCardAsked(bool inside);
    // A card is inside: the game may still write its file
    bool idCardInGame(void);

    // One HTTP request to [Cards] ARCSERVER for another game's card (Maximum Tune 3's, n2CardPrinter.c): the status,
    // -1 when the server is not set or did not answer; the answer's body in out (*outLen bytes, at most outMax)
    int arcServerRequest(const char *method, const char *path, const uint8_t *body, int bodyLen, uint8_t *out,
                         int outMax, int *outLen);

#ifdef __cplusplus
}
#endif
