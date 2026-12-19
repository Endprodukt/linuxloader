# Linking more than two cabinets

How each linking game of this fork goes beyond two cabinets, what a launcher passes to each cabinet, and where each
cabinet's number lives. Written for the Racecab image (cabinets on one 192.168.1.x network: .4, .5, .6, .7…), 25/11/2026,
from the games' executables and the link settings captured on the two cabinets (`saves_link_cab1`, `saves_link_cab2`).

## New: the loader writes the cabinet's number itself

Two `[Network]` keys (this fork, from the release after 3.0.15 -12):

| Key | Meaning |
|:--|:--|
| `LINK_ID` | This cabinet's number in the link, 1 for the first. 0 (the default) leaves the game's settings as they are. |
| `LINK_CABINETS` | How many cabinets the link has, where the game keeps such a number. 0 leaves it. |

Before the game starts, the loader writes them into the game's own settings (EEPROM, SRAM or test menu file, in the write
folder), as its test menu would, checksums included; the log says it on a `Link:` line. So **one set of settings (cab1's
`saves_link_cab1`) serves every cabinet**: the launcher tells them apart with `--set Network.LINK_ID=n
--set Network.LINK_CABINETS=N`. Nothing is written when the value is already there, when the file does not exist yet (the
game's test menu must have been saved once) or when its checksum is not right (the game would reset it anyway).

Checked here: Race TV, Initial D 4 Export and Initial D 5 Export, Dead Heat, Maximum Heat 3D, Maximum Tune 3DX+ and
Nirin, each started from cab1's settings with `LINK_ID=2`: the files written are byte for byte cab2's; with `LINK_ID=4
LINK_CABINETS=4` (Namco games, Nirin), byte for byte the files made by hand for a fourth cabinet. Cruis'n Blast: machine
ID 3 written in its three copies, SHA-1 right. Not run here (games not on this PC): OutRun 2, Hummer, R-Tuned, Tuning Race,
Tokyo Cop; their layouts were checked against the cab1 and cab2 files.

## Per game

| Game | Most cabinets | Loader today | `LINK_ID` writes | `LINK_CABINETS` writes | Address keys for N cabinets |
|:--|:--|:--|:--|:--|:--|
| OutRun 2 SP SDX | 4 | yes | LINK ID (EEPROM 0x1013/0x1063) | TOTAL MACHINE (0x1012/0x1062) | `OR2_IPADDRESS` = this cabinet, `OR2_NETMASK` |
| Hummer Extreme | 4 | yes | LINK ID (SRAM 0xC048/0xD124, minus 1) | TOTAL MACHINE (0xC04C/0xD128) | `IP_CAB1`..`IP_CAB4` = the cabinets in LINK ID order |
| SEGA Race TV | 4 (1 MAIN, 3 SUB) | yes | CABINET ID (EEPROM 0x1158/0x11D8; 1 = MAIN) | — (none in the game) | `SRTV_IPADDRESS` = this cabinet |
| Initial D 4 Export (Rev D) | 2 per pair | yes, per pair | SEAT: 1 and 3 → 1P, 2 and 4 → 2P | — | `ID_IP_SEAT_1`/`2` = the pair's two cabinets |
| Initial D 5 Export 2.0 | 2 per pair | yes, per pair | SEAT, likewise (Server Box bit kept) | — | likewise |
| R-Tuned | 4 | yes | LINK ID (SRAM 0xC011/0x1C011) | cabinets (0xC019/0x1C019) | `IP_CAB1`..`IP_CAB4` = the cabinets in LINK ID order |
| Dead Heat | 4 | yes | PCB ID (`testmode_game_options.bin`) | TOTAL MACHINES | none |
| Maximum Heat 3D | 4 | yes | PCB ID | TOTAL MACHINES | none |
| Dead Heat Riders | 4 | yes (one PC: 3 copies) | PCB ID | — (stays 4, as its menu sets it) | none |
| Maximum Tune 3 / 3DX+ | 4 | yes | PcbId (`testmode.lua`) | TotalMachine | none |
| Nirin | 4 | yes | PCB_ID (`testmode_game.lua`) | — (none in the game) | `IP_CAB1`..`IP_CAB4` = the cabinets in PCB ID order |
| Gaelco Championship Tuning Race | 4 | yes | link mode 1..4 (`switch.bin` 0x6C) | — | none |
| Ring Riders | 4 | yes | — (the order is the PCs' MAC order, from their addresses) | — | none |
| Tokyo Cop | 2 (master + slave) | yes | link mode: 1 master, 2 slave (`switch.bin` 0x38) | — | none (the slave connects to the master's address in `switch.bin`: 192.168.1.4 in the captured settings) |
| Cruis'n Blast 1.25 | 8 | yes | machine ID 1..8 (`pmuser/adj/save/net/machineID.*.txt`) | Network On when more than 1 | none |

"Loader today": nothing in linuxloader is limited to two cabinets; the limit of two is in the launcher
(`RunLinuxLoaderLinkGame.cmd`: `_link_cab1`/`_link_cab2`, `IP_CAB3`/`IP_CAB4` parked on .250/.251).

## The launcher for N cabinets

For cabinet n of N (addresses .4, .5, .6, .7 for cabinets 1 to 4):

```
--set Network.ENABLE_NETWORK_PATCHES=true
--set Network.LINK_ID=n --set Network.LINK_CABINETS=N
--set Network.OR2_IPADDRESS=<this cabinet> --set Network.OR2_NETMASK=255.255.255.0
--set Network.SRTV_IPADDRESS=<this cabinet>
--set Network.IP_CAB1=192.168.1.4 --set Network.IP_CAB2=192.168.1.5 --set Network.IP_CAB3=192.168.1.6 --set Network.IP_CAB4=192.168.1.7
--set Network.ID_IP_SEAT_1=<1P of this cabinet's pair> --set Network.ID_IP_SEAT_2=<2P of this cabinet's pair>
--write-dir <this cabinet's write folder>, holding cab1's settings
```

- `IP_CAB1..4`: the same list on every cabinet. With fewer than 4 cabinets, the unused ones must not be any PC's address
  (keep .250/.251 for 3 and 4 with two cabinets).
- `ID_IP_SEAT_1`/`2`: cabinets 1 and 2 are one pair (.4 and .5), cabinets 3 and 4 another (.6 and .7). Initial D 4 and 5
  only race in pairs.
- The cabinet's identity (`_link_cabN`) gives n; N is the number of cabinets started for this link.
- The per-cabinet templates `saves_link_cab2` are no longer needed with `LINK_ID`; keeping them does no harm (the loader
  rewrites only the number and the total).

## Where each number lives, for a file made by hand

Not needed with `LINK_ID`; kept for reference and for a release before it.

- **SEGA blocks** (OutRun 2, Hummer, Race TV, Initial D, R-Tuned): each settings block starts with a CRC-32 (reflected
  0xEDB88320, init 0xFFFFFFFF, **no** final XOR, little-endian) of the rest of the block, and exists twice; both copies
  and both CRCs must be changed.
  - OutRun 2: `eeprom.bin` blocks 0x1000 (CRC of 0x1004–0x104C) and 0x1050 (0x1054–0x109C); TOTAL 0x1012/0x1062,
    LINK ID 0x1013/0x1063 (bytes), GROUP 0x1014/0x1064 (keep 1).
  - Hummer Extreme: `sram.bin` blocks 0xC000 (0xC004–0xD0DC) and 0xD0DC (0xD0E0–0xE1B8); LINK ID − 1 at
    0xC048/0xD124, TOTAL at 0xC04C/0xD128 (32-bit).
  - Race TV: `eeprom.bin` records 0x1140 (0x1144–0x1188) and 0x11C0 (0x11C4–0x1208); CABINET ID − 1 at 0x1158/0x11D8
    (32-bit, 0 = MAIN).
  - Initial D 4 Export: `eeprom.bin` blocks 0x1000 (0x1004–0x1074) and 0x1074 (0x1078–0x10E8); seat at 0x102F/0x10A3
    (1 = 1P, 2 = 2P).
  - Initial D 5 Export: blocks 0x1000 (0x1004–0x1070) and 0x1070 (0x1074–0x10E0); seat at 0x102F/0x109F (bit 7 =
    Server Box off).
  - R-Tuned: `sram.bin` blocks 0xC000 (0xC004–0x1C000) and 0x1C000 (0x1C004–0x2C000); LINK ID 0xC011/0x1C011,
    cabinets 0xC019/0x1C019.
- **Namco** `save0` and `save1/testmode/testmode_game_options.bin` (20 bytes): CRC-16/ARC of bytes 2–17 at 0 and 18;
  bytes 2–17 = PCB ID, TOTAL MACHINES, a flag (1), NET GROUP, 32-bit.
- **Maximum Tune 3** `tmp/data/testmode.lua`, **3DX+** `tmp/data/etc/testmode.lua`: text, `PcbId = n-1`,
  `TotalMachine = N-1`, no checksum.
- **Nirin** `save0` and `save1/testmode/testmode_game.lua`: `PCB_ID = n`; `CHECK_SUM` = PCB_ID + IS_BATTLE (TRUE = 1) +
  GAME_DIFFICULTY + LAP + SELECT_TIME; the first and last 2 bytes are the 16-bit sum of the signed bytes between them.
  A linked cabinet needs `IS_BATTLE = TRUE` (OPERATION TYPE MULTI). From 3.0.15 -17 on, a first start
  without saved settings and without `LINK_ID` writes `IS_BATTLE = FALSE` (SINGLE): MULTI alone shows "LINK ERROR,
  NETWORK TIMED OUT" over the whole attract. With `LINK_ID`, these
  first settings become MULTI; `LINK_CABINETS` says it for any others: more than 1 MULTI, 1 SINGLE (a cabinet back
  alone needs it, or its test menu).
- **Gaelco** `linuxroot/home/save0` and `save1/switch.bin`: the 32-bit sum of the signed bytes after the first 16 at 0x0C;
  Tuning Race's link mode at 0x6C, Tokyo Cop's at 0x38.
- **Cruis'n Blast** `pmuser/adj/save/net/machineID.0.txt` (and `.1`, `.2`, the same): 32-bit 20, the SHA-1 of the text
  with its final NUL, the text's length, the text (`val = n-1`).

## What a bigger setting does to a smaller link

- **OutRun 2**: TOTAL MACHINE above the cabinets running stays on "CHECKING NETWORK NOW" and never races (read in the
  game, not run). `LINK_CABINETS` must be the cabinets actually started. Its addresses must follow LINK ID order (it
  computes the others from its own), and GROUP stay the same everywhere.
- **R-Tuned**: probably the same as OutRun (same messages); not run. Keep `LINK_CABINETS` exact.
- **Hummer**: TOTAL only sets how long it waits for entries; it should race with the cabinets present (read, not run).
- **Dead Heat, Maximum Heat 3D, Dead Heat Riders**: with more cabinets set than present they wait about 60 s at boot,
  then link those present (Dead Heat verified with 4 set and 2 running). Every cabinet must have the same total. Dead Heat
  needs NET GROUP = the network's third number (1).
- **Maximum Tune 3DX+**: about 300 s of checking at boot, then links those present (verified: 3 set, 2 running).
- **Race TV**: exactly one MAIN (`LINK_ID=1`); the MAIN counts the SUBs that join.
- **Nirin, Gaelco, Cruis'n Blast**: no total; nothing breaks a smaller link. Cruis'n Blast's IDs only need to differ.

## Other limits

- On one PC (`LOCAL_LINK_ADDRESS`), copies use 127.0.0.2 to .9: 8 at most. Dead Heat Riders accepts only 3 copies there
  (its address check), between PCs it takes 4.
- Maximum Tune and Cruis'n Blast take this PC's address from the card that carries Windows' route to the Internet: that
  must be the cabinets' network card.
- Cruis'n Blast between PCs: UDP 46500 and 46516–46547 (or the program) open in the firewall.
- Initial D 4 Japan (Server Box) and the games not on these cabinets (Harley, Too Spicy, Virtua Tennis 3, Virtua Fighter 5,
  Initial D 5 Japan, After Burner Climax) were not looked at.

## Verified on one PC (links of 3 and 4 copies)

Dead Heat (3: "LINKED= 3"), Maximum Heat 3D (3), Maximum Tune 3DX+ (3: "LINK COUNT 3"), Nirin (4: the four slots
connected), Cruis'n Blast (3: a race with 3 humans). None of the 3- or 4-cabinet links was tried between PCs.
