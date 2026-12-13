/*
 * SDL2/SDL.h for the MS-DOS build of BeatChess -- the slice of the SDL2 API
 * that beatchess_sdl.cpp uses, on top of SDL3.
 *
 * SDL3 runs on MS-DOS (DJGPP, 32-bit DPMI: VESA/VGA video, Sound Blaster,
 * keyboard, mouse); SDL2 does not. msdos/Makefile puts compat/ first on the
 * include path, so the unchanged "#include <SDL2/SDL.h>" in the BeatChess
 * sources lands here and the SDL2 names map onto SDL3.
 *
 * Based on WarpNES's msdos/compat/SDL2/SDL.h (itself from SDLPoP-DOS), with
 * the renderer, mouse, text-input and RWops parts BeatChess needs added.
 *
 * Every SDL2 function that returned 0 on success returns an int 0 here too,
 * so "< 0 means error" / "!= 0 means error" checks keep working.
 */
#ifndef BEATCHESS_SDL2_COMPAT_H
#define BEATCHESS_SDL2_COMPAT_H

/* Our own SDL2 names below, not SDL3's "renamed" error markers. */
#define SDL_oldnames_h_
#include <SDL3/SDL.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---------------------------------------------------------------- basics */
#define SDL_TRUE  true
#define SDL_FALSE false
#define SDL_ENABLE  1
#define SDL_DISABLE 0
#define SDL_bool bool
#define SDL_INIT_TIMER 0
#define SDL_INIT_NOPARACHUTE 0
#define KMOD_SHIFT SDL_KMOD_SHIFT
#define KMOD_CTRL  SDL_KMOD_CTRL
#define KMOD_ALT   SDL_KMOD_ALT

static inline int SDL2_rc(bool ok) { return ok ? 0 : -1; }

/* No Sound Blaster (or no BLASTER variable) must not stop the game:
 * SDL3's SDL_Init fails as a whole if one subsystem does, so try again
 * without audio. */
static inline int SDL2_Init(SDL_InitFlags f) {
	if (SDL_Init(f)) return 0;
	if (f & SDL_INIT_AUDIO) {
		SDL_Log("Audio unavailable (%s); continuing without sound", SDL_GetError());
		return SDL2_rc(SDL_Init(f & ~SDL_INIT_AUDIO));
	}
	return -1;
}
#define SDL_Init(f)            SDL2_Init(f)
#define SDL_InitSubSystem(f)   SDL2_rc(SDL_InitSubSystem(f))

/* ---------------------------------------------------------------- events */
#define SDL_KEYDOWN                SDL_EVENT_KEY_DOWN
#define SDL_KEYUP                  SDL_EVENT_KEY_UP
#define SDL_QUIT                   SDL_EVENT_QUIT
#define SDL_TEXTINPUT              SDL_EVENT_TEXT_INPUT
#define SDL_MOUSEMOTION            SDL_EVENT_MOUSE_MOTION
#define SDL_MOUSEBUTTONDOWN        SDL_EVENT_MOUSE_BUTTON_DOWN
#define SDL_MOUSEBUTTONUP          SDL_EVENT_MOUSE_BUTTON_UP
#define SDL_MOUSEWHEEL             SDL_EVENT_MOUSE_WHEEL
/* SDL3 has one event type per window event, so SDL2's single SDL_WINDOWEVENT
 * (and its .window.event sub-type) has no equivalent. On DOS the "window" is
 * the whole screen and never resizes or closes, so the frontend leaves that
 * case out (#ifndef __DJGPP__). */
static inline int SDL2_PollEvent(SDL_Event* e) { return SDL_PollEvent(e) ? 1 : 0; }
#define SDL_PollEvent SDL2_PollEvent
#define SDL_GetKeyboardState(n)    ((const Uint8*)SDL_GetKeyboardState(n))

/* SDL2 keycodes for letters were lower case; SDL3's are upper case (the
 * values are the same, 'a'..'z'). */
#define SDLK_a SDLK_A
#define SDLK_b SDLK_B
#define SDLK_c SDLK_C
#define SDLK_d SDLK_D
#define SDLK_e SDLK_E
#define SDLK_f SDLK_F
#define SDLK_g SDLK_G
#define SDLK_h SDLK_H
#define SDLK_i SDLK_I
#define SDLK_j SDLK_J
#define SDLK_k SDLK_K
#define SDLK_l SDLK_L
#define SDLK_m SDLK_M
#define SDLK_n SDLK_N
#define SDLK_o SDLK_O
#define SDLK_p SDLK_P
#define SDLK_q SDLK_Q
#define SDLK_r SDLK_R
#define SDLK_s SDLK_S
#define SDLK_t SDLK_T
#define SDLK_u SDLK_U
#define SDLK_v SDLK_V
#define SDLK_w SDLK_W
#define SDLK_x SDLK_X
#define SDLK_y SDLK_Y
#define SDLK_z SDLK_Z

/* Text input is per window in SDL3; there is only one window on DOS. */
#define SDL_StartTextInput()  ((void)SDL_StartTextInput(SDL_GetKeyboardFocus()))
#define SDL_StopTextInput()   ((void)SDL_StopTextInput(SDL_GetKeyboardFocus()))

/* ---------------------------------------------------------------- mouse cursors */
#define SDL_FreeCursor SDL_DestroyCursor
#undef  SDL_SYSTEM_CURSOR_ARROW
#undef  SDL_SYSTEM_CURSOR_HAND
#define SDL_SYSTEM_CURSOR_ARROW SDL_SYSTEM_CURSOR_DEFAULT
#define SDL_SYSTEM_CURSOR_HAND  SDL_SYSTEM_CURSOR_POINTER

/* ---------------------------------------------------------------- surfaces / RWops */
#define SDL_FreeSurface SDL_DestroySurface
#define SDL_RWops       SDL_IOStream
#define SDL_RWFromMem(p, n) SDL_IOFromMem((p), (size_t)(n))

/* ---------------------------------------------------------------- window */
#define SDL_WINDOW_FULLSCREEN_DESKTOP SDL_WINDOW_FULLSCREEN
#define SDL_SetWindowFullscreen(w, f) SDL2_rc(SDL_SetWindowFullscreen(w, (f) != 0))
/* SDL2: (title, x, y, w, h, flags); SDL3: (title, w, h, flags) */
#define SDL_CreateWindow(t, x, y, w, h, f) SDL_CreateWindow((t), (w), (h), (SDL_WindowFlags)(f))

/* ---------------------------------------------------------------- renderer */
/* On DOS there is only SDL3's software renderer, drawing into the window
 * surface; SDL3's DOS framebuffer code puts it on the VESA screen. */
#define SDL_RENDERER_SOFTWARE      0
#define SDL_RENDERER_ACCELERATED   0
#define SDL_RENDERER_PRESENTVSYNC  0
#define SDL_RENDERER_TARGETTEXTURE 0
#define SDL_CreateRenderer(w, index, flags) SDL_CreateRenderer((w), NULL)

#define SDL_RenderSetLogicalSize(r, w, h) \
	SDL2_rc(SDL_SetRenderLogicalPresentation((r), (w), (h), SDL_LOGICAL_PRESENTATION_LETTERBOX))
#define SDL_SetRenderDrawColor(r, R, G, B, A) SDL2_rc(SDL_SetRenderDrawColor((r), (R), (G), (B), (A)))
#define SDL_SetRenderDrawBlendMode(r, m)      SDL2_rc(SDL_SetRenderDrawBlendMode((r), (m)))
#define SDL_SetTextureBlendMode(t, m)         SDL2_rc(SDL_SetTextureBlendMode((t), (m)))
#define SDL_RenderClear(r)                    SDL2_rc(SDL_RenderClear(r))

static inline SDL_FRect SDL2_frect(const SDL_Rect* r) {
	SDL_FRect f = { (float)r->x, (float)r->y, (float)r->w, (float)r->h };
	return f;
}
static inline int SDL2_RenderFillRect(SDL_Renderer* r, const SDL_Rect* rc) {
	if (!rc) return SDL2_rc(SDL_RenderFillRect(r, NULL));
	SDL_FRect f = SDL2_frect(rc);
	return SDL2_rc(SDL_RenderFillRect(r, &f));
}
static inline int SDL2_RenderDrawRect(SDL_Renderer* r, const SDL_Rect* rc) {
	if (!rc) return SDL2_rc(SDL_RenderRect(r, NULL));
	SDL_FRect f = SDL2_frect(rc);
	return SDL2_rc(SDL_RenderRect(r, &f));
}
#define SDL_RenderFillRect  SDL2_RenderFillRect
#define SDL_RenderDrawRect  SDL2_RenderDrawRect
#define SDL_RenderDrawLine(r, x1, y1, x2, y2) \
	SDL2_rc(SDL_RenderLine((r), (float)(x1), (float)(y1), (float)(x2), (float)(y2)))
#define SDL_RenderDrawPoint(r, x, y) SDL2_rc(SDL_RenderPoint((r), (float)(x), (float)(y)))

/* Textures go through dos_compat.c: it keeps the pixels of static textures
 * so a texture drawn at another size is scaled once (smoothly) and then
 * blitted 1:1 -- the software renderer's scaled, blended blit per frame is
 * far too slow for a 486/Pentium. */
SDL_Texture* SDL2_CreateTexture(SDL_Renderer* r, SDL_PixelFormat fmt, int access, int w, int h);
int  SDL2_UpdateTexture(SDL_Texture* t, const SDL_Rect* rect, const void* pixels, int pitch);
void SDL2_DestroyTexture(SDL_Texture* t);
int  SDL2_RenderCopy(SDL_Renderer* r, SDL_Texture* t, const SDL_Rect* src, const SDL_Rect* dst);
#define SDL_CreateTexture  SDL2_CreateTexture
#define SDL_UpdateTexture  SDL2_UpdateTexture
#define SDL_DestroyTexture SDL2_DestroyTexture
#define SDL_RenderCopy     SDL2_RenderCopy

/* ---------------------------------------------------------------- DOS helpers (dos_video.c, dos_compat.c) */
/* Sets the VESA mode (BEATCHESS_VIDEO=WxHxBPP picks one) and returns the
 * full-screen window. */
SDL_Window* dos_create_window(const char* title);
/* Called once per frame: lets the AI thread run (SDL3's DOS threads are
 * cooperative). */
void dos_frame_yield(void);

#ifdef __cplusplus
}
#endif

#endif /* BEATCHESS_SDL2_COMPAT_H */
