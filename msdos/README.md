BeatChess (SDL version) for MS-DOS
==================================

This is the SDL build of BeatChess (`../beatchess_sdl.cpp`), built for MS-DOS
as a 32-bit protected-mode (DPMI) program on SDL3, whose DOS port provides the
video (VESA), the Sound Blaster, the keyboard and the mouse.

It is separate from the Allegro 4 DOS build (`../Makefile.dos`,
`beatchess_dos.cpp`). Everything it needs is in this folder.


Running it
----------

    C:\BCHESS> BCHESS.EXE
    C:\BCHESS> BCHESS.EXE > LOG.TXT     keep the messages (video mode)

The DPMI host (CWSDPMI) is built into the EXE; under Windows 9x or with
HDPMI32 loaded, that one is used instead.

Requirements:

  * A Pentium or better (a 486DX may do, slowly; untested). In DOSBox,
    `cycles=max`.
  * 16 MB of RAM or more.
  * A VESA BIOS with a hicolor mode of 640x480 or more (UniVBE if the card
    has none). The game draws with SDL's software renderer, which needs
    15/16/24/32-bit colour, so plain VGA isn't enough.
  * A mouse driver (CuteMouse, MOUSE.COM, ...) to move pieces by mouse;
    without one, the keyboard shortcuts still work but pieces can't be moved.
  * Optional: Sound Blaster 16 (or compatible) with the BLASTER variable set,
    e.g. `SET BLASTER=A220 I7 D1 H5 T6`. Without it the game runs silently.


Video modes
-----------

By default the game uses 800x600 (16-bit if the card has it), otherwise
640x480. At 640x480 the side panel is cramped: the bottom buttons run off the
screen (their keys still work). To choose:

    SET BEATCHESS_VIDEO=800x600x16
    SET BEATCHESS_VIDEO=1024x768x16
    SET BEATCHESS_VIDEO=640x480x32

16-bit modes are the fastest (least to copy to the screen).


Playing
-------

The same as the SDL build elsewhere: click a piece, then a square. Keys:

    N  new game        U  undo           R  resign
    A  AI vs AI / Player vs AI           B  swap colour
    F  flip board      F7/F8  board colours
    M  sound on/off    E  engines        ?  help
    Q / Esc  quit

Engines
-------

As on Linux and Windows, either side can be played by the built-in
BeatChess AI or by GNU Chess, Stockfish or Crafty: press E, pick an engine
for White and for Black, and a time limit if you like. From the command
line:

    BCHESS.EXE --white-engine ENGINES\STOCKFSH.EXE --black-engine ENGINES\CRAFTY.EXE --time 300

The engines are DOS programs in ENGINES\ next to BCHESS.EXE (see
ENGINES.TXT). DOS runs one program at a time, so the game runs the engine
for each move: the screen holds still while it thinks (a second or two in
DOSBox; longer on slow machines with a time limit), then the move plays.
Engines need memory: 16 MB or more in all.

Differences from the Linux/Windows build:

  * Engines think one move at a time, with the game paused (above). Other
    DOS engines can be given with --white-engine/--black-engine (a path to
    the .EXE, no arguments); they are spoken to in the XBoard protocol.
  * Full screen only; the screen mode is fixed while the game runs.
  * Saved games use DOS 8.3 names: type at most 8 characters; `.SAV` is
    added.


Building
--------

The compiler is a DJGPP cross compiler on the PATH
(`i586-pc-msdosdjgpp-gcc`/`g++`; prebuilt ones:
https://github.com/andrewwutw/build-djgpp/releases) when there is one,
otherwise the `djfdyuruiry/djgpp` Docker image (pulled automatically). Force
either with `make DOCKER=1` / `make DOCKER=0`. Plus GNU make, and git with
network access once for Crafty (below).

    cd msdos
    make            # everything: SDL3 (build/libSDL3.a), the game (beatchess.exe,
                    # CWSDPMI inside), the engines (build/engines) and
                    # build/dist/BCHESS -- BCHESS.EXE + ENGINES\, ready to copy to DOS
    make run        # play build/dist/BCHESS in DOSBox
    make clean

The game looks for the engines in ENGINES\ next to it, then beside it, then
in BUILD\ENGINES\, so both build/dist/BCHESS\BCHESS.EXE and msdos\beatchess.exe
(run from this folder) find them.

Crafty's license allows using it but not passing its source on, so its
source isn't in this repository: `make` clones it from
https://github.com/MichaelB7/Crafty at a fixed commit into build/ and applies
`engines/crafty/crafty-dos.patch`. Set `CRAFTY_SRC=` to a checkout of that
commit to skip the download, or build without Crafty:
`make ENGINE_LIST="gnuchess stockfish"`.

`make msdos_original` makes a beatchess.exe that needs CWSDPMI.EXE (copied
next to it) or another DPMI host. `make DEPTH=n` sets the AI's deepest search
(default 4, as elsewhere).

What is here:

  * `SDL3/` -- the SDL3 source (https://libsdl.org) with its DOS port, as
    patched for DOS games by SDLPoP-DOS and others (changes are marked in
    the source). Two more for BeatChess, marked "BeatChess-DOS":
      - `src/timer/dos/SDL_systimer.c`: the clock is the PIT (`uclock()`),
        never going backwards; the CPU's time-stamp counter takes over only
        if the PIT clock stops (as under some hypervisors). DOSBox's emulated
        TSC speeds up and slows down with its `cycles=max` adjustment, which
        made the game's clocks and move timing jump.
      - `src/video/dos/SDL_dosevents.c`: mouse clicks are also read from the
        mouse driver's press/release counters, so a click that starts and
        ends between two polls isn't lost.
  * `sdl3-config/` -- SDL_build_config.h and SDL_revision.h, which SDL's CMake
    would generate; made once for DJGPP.
  * `cwsdpmi/` -- CWSDPMI r7 by Charles W. Sandmann (binaries, source and
    documentation), the DPMI host. CWSDSTUB.EXE is put in front of the game.
  * `compat/` -- first on the include path, so the game's own includes find:
      - `SDL2/SDL.h`: the SDL2 API BeatChess uses (events, renderer,
        textures, cursors, text input), mapped onto SDL3;
      - `SDL2/SDL_ttf.h`: text with stb_truetype (`stb_truetype.h`, public
        domain), glyphs cached per font;
      - `SDL2/SDL_mixer.h`: sound-effect chunks mixed on an SDL3 audio stream;
      - `pthread.h`: the AI thread on SDL3's DOS threads.
  * `dos_compat.c` -- the code behind `compat/`.
  * `dos_video.c` -- picks the VESA mode.
  * `xboard_dos.cpp` -- runs an engine for each move: writes the position
    and search limit to a command file, runs the engine on it (`spawnl`),
    reads the move back (UCI `bestmove`, XBoard `move`, SAN resolved), and
    charges the time to the engine's clock. The game's IRQ vectors and PIC
    masks are saved around each run, because the engine (a DJGPP program
    too) leaves them changed and the keyboard went dead.
    `../xboard.cpp` still provides the FEN and move parsing.
  * `engines/` -- GNU Chess 6.2.7's engine and Stockfish 11 (GPLv3), and the
    patch and header for Crafty; changes for DOS are marked "DOS (DJGPP)".
    See `engines/README.md`.
  * `dos_stubs.cpp` -- two Zenamp-only functions the DOS linker can't drop.

How it fits together:

  * SDL3's DOS threads are cooperative: a thread runs until it yields. The
    AI searches in its own thread as on other systems; the search calls
    `BEATCHESS_YIELD_POINT()` (beatchess.h; a no-op elsewhere), which hands
    the CPU back every ~12 ms, and the main loop yields once a frame, so the
    board, mouse and sound stay live while the AI thinks.
  * The software renderer's scaled, blended blits are slow, so each piece is
    scaled once per size (area-averaged, smoother than SDL's scaler) and
    then blitted 1:1.
  * `beatchess_sdl.cpp` has a few `#ifdef __DJGPP__` lines: SDL_main, the
    full-screen window, SDL3's key event layout, no window events, the
    per-frame yield, and finding the engines in ENGINES\. The rest of the
    game source is the same as the Linux and
    Windows SDL builds.
