/* dos_main.cpp -- GNU Chess engine for MS-DOS (DJGPP).

   GNU Chess 6 runs its engine (engine/, Fruit-based, UCI) in a thread behind
   a frontend and an adapter that talk over pipes. DOS has neither threads
   nor pipes, so this build is the engine alone, speaking UCI on
   stdin/stdout: the same as "gnuchess --uci". BeatChess drives it with a
   file of commands per move.

   Copyright (C) 2001-2020 Free Software Foundation, Inc. -- GPLv3 or later
   (see COPYING). */

#include "components.h"

/* The engine reads pipefd_a2e[0] and writes pipefd_e2a[1]: stdin, stdout. */
int pipefd_a2e[2] = { 0, 0 };
int pipefd_e2a[2] = { 1, 1 };

/* The search recurses deeply; DJGPP's default stack is 256 KB. */
unsigned _stklen = 4 * 1024 * 1024;

namespace engine { int main_engine(int argc, char* argv[]); }

int main(int argc, char* argv[])
{
   return engine::main_engine(argc, argv);
}
