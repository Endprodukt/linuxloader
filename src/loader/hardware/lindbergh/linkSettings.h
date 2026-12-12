#pragma once

#ifdef __cplusplus
extern "C"
{
#endif

    // [Network] LINK_ID and LINK_CABINETS: this cabinet's number in the link (1 to 8) and how many cabinets the link
    // has, written into the game's own settings (its EEPROM, SRAM or test menu files, in the write folder when there is
    // one) before the game starts, as its test menu would; 0 leaves them as they are. Each game takes what it has: a
    // LINK ID, a cabinet or seat number, a total of machines. Called once the game is known and the write folder entered.
    // Without LINK_ID, Nirin's first settings say it is alone (OPERATION TYPE SINGLE)
    void linkSettingsApply(void);

#ifdef __cplusplus
}
#endif
