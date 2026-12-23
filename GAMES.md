# Supported games

The games this edition of Linux Loader runs on Windows, then one sheet per game: its own options, its controls,
its force feedback, its link, its lamps and what is known not to work. The options common to all games and
the link between cabinets are in [README.md](README.md); how each game links, in
detail, in [docs/Link-Cabinets.md](docs/Link-Cabinets.md); how the fork is built and tested is in
[NOTES.md](NOTES.md).

The driving games have full sheets: this fork works on them and tests them. The other Lindbergh games come
from upstream Linux Loader and have shorter sheets.

The sheets describe release 3.0.15 -24 (17 December 2026).

## Reading the sheets

- **State**:
  - *plays*: races played from the coin to the finish or the end of the time, with the controls and force
    feedback of the sheet;
  - *plays, with reservations*: something is missing or was not checked, said in the sheet;
  - *upstream*: listed as working by upstream Linux Loader; not tested by this fork.
- **Short name**: the name in `[Game.<short name>]`, in the window's title and in `--list-games`. The loader
  recognizes a game by its program's code, not by its file name. CRC-32 values are those of a clean dump of the
  whole file.
- **Own options** are in the section `[Game.<short name>]` of `linuxloader.ini`; the settings menu (Tab) and the
  picker's game options show them, except where the sheet says "in the file only".
- **Controls**: the keys of `controls.ini`, in `[Common]` and in the section of the game's kind. See
  [Keys common to the driving games](#keys-common-to-the-driving-games). A control the sheet does not name does
  nothing known in that game.
- **Force feedback**, in the table, says where it comes from: *Sega servoboard* and *Kickback board* (the cabinet's
  wheel board is emulated) or *motor outputs* (the game computes the torque). The general settings are in
  [README.md](README.md#force-feedback).
- **Link**: the most cabinets the game takes. "Proven" means a race shared by two real cabinets, with the date it
  was last seen; "one PC" means several copies linked on one PC (`LOCAL_LINK_ADDRESS`). No link of three or more
  cabinets was tried between PCs. `LINK_ID` and `LINK_CABINETS` are only written when the game's settings file
  already exists in the write folder: save the test menu once first.
- **Lamps and outputs**: the names sent by the outputs (`[Outputs]` of `linuxloader.ini`). `RawLamps` is the first
  byte of the game's outputs, `RawLamps1` the second, and so on; `lamp0` is bit 7 of `RawLamps`, `lamp7` its bit 0,
  `lamp8` bit 7 of `RawLamps1`. `RawDrive` carries the Sega servo board's commands; the other wheel boards'
  own messages, untranslated, are `RawKickback`, `RawGaelco` and `RawCruisnBlast`. The lamps
  known are also sent by name, the same in every game: `LampStart`, `LampView1`, `LampBoost`, `LampBrake`...
- **Not listened to**: most tests were run without speakers. Sound is said to be checked only where a sheet says so.

## The games

### Driving games

| Game | Short name | Platform | State | Force feedback | Link |
|---|---|---|---|---|---|
| [OutRun 2 SP SDX](#outrun-2-sp-sdx-outrun2-outrun2-rev-a) | `outrun2`, `outrun2-rev-a` | Lindbergh, 2006 | plays | Sega servoboard | 4 |
| [Hummer, Hummer Extreme](#hummer-and-hummer-extreme-hummer-sdlx-hummer-hummer-ext-hummer-ext-mdx) | `hummer`, `hummer-sdlx`, `hummer-ext`, `hummer-ext-mdx` | Lindbergh, 2008 and 2009 | plays (Extreme); the others upstream | Sega servoboard | 4 |
| [SEGA Race TV](#sega-race-tv-srtv) | `srtv` | Lindbergh, 2008 | plays | Sega servoboard | 4 |
| [R-Tuned: Ultimate Street Racing](#r-tuned-ultimate-street-racing-r-tuned) | `r-tuned` | Lindbergh, 2008 | plays | Sega servoboard | 4 |
| [Initial D Arcade Stage 4 Export](#initial-d-arcade-stage-4-export-id4-exp-rev-b--c--d) | `id4-exp-rev-b`, `-c`, `-d` | Lindbergh, 2007 | plays (Rev D) | Sega servoboard | 2 |
| [Initial D Arcade Stage 4 (Japan)](#initial-d-arcade-stage-4-japan-id4-rev-a--b--c--d--g--z) | `id4-rev-a` to `-z` | Lindbergh, 2007 | plays (Rev B) | Sega servoboard | not working |
| [Initial D Arcade Stage 5](#initial-d-arcade-stage-5-id5-exp-id5-exp-20-id5-exp-20a-id5-jap-rev-a--c--f) | `id5-exp`, `id5-exp-20`, `id5-exp-20a`, `id5-jap-rev-a`, `-c`, `-f` | Lindbergh, 2009 | plays (Export 2.0) | Sega servoboard | 2 (Export 2.0) |
| [Harley-Davidson: King of the Road](#harley-davidson-king-of-the-road-harley) | `harley` | Lindbergh, 2009 | upstream | none | none on Windows |
| [Dead Heat](#dead-heat-deadheat) | `deadheat` | Namco ES1, 2011 | plays | Kickback board | 4 |
| [Maximum Heat 3D](#maximum-heat-3d-maxheat3d) | `maxheat3d` | Namco ES1, 2011 | plays | Kickback board | 4 |
| [Dead Heat Riders](#dead-heat-riders-deadheatriders) | `deadheatriders` | Namco N2, 2013 | plays, with reservations | Kickback board | 4 |
| [Nirin](#nirin-nirin) | `nirin` | Namco ES1, 2009 | plays | none (no motor) | 4 |
| [Wangan Midnight Maximum Tune 3](#wangan-midnight-maximum-tune-3-mt3) | `mt3` | Namco N2, 2007 | plays | Kickback board | 4 |
| [Wangan Midnight Maximum Tune 3DX+](#wangan-midnight-maximum-tune-3dx-mt3dx) | `mt3dx` | Namco N2, 2008 | plays, with reservations | Kickback board | 4 |
| [Championship Tuning Race](#championship-tuning-race-gaelcotuning) | `gaelcotuning` | Gaelco PC, 2005 | plays | motor outputs | 4 |
| [Ring Riders](#ring-riders-ringriders) | `ringriders` | Gaelco PC, 2004 | plays | motor outputs | 4 |
| [Tokyo Cop](#tokyo-cop-tokyocop) | `tokyocop` | Gaelco PC, 2003 | plays | motor outputs | 2 |
| [Cruis'n Blast 1.25](#cruisn-blast-cruisnblast) | `cruisnblast` | Raw Thrills PC, 2017 | plays | motor torque | 8 |

### Other games

All *upstream*: none of them was played by this fork.

| Game | Short names | Platform | Kind |
|---|---|---|---|
| [After Burner Climax](#after-burner-climax) | `abc`, `abc-rev-a`, `-b`, `abc-sdx`, `abc-sdx-rev-a`, `abc-se`, `abc-se-rev-a` | Lindbergh, 2006 | flying |
| [The House of the Dead 4, 4 Special](#the-house-of-the-dead-4-4-special-and-ex) | `hod4-rev-a`, `-b`, `-c`, `hod4-sp`, `hod4-sp-rev-b` | Lindbergh, 2005 and 2006 | shooting |
| [The House of the Dead EX](#the-house-of-the-dead-4-4-special-and-ex) | `hod-ex` | Lindbergh, 2008 | shooting |
| [Let's Go Jungle!, Special](#lets-go-jungle) | `lgj`, `lgj-rev-a`, `lgj-sp` | Lindbergh, 2006 and 2007 | shooting |
| [Ghost Squad Evolution](#ghost-squad-evolution) | `gsevo` | Lindbergh, 2007 | shooting |
| [Rambo](#rambo) | `rambo`, `rambo-cn` | Lindbergh, 2008 | shooting |
| [Primeval Hunt](#primeval-hunt) | `ph` | Lindbergh, 2008 | shooting |
| [Too Spicy](#too-spicy) | `2spicy` | Lindbergh, 2007 | shooting |
| [Virtua Fighter 5](#virtua-fighter-5) | `vf5`, `vf5-rev-a`, `-b`, `-e`, `vf5-exp`, `vf5-r`, `vf5-r-rev-d`, `-g`, `vf5-fs-rev-a`, `-b`, `vf5-fs-rev-b-6000` | Lindbergh, 2005 to 2010 | fighting |
| [Virtua Tennis 3](#virtua-tennis-3) | `vt3`, `vt3-rev-a`, `-b`, `-c` | Lindbergh, 2006 | sport |
| [MJ4, Answer x Answer](#mj4-and-answer-x-answer) | `mj4-rev-g`, `mj4-evo`, `axa`, `axalive` | Lindbergh | mahjong and quiz |
| [Segaboot and the Server Boxes](#segaboot-and-the-server-boxes) | `segaboot-24`, `segaboot-24-sym`, `id4-rev-d-serverbox`, `id5-jap-serverbox` | Lindbergh | system programs |

## Keys common to the driving games

The game's kind chooses the section: `[Driving]` for all the games of the first table. Defaults of a new
`controls.ini` (`--create controls`), keyboard first; a gamepad and a joystick have theirs too.

| controls.ini key | Default keyboard | Use |
|---|---|---|
| `P1_Steer`, or `P1_Steer_Left` / `P1_Steer_Right` | left and right arrows | wheel or handlebar |
| `P1_Gas`, or `P1_Gas_Digital` | up arrow | accelerator |
| `P1_Brake`, or `P1_Brake_Digital` | down arrow | brake |
| `GearUp`, `GearDown` | A, Z | gears |
| `ViewChange` | V | view |
| `Boost`, `BoostRight` | Q, W | nitro and other game buttons |
| `MusicChange` | M | music and other game buttons |
| `Up`, `Down`, `Left`, `Right` | I, K, J, L | panel or test menu buttons |
| `CardInsert` | F7 | player's card in, then out |
| `Keypad0` to `Keypad9`, `KeypadStar`, `KeypadHash` | numeric keypad | Cruis'n Blast's PIN pad |
| `P1_Start`, `P1_Coin`, `P1_Service` | 1, 5, S | in `[Common]` |
| `P2_Coin` | 6 | second coin slot |
| `Test`, `ExitGame` | T, Esc | in `[Common]` |

- Names are the keyboard's positions (scancodes): on an AZERTY keyboard, Q, A, Z and W are elsewhere.
- A joystick's pedals are read by default as BackForceFeeder's vJoy device gives them: accelerator on Y-, brake on
  Z-. Other wheels need their pedals mapped on the Controls page (Tab).
- Some games, OutRun 2 among them, need a small `Steer_DeadZone`.
- **Test** on a Lindbergh game: the game restarts in its test program, as on a cabinet; leaving the menu starts the
  game again. On Dead Heat, Maximum Heat 3D, Dead Heat Riders and Nirin the switch stays on until Test is pressed
  again.

### Options common to several games

| Option | Values (default) | Games | What it does |
|---|---|---|---|
| `FFB_GAIN` | 0 to 400 % (0, Auto) | every driving game but Harley-Davidson and Nirin | This game's force, on top of `FFB_STRENGTH`. Auto makes up for the gain the game asks of its servo board, as a cabinet's strong motor would: a game asking 50 % gets 200 %. The game's own force cap still applies. Applied at once. |
| `FFB_SPRING_GAIN` | 0 to 400 % (`[ForceFeedback]`'s) | the Sega and Kickback boards' | This game's spring: its stiffness and its most force, the shocks left as they are. |
| `FFB_CONSTANT_GAIN` | 0 to 400 % (`[ForceFeedback]`'s) | as `FFB_GAIN` | This game's torque, with the shocks most games send as one. |
| `FFB_DAMPER_GAIN` | 0 to 400 % (`[ForceFeedback]`'s) | as `FFB_SPRING_GAIN` | This game's damper. |
| `FFB_SINE_GAIN` | 0 to 400 % (`[ForceFeedback]`'s) | the Sega and Gaelco boards' | This game's vibration. |
| `LINK` | `OFF`, `AUTO` (`OFF`) | said in each sheet | `AUTO`: the cabinets that start the game find each other on the network (UDP 50766), the first started is cabinet 1, and the game's link settings follow, whatever its test menu says. `OFF`: the test menu and `[Network]` decide. |
| `LINK_WAIT` | 500 to 30000 ms (10000) | as `LINK` | With `LINK = AUTO`: the cabinets started within this time of the first one play together. |
| `CARD_READER` | `EMULATED`, `PCSC`, `PN532`, `SEGA`, `PICO` (`EMULATED`) | Initial D 4 and 5, R-Tuned, Maximum Tune 3 and 3DX+, Virtua Fighter 5, Virtua Tennis 3 | A real card reader of the PC instead of the card key: the card held to it picks the player's card. Its port is `CARD_READER_DEVICE` (in the file only). Contributed by Legired; no real reader was tried by this fork. |

`LINK = AUTO` was contributed by Legired and tried by its author with copies of the games on one PC. The links
proven on cabinets used the `[Network]` keys.

The Lindbergh games also have a **Boards** part on the same page: the JVS I/O board, the drive board of the driving
games but Harley-Davidson (`/dev/ttyS0`) and OutRun 2's motion board (`/dev/ttyS1`) are emulated, or passed to a real
board on a COM port.

## Sega Lindbergh: driving games

Controls: the JVS I/O board (Sega 837-14572) is emulated. Force feedback: the Sega servo board (RS422) is
emulated, its replies included, for a wheel with force effects or vJoy; a gamepad only rumbles.

### OutRun 2 SP SDX (`outrun2`, `outrun2-rev-a`)

Lindbergh Yellow, 2006, DVP-0015 and DVP-0015A, `Jennifer` (CRC-32 `821C3404`; Rev A `B2CE9B23`), 800x480. It
plays, alone and linked. The test menu is another program, `JenTest`: the loader starts it only when the game's
program is named exactly `Jennifer`. At 640x480 the game takes its Chihiro layout.

**Own options**: `FFB_GAIN`; `LINK` and `LINK_WAIT` (Rev A only); and:

| Option | Values (default) | What it does |
|---|---|---|
| `SKIP_OUTRUN_CABINET_CHECK` | `true` / `false` (`false`) | For a cabinet without a drive board: skips the drive board and tower checks, the wheel then without force feedback. Ignored while the drive board is emulated, which passes them. |
| `WIDE_SCREEN` | `true` / `false` (`false`) | With a size wider than the game's 5:3 (16:9, 21:9), shows more of the race on the sides instead of stretching the picture; the gauges go to the edges. For 21:9, also set `ASPECT_RATIO = 21:9`. At the next start. |
| `SOUND_MUSIC`, `SOUND_EFFECTS`, `SOUND_VOICES`, `SOUND_CARS` | 0 to 200 % (100) | Rev A only. The volume of each group of sounds; 100 is the game's own mix. Applied at once. |
| `FFB_PHYSICS` | `true` / `false` (`false`) | Rev A only. Force feedback worked out from the car by the loader, instead of the drive board's. Switched on and off at once. |
| `FFB_PHYSICS_STEERING`, `_DRIFT`, `_ROAD`, `_ENGINE`, `_IMPACTS`, `_MENU` | 0 to 200 % (100) | The strength of each part of `FFB_PHYSICS`. Applied at once. |

**Controls**:

| Game's control | controls.ini key | Type | What it does |
|---|---|---|---|
| Steering, accelerator, brake | `P1_Steer`, `P1_Gas`, `P1_Brake` | wheel axis, pedals | Drives. The test menu's INPUT TEST shows `00H` to `FFH` |
| Start | `P1_Start` | button | Starts, confirms |
| View change | `ViewChange` | button | View |
| Shift up, shift down | `GearUp`, `GearDown` | buttons | Gears |

The wheel and pedals are calibrated in the test menu, CALIBRATION SETTING.

**Force feedback**: Sega servoboard. The game sends mostly a spring, a damper and bumps (grass, gravel, shocks),
and torque only to centre the wheel. It asks for half the board's gain and caps the force at 38 %: the automatic
`FFB_GAIN` gives back the half, not the cap. According to a user, the spring exists only with the cabinet type DX or
SDX of the test menu; with STANDARD the wheel stays loose. DX is advised, as SDX also expects its motion board.

With `FFB_PHYSICS` (contributed by Endprodukt, who set it on a Fanatec wheel), the cabinet type no longer matters: the
wheel gets heavier with the speed, counter-steers in a drift, and plays the kerbs, the engine, the gears and the
impacts. `FFB_STRENGTH` and `FFB_INVERT` apply to it, not `FFB_GAIN` nor the effects' gains. The game also starts
about 12 seconds sooner.

**Link**: up to 4. Proven (16 December 2026).

- `[Network]`: `OR2_IPADDRESS` (this cabinet), `OR2_NETMASK`, `LINK_ID`, `LINK_CABINETS`. The cabinets' addresses
  must follow one another in LINK ID order.
- By hand: test menu, GAME ASSIGNMENTS: LINK ID, TOTAL MACHINE, the same GROUP everywhere.
- The game waits on "CHECKING NETWORK NOW" when TOTAL MACHINE is above the cabinets running (read in the game).
- When a cabinet leaves during the attract, the others start the game again by themselves and wait for it; the link
  resumes when it is back.

**Lamps and outputs**: checked by a user with the test menu's OUTPUT TEST.

| Lamp | Also named | What it is |
|---|---|---|
| `lamp0` | `LampStart` | Start, lit only during "PUSH START" |
| `lamp4` | `LampView1` | View change |
| `lamp2` | `LampDriverL`, `LampLeader` | Driver lamp L |
| `lamp5` | `LampDriverR`, `LampLeader` | Driver lamp R |

**Known limits**:

- `Jennifer_patched`, the program TeknoParrot changes, draws a quarter of the scene: use the original.
- The test menu's TAIL LAMP reaches none of the lamps.
- The motion board is not really emulated: the game's orders to the moving platform are dropped, without an answer.

### Hummer and Hummer Extreme (`hummer-sdlx`, `hummer`, `hummer-ext`, `hummer-ext-mdx`)

Lindbergh Yellow, 1280x768.

| Version | Short name | Year, DVP | Program, CRC-32 | Tested by this fork |
|---|---|---|---|---|
| Hummer SDLX | `hummer-sdlx` | 2008, DVP-0057 | `a.elf`, `653BC83B` | no |
| Hummer | `hummer` | 2008, DVP-0057B | `a.elf`, `04D88552` | no |
| Hummer Extreme | `hummer-ext` | 2009, DVP-0079 | `hummer_Master.elf`, `05647A8E` | yes: it plays, alone and linked |
| Hummer Extreme MDX | `hummer-ext-mdx` | 2009, DVP-0083 | `hummer_Master.elf`, `4442EA15` | no |

**Own options**: `FFB_GAIN`; `LINK` and `LINK_WAIT` (Hummer Extreme only); and:

| Option | Values (default) | What it does |
|---|---|---|
| `HUMMER_FLICKER_FIX` | `true` / `false` (`false`) | A shader patch for the flickering some graphics cards show. |
| `FFB_CENTRING_SPRING` | 0 to 400 % (100) | How strongly the servo board holds the wheel at the position the game asks. 100 is 3.5 times the game's own curve, as the cabinet feels; 0 is none. Applied at once. |
| `FFB_PHYSICS` | `true` / `false` (`false`) | Hummer Extreme (`hummer-ext`) only. Force feedback worked out from the car by the loader, instead of the drive board's. Switched on and off at once. |
| `FFB_PHYSICS_STEERING`, `_DRIFT`, `_ROAD`, `_ENGINE`, `_KERBS`, `_IMPACTS`, `_MENU` | 0 to 200 % (100) | Hummer Extreme only. The strength of each part of `FFB_PHYSICS`: `_ENGINE` is the boost too, `_KERBS` the road's waves and bumps. Applied at once. |

**Controls**:

| Game's control | controls.ini key | Type | What it does |
|---|---|---|---|
| Steering, accelerator, brake | `P1_Steer`, `P1_Gas`, `P1_Brake` | wheel axis, pedals | Drives |
| Start | `P1_Start` | button | Starts, confirms |
| View change | `ViewChange` | button | View |
| Boost | `Boost` | button | Boost. `GearDown` is the same input for this game |

**Force feedback**: Sega servoboard. Damper and vibration (up to 50 Hz), almost no torque. The game sets neither
gain nor cap: the board's 50 % applies, which the automatic `FFB_GAIN` makes up for.

With `FFB_PHYSICS` (Hummer Extreme), the loader's effects take the board's place in the races and the menus; the test
menu keeps the board's. `FFB_STRENGTH` and `FFB_INVERT` apply to them, not `FFB_GAIN`, the effects' gains nor
`FFB_CENTRING_SPRING`.

**Link**: up to 4 (Hummer Extreme). Proven (16 December 2026).

- `[Network]`: `IP_CAB1` to `IP_CAB4`, the same list on every cabinet, unused ones on free addresses; `LINK_ID`,
  `LINK_CABINETS`.
- The other versions are given the `IP_CAB` addresses too, but their link was not tried, and `LINK_ID` is not
  written for them.

**Lamps and outputs**: `LampStart` (`lamp0`), `LampHead` (`lamp1`), `LampBoost` (`lamp3`), `LampView1` (`lamp4`): Hummer
Extreme, seen on a cabinet's test menu. `LampDriverL` (`lamp2`), `LampDriverR` (`lamp5`) and `LampLeader` (either):
read in the game. The other versions are assumed to have the same.

**Known limits**:

- Loading can take about a minute.
- A user reported that Hummer Extreme MDX does not start; the cause was not found.

### SEGA Race TV (`srtv`)

Lindbergh Yellow, 2008, DVP-0044, `drive.elf` (CRC-32 `F99E5635`), 640x480. It plays: whole games, alone and
linked.

**Own options**, with `FFB_GAIN`, `LINK` and `LINK_WAIT`:

| Option | Values (default) | What it does |
|---|---|---|
| `FFB_PHYSICS` | `true` / `false` (`false`) | Force feedback worked out from the car by the loader, on top of the drive board's. Switched on and off at once. |
| `FFB_PHYSICS_STEERING`, `_DRIFT`, `_ROAD`, `_ENGINE`, `_KERBS`, `_IMPACTS` | 0 to 200 % (100) | The strength of each part of `FFB_PHYSICS`. Applied at once. |

**Picture**: `[Display] ASPECT_RATIO` `16:9` or `21:9`, with an internal resolution of that shape, draws the race wider
with the HUD in the corners; the menus and the screens between the races stay 4:3 with black bars.

**Controls**:

| Game's control | controls.ini key | Type | What it does |
|---|---|---|---|
| Steering | `P1_Steer` | wheel axis | Steers; chooses in the menus |
| Accelerator | `P1_Gas` | pedal | Accelerates; confirms in the menus |
| Brake | `P1_Brake` | pedal | Brakes |
| Start | `P1_Start` | button | Starts |
| View change | `ViewChange` | button | View |
| Other buttons | `Boost`, `GearUp`, `GearDown` | buttons | Player 2's button 1, up and down on the board |

**Force feedback**: Sega servoboard. Torque, up to about 40 % of full scale seen in a race, and a damper.

**Link**: up to 4, one MAIN and three SUB. Proven (3 November 2026); a later attempt, with -21, showed the link but
did not reach a shared race.

- `[Network]`: `SRTV_IPADDRESS` (this cabinet), `LINK_ID` (1 is the MAIN, exactly one).
- By hand: test menu, CABINET ID 1 (MAIN), 2 (SUB)...
- To race together: Start, then MULTI-PLAYER (wheel to the left) and the accelerator; the others have 10 seconds to
  press Start on "JOIN NOW!".

**Lamps and outputs**: `LampStart` (`lamp0`), `LampBoost` (`lamp3`), `LampView1` (`lamp4`), `LampBlue1` (`lamp6`),
`LampRed1` (`lamp7`), `LampBlue2` (`lamp8`), `LampRed2` (`lamp9`).

**Known limits**: white roads and cars on an Intel HD 4600 were corrected in -19 and the correction confirmed on that
card. AMD was not tried.

### R-Tuned: Ultimate Street Racing (`r-tuned`)

Lindbergh Yellow, 2008, DVP-0060, `dsr` (CRC-32 `089D6051`), 640x480. It plays: whole races, alone and linked.

**Own options**: `FFB_GAIN`, `LINK`, `LINK_WAIT`, `CARD_READER` and:

| Option | Values (default) | What it does |
|---|---|---|
| `EMULATE_HW210_CARDREADER` | `true` / `false` (`true`) | Emulates the HW210 IC card reader; the cards are `CARDFILE_01` and `CARDFILE_02` of `[Cards]`. |

**Controls**:

| Game's control | controls.ini key | Type | What it does |
|---|---|---|---|
| Steering, accelerator, brake | `P1_Steer`, `P1_Gas`, `P1_Brake` | wheel axis, pedals | Drives; one press of the accelerator per menu screen |
| Start | `P1_Start` | button | Starts |
| View change | `ViewChange` | button | View |
| Boost left, boost right | `Boost`, `BoostRight` | buttons | Boost |
| Gears | `GearUp`, `GearDown` | buttons | Gears |
| Card | `CardInsert` | button | Puts the card in, then takes it out |

**Force feedback**: Sega servoboard: damper, torque and centring.

**Link**: up to 4, UDP 10600. Proven (1 November 2026); not confirmed again with -21.

- `[Network]`: `IP_CAB1` to `IP_CAB4`, `LINK_ID`, `LINK_CABINETS`. Keep `LINK_CABINETS` equal to the cabinets
  running: more would most likely make the game wait forever.
- By hand: test menu, LINK SETTING.

**Lamps and outputs**: `LampStart` (`lamp0`), `LampView1` (`lamp4`), and in red, green and blue: `LampBoostRed`,
`LampBoostGreen`, `LampBoostBlue` (`lamp3`, `1`, `2`), `LampSideRed`... (`lamp10`, `11`, `12`), `LampSpeakerRed`...
(`lamp6`, `7`, `8`).

### Initial D Arcade Stage 4 Export (`id4-exp-rev-b`, `-c`, `-d`)

Lindbergh Yellow, 2007, DVP-0030B, C and D, `id4.elf` (CRC-32 `C345E213`, `98E6A516`, `F67365C9`), 1360x768. Rev D
plays, alone and linked, also with the French texts of a translated copy. Rev B and C were not tested.

**Own options**: `FFB_GAIN`, `LINK`, `LINK_WAIT`, `CARD_READER` and:

| Option | Values (default) | What it does |
|---|---|---|
| `EMULATE_ID_CARDREADER` | `true` / `false` (`true`) | Emulates the license card reader, the cards kept in files (`InidCrd000.crd`...). |
| `ID_STEERING_REDUCTION_PERCENTAGE` | 0 to 100 % (0) | Part of the wheel's travel used: a smaller turn of the wheel for a full turn in the game. 0: the whole travel. Applied at once. |

In `[Cards]`: `ID_CARDFILE_AUTOLOAD` (`true`) presents the card by itself when the game asks for it, otherwise
`CardInsert` does; `ID_CARDFOLDER` is the cards' folder; `ARCSERVER` and `AIME_ACCESS_CODE` keep the card on an
ArcServer (contributed by Legired, not tried by this fork).

**Controls**:

| Game's control | controls.ini key | Type | What it does |
|---|---|---|---|
| Steering, accelerator, brake | `P1_Steer`, `P1_Gas`, `P1_Brake` | wheel axis, pedals | Drives |
| Start | `P1_Start` | button | Starts, confirms in the menus |
| Menu up and down | `Up`, `Down` | buttons | Choose in the menus: they do not follow the wheel |
| View change | `ViewChange` | button | View |
| Shift up, shift down | `GearUp`, `GearDown` | buttons | Gears |
| Card | `CardInsert` | button | Puts the card in, then takes it out |

Two credits are enough for the game to open the license question by itself.

**Force feedback**: Sega servoboard, through the game's feedback board: torque, damper and vibration.

**Link**: 2 cabinets, as a pair; four cabinets make two pairs. Proven (3 November 2026); a later attempt, with -21,
stopped at the choice of the car.

- `[Network]`: `ID_IP_SEAT_1` and `ID_IP_SEAT_2`, the same on both; `LINK_ID` (1 and 2 are a pair, 3 and 4 another).
  `LINK_ID` is written for Rev D only: on Rev B and C, use `LINK = AUTO`, `ID_SEAT` or the test menu.
- By hand: test menu, GAME ASSIGNMENTS, SEAT NUMBER 1P and 2P. `ID_SEAT` (`S`, `1` or `2`) replaces that setting.
- To race together: at the choice of the mode, Down twice (In-store Battle), then Start, on both cabinets.

**Lamps and outputs**: `LampStart` (`lamp0`), `LampView1` (`lamp1`), `LampUp` (`lamp6`), `LampDown` (`lamp7`),
`LampLeft` (`lamp8`), `LampRight` (`lamp9`).

**Known limits**: the black spots that fly over the road are dead leaves, part of the game.

### Initial D Arcade Stage 4 (Japan) (`id4-rev-a`, `-b`, `-c`, `-d`, `-g`, `-z`)

Lindbergh Yellow, 2007 (Rev Z 2009), DVP-0019A to Z, `id4.elf` (Rev A `22905D60`, B `43582D48`, C `2D2A18C1`, D
`9BFD0D98`, G `9CF9BBCC`), 1360x768. Rev B plays: a race to the end of the time, with its player's card. The other
versions were not tested.

**Own options, controls, force feedback, lamps and outputs**: as [Stage 4
Export](#initial-d-arcade-stage-4-export-id4-exp-rev-b--c--d),
without `LINK` and `LINK_WAIT`.

**Link**: not working. The Japanese game pairs its seats through the shop's Server Box. The loader answers in its
place, but the game's network did not start with two copies on one PC; nothing was tried on cabinets.

### Initial D Arcade Stage 5 (`id5-exp`, `id5-exp-20`, `id5-exp-20a`, `id5-jap-rev-a`, `-c`, `-f`)

Lindbergh Yellow, 2009, `id5.elf`, 1360x768.

| Version | Short name | DVP | CRC-32 | Tested by this fork |
|---|---|---|---|---|
| Export | `id5-exp` | DVP-0075 | `F99A3CDB` | no |
| Export 2.0 | `id5-exp-20` | DVP-0084 | `8DF6BBF9` | yes: it plays, alone and linked |
| Export 2.0 Rev A | `id5-exp-20a` | DVP-0084A | `2AF8004E` | no |
| Japan Rev A, C, F | `id5-jap-rev-a`, `-c`, `-f` | DVP-0070A, C, F | `E4F202BB`, `400C09CD`, `2E6732A3` | no |

**Own options**: those of [Stage 4 Export](#initial-d-arcade-stage-4-export-id4-exp-rev-b--c--d) (`LINK` and
`LINK_WAIT`
for Export 2.0 and 2.0 Rev A only), and:

| Option | Values (default) | What it does |
|---|---|---|
| `ID5_CHINESE_LANGUAGE` | `true` / `false` (`false`) | The game in Chinese. Export 2.0 and 2.0 Rev A only. |

**Controls**: as Stage 4 Export, menus with `Up`, `Down` and `P1_Start`.

**Force feedback**: Sega servoboard, as Stage 4 Export. The test menu's FORCE FEEDBACK passes; its "CHECKING" takes
about 21 seconds.

**Link**: 2 cabinets, as a pair (Export 2.0 and 2.0 Rev A). Proven with Export 2.0 (3 November 2026); a later attempt,
with -21, stopped at the choice of the car.

- The same `[Network]` keys as Stage 4 Export; `LINK_ID` is written for Export 2.0 only, not for 2.0 Rev A. By hand:
  GAME ASSIGNMENTS, SERVER BOX, then SEAT NUMBER A1 and A2.
- To race together: at the choice of the mode, Down twice (店内対戦, in-store battle), then Start, on both.

**Lamps and outputs**: `LampStart` (`lamp0`), `LampView1` (`lamp1`), `LampUp` (`lamp6`), `LampDown` (`lamp7`),
`LampLeft` (`lamp8`), `LampRight` (`lamp9`).

### Harley-Davidson: King of the Road (`harley`)

Lindbergh Red, 2009, DVP-5007, `chopperM.elf` (CRC-32 `75B48E22`), 1360x768. Upstream: not tested by this fork.

**Own options**:

| Option | Values (default) | What it does |
|---|---|---|
| `HARLEY_ANALOG_REMAP` | `true` / `false` (`false`) | Swaps the handlebar and throttle channels, for a real JVS board. |

**Controls**: `P1_Steer`, `P1_Gas`, `P1_Brake`, `P1_Start`, `GearUp`, `GearDown`, `ViewChange`, `MusicChange`.

**Force feedback**: none by default, the game's servo board is not emulated for it. **Link**: none on
Windows: only the Linux version puts `IP_CAB1` to `IP_CAB4` in place of the game's addresses. **Lamps and outputs**:
`RawLamps`.

## Namco

Controls: the N2 I/O board is emulated, its analogue pedals and coin counters included. The wheel and pedals use the
game's own calibration. Force feedback: the Kickback board is emulated, its spring, viscosity, torque and centre
played on the wheel.

The link of these games (Nirin apart) is Namco's: multicast 225.0.0.1 and TCP, port 50765. They need no address key:
the game's address is taken from the PC's network.

### Dead Heat (`deadheat`)

Namco System ES1, 2011, "US DRIVE" rev. 6273, `a.elf`, 1360x768. It plays. A start alone waits about 60 seconds for
other cabinets.

**Own options**: `FFB_GAIN`, `LINK`, `LINK_WAIT` and, in the file only:

| Option | Values (default) | What it does |
|---|---|---|
| `CAMERA` | `AUTO`, `PICTURE`, `OFF` or a camera's exact name (`AUTO`) | The camera of the players' photos: the PC's first camera, always the still picture, or no camera. A camera that fails or stops is replaced by the still picture. |
| `CAMERA_PICTURE` | JPG or PNG file (empty: black) | The still picture. |

**Controls**:

| Game's control | controls.ini key | Type | What it does |
|---|---|---|---|
| Steering | `P1_Steer` | wheel axis | Steers; chooses in the menus |
| Accelerator | `P1_Gas` | pedal | Accelerates; starts and confirms in the menus |
| Brake | `P1_Brake` | pedal | Brakes |
| Nitro | `Boost` | button | Nitro |
| View change | `ViewChange` | button | View |
| Gear lever, four gears | `GearUp`, `GearDown` | buttons | Move the lever by one gear |
| Test menu | `Test`, `Up`, `Down`, `P1_Start`, `P1_Service` | buttons | Test stays on until pressed again; Start is Enter, Service is back. Up and Down for this game alone: `[Driving.deadheat]` (docs/Controls-Guide.md) |

**Force feedback**: Kickback board: spring, damper and torque.

**Link**: up to 4. Proven by earlier releases (tests of 31 October and 1 November 2026, relayed) and not confirmed
again with -21; three copies on one PC show "LINKED= 3".

- `[Network]`: `LINK_ID`, `LINK_CABINETS`.
- By hand: test menu, GAME OPTIONS: PCB ID, TOTAL MACHINES (the same everywhere), NET GROUP (the third number of the
  PCs' addresses: 1 for 192.168.1.x).

**Lamps and outputs**: `LampView1` (`lamp0`), `LampBoost` (`lamp1`, the nitro), `LampKeypad` (`lamp2`), `LampSeat`
(`lamp3`), `LampRingTop`, `LampRingCenter`, `LampRingBottom` (`lamp4` to `lamp6`).

**Known limits**: 52 to 57 frames per second in places on the test cabinets; some cars look darker on Intel graphics.

### Maximum Heat 3D (`maxheat3d`)

Namco System ES1, 2011, "US DRIVE" rev. 8807, `a.elf`, 1360x768. Dead Heat's engine. It plays.

**Own options**: those of [Dead Heat](#dead-heat-deadheat), and:

| Option | Values (default) | What it does |
|---|---|---|
| `STEREO_3D` | `true` / `false` (`false`) | For the cabinet's 3D monitor: each eye on every other line. Otherwise the game is drawn in 2D. |

**Controls, force feedback, lamps and outputs**: as Dead Heat, and the cabinet's 2D/3D button: `MusicChange`, its lamp
`Lamp3D` (`lamp7`). The button has no effect on the picture while `STEREO_3D` is `false`.

**Link**: up to 4, settings as Dead Heat; its NET GROUP can stay as it is. Proven (1 November 2026); not confirmed
again with -21.

**Known limits**: with one webcam of the test cabinets the picture stopped during the game: the still picture then
replaces it until the camera gives pictures again.

### Dead Heat Riders (`deadheatriders`)

Namco N2, 2013, "DH RIDERS" rev. 1247, `a.elf`, 1360x768. The motorbike successor of Dead Heat. It plays, without the
players' photos. A start takes about 70 seconds: 60 for other cabinets, 10 for the camera.

**Own options**: `FFB_GAIN`.

**Controls**:

| Game's control | controls.ini key | Type | What it does |
|---|---|---|---|
| Handlebar | `P1_Steer` | wheel axis | Steers; chooses in the menus |
| Throttle | `P1_Gas` | pedal | Accelerates |
| Brake | `P1_Brake` | pedal | Brakes; the game reads a contact, on past half the travel |
| Nitro | `Boost` | button | Nitro; confirms in the menus (DECIDE) |
| View change | `ViewChange` | button | View |
| Test menu | `Test`, `Up`, `Down`, `P1_Start`, `P1_Service` | buttons | As Dead Heat |

It has no gears.

**Force feedback**: Kickback board: spring, damper, and torque in bends.

**Link**: up to 4 (3 copies on one PC). Proven (16 December 2026).

- `[Network]`: `LINK_ID`. Its menu keeps the total at 4, so a smaller link waits about 60 seconds at the start.
- By hand: test menu, GAME OPTIONS, PCB ID. No `LINK = AUTO`.

**Free play**: test menu, COIN OPTIONS, FREE PLAY; kept in `save0` and `save1/testmode/coin.bin`.

**Lamps and outputs**: `LampView1` (`lamp0`), `LampBoost` (`lamp1`, the nitro), `lamp2` to `lamp7` without
names in the game.

**Known limits**: its camera is not emulated: no photos.

### Nirin (`nirin`)

Namco System ES1, 2009, NRN100, `exec/a.elf`, 1360x768. A motorbike race. It plays, alone and linked.

**Own options**: none.

**Controls**:

| Game's control | controls.ini key | Type | What it does |
|---|---|---|---|
| Handlebar | `P1_Steer` | wheel axis | Leans and steers; chooses in the menus |
| Throttle, brake | `P1_Gas`, `P1_Brake` | pedals | Accelerates, brakes |
| View change | `ViewChange` | button | View; confirms in the menus (OK) |
| Shift up, shift down | `GearUp`, `GearDown` | buttons | Gears |
| Test menu | `Test`, `Up`, `P1_Start`, `P1_Service` | buttons | Up is Select, Start is Enter |

**Force feedback**: none: the cabinet's handlebar has no motor.

**Link**: up to 4, UDP 10001. Proven (16 December 2026); four copies linked on one PC.

- `[Network]`: `IP_CAB1` to `IP_CAB4`, the same list on every cabinet; `LINK_ID`.
- By hand: test menu, PCB ID, and OPERATION TYPE MULTI on every linked cabinet. No `LINK = AUTO`.
- To race together: a cabinet that starts while another one races is asked "Challenge rivals?".

**Free play**: test menu, coin settings; kept in `save0` and `save1/testmode/testmode_coin.lua`, `FREE_PLAY`.

**Lamps and outputs**: `LampView1` (`lamp0`), `LampTailA`, `LampTailB` (`lamp1`, `lamp2`), `LampTailpipeWhite`,
`LampTailpipeBlue` (`lamp3`, `lamp4`, the game's muffler lamp).

**Known limits**:

- In a race, parts of the road and walls turn black or see-through for a few frames per lap, seen on NVIDIA and on
  a cabinet; the cause was not found.
- "BACKUP ERROR" shows once, at the very first start without saved data.
- A cabinet alone whose saved settings say MULTI shows "LINK ERROR, NETWORK TIMED OUT": set SINGLE in the test menu.
  The loader only chooses SINGLE when there are no saved settings yet and no `LINK_ID`.

### Wangan Midnight Maximum Tune 3 (`mt3`)

Namco N2, 2007, Export version, `main`, 640x480. It plays, alone and linked, with or without cards. Its sound was
checked on recordings (attract music, engine, race music).

**Own options**: `FFB_GAIN`, `LINK`, `LINK_WAIT`, `CARD_READER` and:

| Option | Values (default) | What it does |
|---|---|---|
| `NO_CARD_READER` | `true` / `false` (`true`) | Plays without the card reader, as with CARD R/W OFF in the test menu. Off, the test menu decides; with CARD R/W ON the card reader-printer is emulated, and the first start waits for the link check (about 5 minutes). |

With cards, `CardInsert` offers `CARDFILE_01` of `[Cards]` (`Card_01.crd`) to the reader. Without a card, "Purchase a
new card?" makes a new one, which the game writes and prints. Cards made for another cabinet or version are refused.
`ARCSERVER` and `AIME_ACCESS_CODE` keep the card on an ArcServer (contributed by Legired, not tried by this fork).

**Controls**:

| Game's control | controls.ini key | Type | What it does |
|---|---|---|---|
| Steering | `P1_Steer` | wheel axis | Steers; chooses in the menus |
| Accelerator | `P1_Gas` | pedal | Accelerates; confirms in the menus |
| Brake | `P1_Brake` | pedal | Brakes; cancels in the menus |
| Six-speed H shifter | `GearUp`, `GearDown` | buttons | Move it by one gear, from neutral to 6 |
| View change | `ViewChange` | button | View |
| Intrude change | `Boost` | button | Answers the other players' challenges |
| Card | `CardInsert` | button | Offers the card |

**Force feedback**: Kickback board: a spring that follows the speed, a damper, and torque in bends.

**Link**: up to 4. Proven (31 October 2026); with -21 the link was announced ("2 Cars in linked play") but no shared
race
was started.

- `[Network]`: `LINK_ID`, `LINK_CABINETS`. By hand: test menu, GAME OPTIONS: PCB ID, TOTAL MACHINE, GROUP ID.
- The PC's address is taken from the network card that leads to the Internet: it must be the cabinets' network.

**Free play**: `FreePlay = 1` in `tmp/data/testmode.lua` (3DX+: `tmp/data/etc/testmode.lua`, the same key).

**Lamps and outputs**: `LampView1` (`lamp0`), `LampIntrude` (`lamp1`).

### Wangan Midnight Maximum Tune 3DX+ (`mt3dx`)

Namco N2, 2008, Japanese version, `main`, 640x480. Maximum Tune 3's engine. It plays, with reservations: see its link
and its known limits.

**Own options, controls, force feedback, lamps and outputs**: as [Maximum Tune
3](#wangan-midnight-maximum-tune-3-mt3).

**Link**: up to 4, settings as Maximum Tune 3. A duel between two cabinets was raced on 31 October 2026; with -21 both
screens followed each other, the shared race was not confirmed. Three copies linked on one PC.

- To race together: the first player keeps "Accepting VS" on the challenge screen after the transmission; the other
  one,
  during the first one's race, answers YES to the offer to join.
- With more cabinets set than present it checks for about 300 seconds at the start, then links those present.

**Known limits**: on Intel graphics the yellow and blue of the attract are swapped.

## Gaelco

Controls: Gaelco's interface board is emulated. The games calibrate their controls by themselves at the start: the
loader sweeps each of them from end to end, as a technician would. Their sound board is emulated; Championship Tuning
Race's music was compared with its sample and is the same.

The three games were made for NVIDIA cards; their effects are translated for the other ones since -18. They were tried
on NVIDIA and Intel, not on AMD.

The link needs no address key. Where a game broadcasts, the loader sends it on the PC's network.

### Championship Tuning Race (`gaelcotuning`)

Gaelco PC, 2005, `car`, 720x540. It plays, alone and linked.

**Own options**: `FFB_GAIN`, `LINK`, `LINK_WAIT`.

**Controls**:

| Game's control | controls.ini key | Type | What it does |
|---|---|---|---|
| Steering, accelerator, brake | `P1_Steer`, `P1_Gas`, `P1_Brake` | wheel axis, pedals | Drives |
| Start | `P1_Start` | button | Starts, confirms |
| View change | `ViewChange` | button | View |
| Paddles | `GearUp`, `GearDown` | buttons | Gears, with the manual gearbox |
| Test menu | `Test` | button | Its Controls Test shows each control |
| Service credit | `P1_Service` | button | Credit |

**Force feedback**: motor outputs: the wheel's torque, back to the centre, and the shaker.

**Link**: up to 4. Proven (16 December 2026).

- `[Network]`: `LINK_ID`. By hand: test menu, Link, mode 1 to 4.

**Free play**: `switch.bin`, byte 80, behind the sum at 0x0C (byte 40: the credits to start). Test menu: the paddles move, the accelerator enters.

**Lamps and outputs**: `LampStart` (`lamp6`), `LampView1` (`lamp5`), `CoinMeter` (`lamp7`), read in the game; `lamp4`
is the sound's mute.

**Known limits**: the moving seat is not emulated. "Control de produccion", a factory screen of the test menu, closes
the game.

### Ring Riders (`ringriders`)

Gaelco PC, 2004, `gameport`, 640x480. A motorbike race. It plays, alone and linked. The game's folder must keep the
whole Linux disk image: it reads absolute paths.

**Own options**: `FFB_GAIN`.

**Controls**:

| Game's control | controls.ini key | Type | What it does |
|---|---|---|---|
| Handlebar | `P1_Steer` | wheel axis | Leans and steers |
| Throttle | `P1_Gas` | pedal | Accelerates; confirms in the menus |
| Brake | `P1_Brake` | pedal | Brakes; its contact closes past a quarter |
| View | `ViewChange` | button | View; goes up in the test menu |
| Start | `P1_Start` | button | Starts; goes down in the test menu |
| Volume up, volume down | `Up`, `Down` | buttons | Volume |
| Test menu | `P1_Service` (held about a second), `P1_Start`, `ViewChange` or `Left` | buttons | Opens it; down; up |

**Force feedback**: motor outputs: the handlebar's torque, back to the centre, and the shaker. In the wind zones the
game adds gusts, always to the right (up to 75 %).

**Link**: up to 4. Proven (16 December 2026). Nothing to set: the cabinets are numbered in the order of their
addresses. No `LINK = AUTO`.

**Free play**: `switch.bin`, byte 48 (byte 52: the language, 0 English, 1 Spanish). Start held half a second goes down.

**Lamps and outputs**: `LampStart` (`lamp8`), `LampView1` (`lamp13`), `LampBrake` (`lamp12`), `LampRing1` to `LampRing4`
(`lamp7` to `lamp4`), `CoinMeter` (`lamp10`), read in the game; `lamp15` is the sound's mute. The
platform's security (`lamp2`) is not sent.

**Known limits**: the moving platform is not emulated. 48 to 57 frames per second on an Intel HD 4600.

### Tokyo Cop (`tokyocop`)

Gaelco PC, 2003, `gameport`, 640x480. It plays, alone and linked.

**Own options**: `FFB_GAIN`, `LINK`, `LINK_WAIT`.

**Controls**:

| Game's control | controls.ini key | Type | What it does |
|---|---|---|---|
| Steering, accelerator | `P1_Steer`, `P1_Gas` | wheel axis, pedal | Drives |
| Brake | `P1_Brake` | pedal | Brakes; the game reads a contact, on past a quarter of the travel |
| Horn | `P1_Start` | button | Starts, confirms |
| Siren | `MusicChange` | button | Siren; goes down in the test menu |
| View change | `ViewChange` | button | View; goes up in the test menu |
| Test menu | `Test` (held about a second) | button | The horn enters |
| Service credit | `P1_Service` | button | Credit |

**Force feedback**: motor outputs: the wheel's torque, back to the centre.

**Link**: 2, a master and a slave. Proven (16 December 2026).

- `[Network]`: `LINK_ID` (1 master, 2 slave). The master's address, for the slave, is in the test menu, Link settings.

**Free play**: `switch.bin`, byte 40, behind the sum at 0x0C (the bytes from 16 on, each one signed).

**Lamps and outputs**: `LampStart` (`lamp8`, the siren button's), `LampCabinet1` (`lamp13`), `LampCabinet2` (`lamp12`),
`CoinMeter` (`lamp10`), read in the game.

**Known limits**: the moving seat is not emulated, and the loader keeps the motion system off: the game stopped on
"MOTION SYSTEM ERROR!" otherwise (before -17).

## Raw Thrills

### Cruis'n Blast (`cruisnblast`)

Raw Thrills PC, 2017, version 1.25, `game` (CRC-32 `B919DBD6`), 1360x768. It plays, alone and linked. The loader takes
the decrypted program only: the original one, under its HASP envelope, is not recognized, and version 2.31 is not
supported. First ported from aderumier's fork of Linux Loader.

Any internal resolution works (`[Display] WIDTH` and `HEIGHT`), and `ASPECT_RATIO = 21:9` with a size wider than 16:9,
such as 3440x1440, shows more of the race on the sides (contributed by Endprodukt).

**Own options**: `FFB_GAIN`, `LINK`, `LINK_WAIT`.

**Controls**:

| Game's control | controls.ini key | Type | What it does |
|---|---|---|---|
| Steering, accelerator | `P1_Steer`, `P1_Gas` | wheel axis, pedal | Drives; calibrated at the game's first start |
| Brake | `P1_Brake` | pedal | Brakes; a contact, on past half the travel |
| Start | `P1_Start` | button | Starts, confirms; also the boost in a race |
| View | `ViewChange` | button | View; back in the operator's menu |
| Tunes | `MusicChange` | button | Music; down in the operator's menu |
| Volume up, volume down | `Up`, `Down` | buttons | Volume; up and down in the operator's menu |
| PIN pad | `Keypad0` to `Keypad9`, `KeypadStar`, `KeypadHash` | buttons | The players' accounts |
| Coins | `P1_Coin`, `P2_Coin` | buttons | The two coin slots |
| Operator's menu | `Test`, held 1.5 seconds | button | Opens it; Test chooses, `P1_Service` goes back |

**Force feedback**: the game's motor torque, with its effects (bumps, crashes, off road) in a race; in the menus, a
quarter of the centring the game asks for. None in the attract mode and the operator's menus, where the game turns
its motor off.

**Link**: up to 8. Proven (16 December 2026); a race of three players with three copies on one PC.

- `[Network]`: `LINK_ID` (the machine ID), `LINK_CABINETS` (more than 1 turns its Network on).
- By hand: operator's menu, Network: On, and a different Machine ID on each cabinet.
- Firewall: UDP 46500 and 46516 to 46547, or the loader's program. The PC's address is taken from the network card
  that
  leads to the Internet.

**Free play**: operator's menu, Pricing, Freeplay On; kept in `pmuser/adj/save/playerCost/freeplay.0.txt` to `.2.txt`.

**Lamps and outputs**: by name alone, those of the Deluxe cabinet the loader emulates: `LampStart`, `LampView1`,
`LampTunes`, `LampLeader`, `LampMarquee`, `LampCamera`, `LampTailpipe`, `LampWheel1` to `LampWheel3`,
`LampMoldingRed`, `LampMoldingGreenOrange`, `LampMoldingBlueYellow`, `LampTailLight`, `LampPuckOuter`,
`LampPuckInner`. Each one is on from half its brightness, which goes under `brightStart`..., 0 to 255.

**Known limits**:

- 30 to 40 frames per second in a race on an Intel HD 4600.
- The race's photo shows a test pattern: the camera is not emulated.
- In 21:9 the menus stay 16:9 and the attract movies are stretched.
- The picture is white with `ASPECT_RATIO = 4:3_CROP` and `CROP_BARREL` together.

## Sega Lindbergh: other games

All *upstream*: their state is the one given by upstream Linux Loader, in
[docs/guide-windows.md](docs/guide-windows.md) for most. MJ4 and Answer x Answer are not in that Windows table, and
Segaboot and the Server Boxes are only marked as working in the loader's own list of games. This fork did not play
them; changes made for the driving games may have
touched them. They have no wheel force feedback. Coins, Start, Service and Test are those of `[Common]`, with
`P2_Start` (2) and `P2_Coin` (6).

### After Burner Climax

`abc` (DVP-0009), `abc-rev-a`, `abc-rev-b`, `abc-sdx` (DVP-0018), `abc-sdx-rev-a`, `abc-se` (DVP-0031),
`abc-se-rev-a`.
Lindbergh Yellow, 2006, `abc`, 640x480.

**Controls** (`[Flying]`): `Flying_X`, `Flying_Y` (or `Flying_Left`, `_Right`, `_Up`, `_Down`: the arrows) the stick;
`Throttle` (or `Throttle_Accelerate` A, `Throttle_Slowdown` Z); `GunTrigger` (Q), `MissileTrigger` (W), `ClimaxSwitch`
(E). **Own options**: none.

### The House of the Dead 4, 4 Special and EX

| Version | Short name | DVP, year | Program | Resolution |
|---|---|---|---|---|
| The House of the Dead 4 Rev A, B, C | `hod4-rev-a`, `-b`, `-c` | DVP-0003A, B, C, 2005 | `hod4M.elf` | 1280x768 |
| The House of the Dead 4 Special, Rev B | `hod4-sp`, `hod4-sp-rev-b` | DVP-0010, 0010B, 2006 | `hod4M.elf` | 1024x768 |
| The House of the Dead EX | `hod-ex` | DVP-0063, 2008 | `hodexRI.elf` | 1360x768 |

The test menu is a program of its own (`hod4testM.elf`, `hodextestR.elf`).

**Controls** (`[Shooting]`): `P1_GunX`, `P1_GunY` (mouse), `P1_Trigger` (left button, Q), `P1_Reload` (right button,
W),
`P1_GunButton` (middle button, E), `P1_ActionButton` (R); EX's pedals are `P1_PedalLeft` and `P1_PedalRight` (arrows).
Player 2 has the same keys with `P2_`, without defaults. The gun's shaking is tuned in `[Config]`
(`ShakeIncreaseRate`,
`ShakeDecayRate`). 4 Special's ride board is emulated. **Own options**: none.

### Let's Go Jungle!

`lgj` (DVP-0011), `lgj-rev-a` (DVP-0011A), 2006, `lgj_final`, 1360x768; `lgj-sp`, Special (DVP-0036), 2007,
`lgjsp_app`,
1024x768. Lindbergh Yellow.

**Own options**: `LGJ_RENDER_WITH_MESA` (`true` / `false`, default `true`): the shaders patched as for Mesa's drivers.

**Controls** (`[Shooting]`): `P1_GunX`, `P1_GunY`, `P1_Trigger`, and player 2's. Special's ride board is emulated.
Rev A
only offers its stereo sound option when it runs in export mode.

### Ghost Squad Evolution

`gsevo`, DVP-0029A, 2007, `vsg` (CRC-32 `9D414D18`), Lindbergh Red, 640x480.

**Own options**: `GSEVO_CROSSHAIR_ALWAYS_ON` and `GSEVO_CROSSHAIR_ALWAYS_OFF` (`true` / `false`, default `false`): the
crosshairs always shown, or always hidden.

**Controls** (`[Shooting]`): `P1_GunX`, `P1_GunY`, `P1_Trigger`, `P1_Reload`, `P1_GunButton`, `P1_ActionButton`, and
player 2's.

### Rambo

`rambo` (DVP-0069), `rambo-cn`, China (DVP-0078), 2008, `RAMBO_SBQLM.elf`, Lindbergh Red EX, 1280x768.

**Own options**: `RAMBO_GUNS_SWITCH` (`true` / `false`, default `false`): the cabinet's switch that changes how the
guns
are shown.

**Controls** (`[Shooting]`): `P1_GunX`, `P1_GunY`, `P1_Trigger`, `P1_Reload`, `P1_GunButton`, and player 2's.

### Primeval Hunt

`ph`, DVP-0048A, 2008, `main.exe` (CRC-32 `4143F6B4`), Lindbergh Red, 640x480 for each screen. The cabinet has a main
screen and a touch screen.

**Own options**:

| Option | Values (default) | What it does |
|---|---|---|
| `PRIMEVAL_HUNT_SCREEN_MODE` | 0 to 4 (2) | Where the touch screen goes: 0 no scaling, 1 no touch screen, 2 side by side, 3 on the right, 4 below. |
| `PRIMEVAL_HUNT_TEST_SCREEN_SINGLE` | `true` / `false` (`true`) | The test menu on the main screen alone. |

**Controls** (`[Shooting]`): `P1_GunX`, `P1_GunY`, `P1_Trigger`, `P1_Reload`, `P1_GunButton`, and player 2's.

### Too Spicy

`2spicy`, DVP-0027A, 2007, `apacheM.elf` (CRC-32 `FA0F6AB0`), Lindbergh Red, 1280x768. Test program:
`apachetestM.elf`.

**Controls** (`[Shooting]`): `P1_GunX`, `P1_GunY`, `P1_Trigger`, `P1_Reload`, `P1_PedalLeft`, `P1_PedalRight`.
**Own options**: none. **Link**: 2 cabinets, with `2SPICY_IP_CAB1` and `2SPICY_IP_CAB2` of `[Network]`; not tried by
this
fork.

### Virtua Fighter 5

| Version | Short names | DVP | Year |
|---|---|---|---|
| Virtua Fighter 5 | `vf5`, `vf5-rev-a`, `-b`, `-e` | DVP-0008, A, B, E | 2005 |
| Export | `vf5-exp` | DVP-0043 | 2005 |
| R | `vf5-r`, `vf5-r-rev-d`, `-g` | DVP-5004, D, G | 2008 |
| Final Showdown | `vf5-fs-rev-a`, `-b`, `vf5-fs-rev-b-6000` | DVP-5019A, DVP-5020 | 2010 |

Lindbergh Yellow, `vf5`, 1280x768.

**Own options**: `EMULATE_HW210_CARDREADER` (`true` / `false`, default `true`, but `false` for `vf5-exp`) for the IC
card
reader, `CARD_READER`.

**Controls** (`[Digital]`): `P1_Up`, `P1_Down`, `P1_Left`, `P1_Right` (arrows), `P1_Button1` (Q), `P1_Button2` (W),
`P1_Button3` (E), `P1_Card1Insert` (F7), `P2_Card2Insert` (F8), and player 2's.

### Virtua Tennis 3

`vt3` (DVP-0005), `vt3-rev-a`, `-b`, `-c`. Lindbergh Yellow, 2006, `vt3_Lindbergh`, 1360x768. Test program:
`vt3_testmode`.

**Own options and controls**: as Virtua Fighter 5.

### MJ4 and Answer x Answer

SEGA Network Taisen Mahjong MJ4 (`mj4-rev-g`, DVP-0049G, 2007), MJ4 Evolution (`mj4-evo`, DVP-0081, 2008), `mj4`;
Network Taisen Quiz Answer x Answer (`axa`, DVP-0025H) and Answer x Answer Live! (`axalive`, DVP-0087D),
`q2satl_lind`.
Lindbergh Yellow, 1024x768. The touch screen is emulated with the mouse.

**Own options**: `MJ4_ENABLED_ALL_THE_TIME` (`true` / `false`, default `false`): the game also runs at the hours its
servers refused.

**Controls** (`[Mahjong]`): `ButtonA` to `ButtonN`, `ButtonChi`, `ButtonPon`, `ButtonKan`, `ButtonReach`,
`ButtonAgari`,
`ButtonCancel` (F1 to F6), `CardInsert` (F7).

### Segaboot and the Server Boxes

`segaboot-24` and `segaboot-24-sym` are Segaboot 2.4, the Lindbergh's own start and test program.
`id4-rev-d-serverbox`
and `id5-jap-serverbox` are the shop server programs of the Japanese Initial D 4 and 5. They are recognized; this fork
does not use them.
