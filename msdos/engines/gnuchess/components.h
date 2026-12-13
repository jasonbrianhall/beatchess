/* components.h for the MS-DOS (DJGPP) build: just the engine's two pipe
   descriptors (stdin/stdout here, see dos_main.cpp). The full GNU Chess
   version also declares the frontend/adapter threads. */
#ifndef COMPONENTS_H
#define COMPONENTS_H

extern int pipefd_a2e[2];
extern int pipefd_e2a[2];

#endif /* COMPONENTS_H */
