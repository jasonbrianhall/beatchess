/*
 * SDL2/SDL_ttf.h for the MS-DOS build of BeatChess.
 *
 * SDL_ttf (and FreeType under it) isn't built for DJGPP, so this is the small
 * part of its API that beatchess_sdl.cpp uses, implemented in dos_compat.c
 * with stb_truetype. Glyphs are rasterized once per font and cached, so
 * drawing text each frame costs only a copy.
 */
#ifndef BEATCHESS_SDL_TTF_COMPAT_H
#define BEATCHESS_SDL_TTF_COMPAT_H

#include <SDL2/SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TTF_Font TTF_Font;

int          TTF_Init(void);
void         TTF_Quit(void);
/* The stream must be a memory stream (SDL_RWFromMem) whose memory outlives
 * the font, as BeatChess's embedded font does. ptsize is pixels per em, as
 * SDL_ttf gives it at its default 72 DPI. */
TTF_Font*    TTF_OpenFontRW(SDL_IOStream* src, int freesrc, int ptsize);
void         TTF_CloseFont(TTF_Font* font);
int          TTF_SizeUTF8(TTF_Font* font, const char* text, int* w, int* h);
int          TTF_FontHeight(const TTF_Font* font);
SDL_Surface* TTF_RenderUTF8_Blended(TTF_Font* font, const char* text, SDL_Color fg);

#ifdef __cplusplus
}
#endif

#endif /* BEATCHESS_SDL_TTF_COMPAT_H */
