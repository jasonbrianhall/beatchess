/* dos_types.h -- force-included (-include) into the MS-DOS build of Crafty.

   DJGPP's <stdint.h> makes int32_t/uint32_t "long"; Linux and Windows make
   them "int". Both are 32 bits with the same calling convention, but Crafty
   mixes the two spellings (int x; ... extern int32_t x;), which C only
   accepts when they are the same type. So, here, they are. */
#ifndef CRAFTY_DOS_TYPES_H
#define CRAFTY_DOS_TYPES_H

#define int32_t  djgpp_long_int32_t
#define uint32_t djgpp_long_uint32_t
#include <stdint.h>
#undef int32_t
#undef uint32_t
typedef int int32_t;
typedef unsigned int uint32_t;

#endif
