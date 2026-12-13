/*
 * dos_video.c -- picks the VESA mode for the MS-DOS build of BeatChess and
 * opens the full-screen window the SDL software renderer draws into.
 *
 * The software renderer needs a hicolor mode (15, 16, 24 or 32 bits), so
 * VGA's 256-colour modes are left out. Default: 800x600 if the card has it,
 * otherwise 640x480 (the layout scales to either), 16-bit preferred (least
 * to copy to the screen). Override with e.g.
 *
 *     SET BEATCHESS_VIDEO=640x480x16
 *     SET BEATCHESS_VIDEO=1024x768x32
 */
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>

static int bpp_rank(SDL_PixelFormat f)
{
	switch (SDL_BITSPERPIXEL(f)) {
		case 16: return 4;
		case 15: return 3;
		case 32: return 2;
		case 24: return 1;
		default: return 0;
	}
}

static int pick_mode(SDL_DisplayMode* out)
{
	int count = 0;
	SDL_DisplayMode** modes = SDL_GetFullscreenDisplayModes(SDL_GetPrimaryDisplay(), &count);
	if (!modes || count == 0) { SDL_free(modes); return 0; }

	int want_w = 0, want_h = 0, want_bpp = 0;
	const char* env = getenv("BEATCHESS_VIDEO");
	if (env && *env) sscanf(env, "%dx%dx%d", &want_w, &want_h, &want_bpp);

	const SDL_DisplayMode* best = NULL;
	long best_score = -1;
	for (int i = 0; i < count; i++) {
		const SDL_DisplayMode* m = modes[i];
		if (SDL_ISPIXELFORMAT_INDEXED(m->format) || SDL_BITSPERPIXEL(m->format) < 15) continue;
		if (m->w < 640 || m->h < 480) continue;
		long score;
		if (want_w > 0) {
			score = 1000000 - labs((long)m->w * m->h - (long)want_w * want_h) / 16;
			if (m->w == want_w && m->h == want_h) score += 1000000;
			if (want_bpp && (int)SDL_BITSPERPIXEL(m->format) == want_bpp) score += 500000;
		} else {
			score = 0;
			if (m->w == 800 && m->h == 600) score += 2000000;
			else if (m->w == 640 && m->h == 480) score += 1000000;
			else score += 500000 - ((long)m->w * m->h) / 16;  /* else the smallest */
		}
		score += bpp_rank(m->format);
		if (score > best_score) { best_score = score; best = m; }
	}
	if (best) *out = *best;
	SDL_free(modes);
	return best != NULL;
}

SDL_Window* dos_create_window(const char* title)
{
	SDL_DisplayMode mode;
	if (!pick_mode(&mode)) {
		fprintf(stderr,
		        "BeatChess needs a VESA hicolor mode of 640x480 or more (15/16/24/32-bit).\n"
		        "No such mode was found: load a VESA driver (e.g. UniVBE) and try again.\n");
		return NULL;
	}
	SDL_Window* window = SDL_CreateWindow(title, mode.w, mode.h, SDL_WINDOW_FULLSCREEN);
	if (!window) return NULL;
	SDL_SetWindowFullscreenMode(window, &mode);
	SDL_SyncWindow(window);
	printf("Video: %dx%d, %d bits\n", mode.w, mode.h, (int)SDL_BITSPERPIXEL(mode.format));
	return window;
}
