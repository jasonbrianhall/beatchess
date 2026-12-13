Chess engines for BeatChess on MS-DOS
=====================================

BeatChess can play with, or against, three classic engines (press E in the
game). On DOS each one is its own program in ENGINES\ next to BCHESS.EXE,
which the game runs for every move: while an engine thinks, the screen holds
still.

    ENGINES\GNUCHESS.EXE   GNU Chess 6.2.7 (its engine, UCI)
    ENGINES\STOCKFSH.EXE   Stockfish 11 (UCI)
    ENGINES\CRAFTY.EXE     Crafty 25.6 (XBoard)

As on Linux and Windows, an engine searches to a fixed depth (4), or, with a
time limit set, plays to the clock. Each gets an 8 MB hash table. If an
engine can't run (missing, out of memory), BeatChess plays that move itself.

The engines are DOS (DJGPP) builds of the original sources with small
changes, marked "DOS (DJGPP)" in the source: they run on one thread, never
check for input while searching (their commands come from a file), use a
bigger stack, and have no Syzygy endgame tablebases (no mmap() on DOS).
GNU Chess is its engine alone; its 38 KB book is not in that engine's book
format, so it plays without one (as the Linux build does when no book is
found).


Licenses and sources
--------------------

GNU Chess -- Copyright (C) Free Software Foundation, Inc. Free software
under the GNU General Public License, version 3 or later (COPYING.TXT).
Source: https://www.gnu.org/software/chess/ ; the DOS build's source is in
BeatChess's msdos/engines/gnuchess folder.

Stockfish -- Copyright (C) T. Romstad, M. Costalba, J. Kiiski, G. Linscott
and the Stockfish authors. Free software under the GNU General Public
License, version 3 (COPYING.TXT). Source: https://github.com/official-stockfish/Stockfish
(tag sf_11); the DOS build's source is in BeatChess's msdos/engines/stockfish
folder.

Crafty -- Copyright (C) 1996-2020 Robert M. Hyatt, Ph.D. Crafty is not open
source: it is free to use, but its source may not be redistributed without
the author's permission, and it may not be entered in computer chess events
without permission. BeatChess therefore doesn't include Crafty's source: its
build downloads it from https://github.com/MichaelB7/Crafty (commit 5501aa2)
and applies msdos/engines/crafty/crafty-dos.patch. Whether you may pass a
built CRAFTY.EXE on to others is between you and Crafty's license (see the
header of main.c in its source).
