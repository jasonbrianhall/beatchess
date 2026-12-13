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

Differences from the Linux/Windows build:

  * Only the built-in BeatChess AI: external engines (GNU Chess, Stockfish,
    Crafty) run as separate processes over pipes, which DOS doesn't have.
    The Engines screen lists them as not available.
  * Full screen only; the screen mode is fixed while the game runs.
  * Saved games use DOS 8.3 names: type at most 8 characters; `.SAV` is
    added.


Building
--------

The compiler is a DJGPP cross compiler on the PATH
(`i586-pc-msdosdjgpp-gcc`/`g++`; prebuilt ones:
https://github.com/andrewwutw/build-djgpp/releases) when there is one,
otherwise the `djfdyuruiry/djgpp` Docker image (pulled automatically). Force
either with `make DOCKER=1` / `make DOCKER=0`. Plus GNU make. Nothing else is
downloaded.

    cd msdos
    make            # SDL3 (into build/libSDL3.a), the game, beatchess.exe with CWSDPMI inside
    make run        # play it in DOSBox, this folder as C:
    make dist       # build/dist/BCHESS: the files to copy to a DOS machine
    make clean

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
  * `dos_stubs.cpp` -- the external-engine interface with no engines, and two
    Zenamp-only functions the DOS linker can't drop.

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
    full-screen window, SDL3's key event layout, no window events, and the
    per-frame yield. The rest of the game source is the same as the Linux and
    Windows SDL builds.
