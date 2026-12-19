#pragma once

#include <stdbool.h>

// Maximum Tune 3's card reader-printer on its serial port, its cards in files (n2CardPrinter.c)
void n2CardPrinterInstall(void);
// The card key pressed: the card offered at the reader's slot, or taken back
void n2CardPrinterKey(void);
// A real card held to the reader (nfcReader.h): its access code's card becomes the player's (blocking: ArcServer)
bool n2CardPrinterSelectPlayer(const char *code);
// The real card on the reader (true), or taken off it: offered at the slot, or taken back
void n2CardPrinterRealCard(bool onReader);
// A card is in the reader-printer: the game may still write it
bool n2CardPrinterCardInside(void);
