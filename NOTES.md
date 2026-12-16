# linuxloader, FFB Edition: development notes

How this fork is developed and built. What works, game by game, is in [GAMES.md](GAMES.md); how to use it, in
[README.md](README.md) and the guides of [docs](docs); what each release brings, in [RELEASE.txt](RELEASE.txt).
The detailed journal kept until 16/12/2026 is in this file's git history.

Work goes on the branch `dev/ffbedition`; `main` is not used for it.

## Principles

### Fix the cause

- Find why it fails before changing the code: the game's log, a debugger, the disassembly.
- Never hide a crash, an error box or a frozen game: correct the emulation instead.
- Say what is proven and what is only suspected. A fault that cannot be reproduced gets no blind fix.
- A patch of a game's code applies only to the known version, once the bytes in place are checked.

### Test

- Try every change in the game it is for, not only at compile time. When the game is missing, write a
  small program that makes the same calls.
- Build with MinGW, which makes the releases, and with MSVC, without new warnings. Both are 32-bit, as the
  games are.
- A change in shared code (display, controls, sound, files, network) is also tried on other games, of
  other platforms: Lindbergh, Namco, Gaelco, Cruis'n Blast.
- A change in the drawing is tried on NVIDIA and Intel, and on AMD when one is at hand: the games were made
  for NVIDIA cards, and the other drivers refuse or draw differently what NVIDIA's accepts.
- What depends on hardware (wheel, force feedback, graphics card, link) is confirmed on a real cabinet.
  A link is confirmed with two.
- Write down what was not tested.

### Compare A/B whenever possible

- Run the version before and the version after in the same conditions: same machine, same settings,
  same sequence of keys. The agent mode (`--agent`, `scripts/agent/llagent.py`) drives a game frame by frame.
- Change one thing at a time.
- Compare measurements: log lines, frames per second, captures, values sent to the wheel.
- Repeat the runs, and swap their order, when the fault does not happen every time.

### Support every screen, modern or CRT

- Modern screens: Full HD and above, 16:9 and the other wide formats.
- CRT screens in low 4:3 resolutions: 320x240, 512x384, 640x480.
- CRT super-resolutions, very wide modes that the screen shows in 4:3: 1024x384, 1280x240, 1920x240. The
  picture's shape comes from the screen's, not from the number of pixels.
- The game, the picker and the Tab menu must all stay whole and readable at each of these sizes.
- A change in the display is tried on at least one size of each kind.

### Document

- README.md and docs: the options and how to use them. GAMES.md: what works in each game. RELEASE.txt: what
  each release changes for the user. This file: the principles and the build.
- Comments in the code give the reason and the rule, not the story of the tests.
- A text shown to the user is written in English inside `tr()` or `N_()`, then translated in `lang/fr.po`.
- A commit message says what changes for the user and why.

### Have the code reviewed before each commit

- A separate session, which did not write the code, reads the whole diff. It is given the diff and the
  goal, not the author's conclusions.
- It looks for errors, regressions on other games, missing bounds checks and comments that are wrong.
- Each remark is fixed or answered, and the tests concerned are run again, before the commit.

## Build

### MinGW, for the releases

MSYS2 with its 32-bit packages (`scripts/windows/install-packages.sh`). From Git Bash, with MSYS2 in `C:\msys64`:

```
export PATH=/c/msys64/mingw32/bin:$PATH
cmake -S . -B build-mingw -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=C:/msys64/mingw32/bin/cc.exe -DCMAKE_CXX_COMPILER=C:/msys64/mingw32/bin/c++.exe
cmake --build build-mingw
```

### MSVC

Visual Studio 2022 or 2026 with the C++ workload and vcpkg (the one bundled with Visual Studio works). From a
Visual Studio Developer Prompt, without MinGW in `PATH`:

```
cmake --preset msvc-x86
cmake --build --preset msvc-x86-release
```

The program is in `build-msvc/Release`. Both builds need the libraries of `libs/win32/ll-deps` next to it. After a
source file is added, run the `cmake` configuration again, or the link fails. More, and the Linux build, in
[README.md](README.md), "Building & Running".

### Make a release

1. After a change of the interface's texts, `scripts/i18n/update-translations.sh`: no text may be left without a
   translation.
2. Add the release at the top of `RELEASE.txt`, in English: what is new, what was not tested. Its number follows
   the last one, whatever the day. Commit and push.
3. Make a detached `git worktree` of that commit. In it only, write in `src/loader/version.h` the upstream version
   merged (3.0.15) and `#define RELEASE_SUFFIX "-<n>"`. Never commit that change.
4. Build it there with MinGW, in a new folder, then turn the files of the build's `lang` folder to LF line endings.
5. Pack it, the libraries being taken from the previous release:
   `python -I scripts/windows/pack-release.py <previous>.zip <build folder> <new>.zip`. Its name:
   `linuxloader-v<upstream version>-ffbedition-<yyyymmdd>-<n>-njz3-win32.zip`.
6. Unpack it elsewhere and test that copy: `--version`, `--list-games` against the previous release, then games of
   each platform on NVIDIA and Intel.
7. Note the size of the zip and the SHA-256 of the zip and of the program, then remove the worktree.
8. To publish it on GitHub: an annotated tag `v<upstream version>-ffbedition-<n>` on the commit built, the zip and
   its notes; then download the zip again and compare its SHA-256.
