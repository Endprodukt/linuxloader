#pragma once

// The cabinets of a link found on the network ([Game.<short name>] LINK = AUTO, lanLink.c): each cabinet that starts
// the game says so by a broadcast on UDP 50766 on the PC's network, listens until LINK_WAIT ms after the first of them
// started, and takes the smallest free number from 1 (cabinets started together: in the order of their addresses). Late
// cabinets take the next free number

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// The search (once, at the start); the cabinet's number, 0 alone (no network, no free number)
int lanLinkStart(int maximum);
// This cabinet's number, 1.. (0 alone)
int lanLinkCabinet(void);
// The cabinets linked now: the highest number heard (this one's included), 0 alone
int lanLinkCount(void);
// The cabinets linked when this one chose: those started within LINK_WAIT of the first (the games that read it once)
int lanLinkStartCount(void);
// Cabinet number's address (network order), 0 for none heard
uint32_t lanLinkAddress(int number);

#ifdef __cplusplus
}
#endif
