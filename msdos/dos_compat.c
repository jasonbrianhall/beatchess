/*
 * dos_compat.c -- what the MS-DOS build of BeatChess needs beyond SDL3:
 *
 *   1. pthreads on SDL3's cooperative DOS threads      (compat/pthread.h)
 *   2. SDL2 texture calls, with a cache of pre-scaled
 *      copies so pieces are blitted 1:1                (compat/SDL2/SDL.h)
 *   3. SDL_ttf on stb_truetype, with a glyph cache      (compat/SDL2/SDL_ttf.h)
 *   4. SDL_mixer chunk playback on an SDL3 audio stream (compat/SDL2/SDL_mixer.h)
 *
 * Everything here calls SDL3 directly (<SDL3/SDL.h>), not through the SDL2
 * names.
 */
#include <SDL3/SDL.h>
#include <setjmp.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "compat/stb_truetype.h"

/* The prototypes, without the SDL2 -> SDL3 macros (this file uses SDL3). */
#include "compat/pthread.h"
#undef usleep
typedef struct TTF_Font TTF_Font;
typedef struct Mix_Chunk {
	int    allocated;
	Uint8* abuf;
	Uint32 alen;
	Uint8  volume;
} Mix_Chunk;
typedef struct Mix_Music Mix_Music;
#define MIX_MAX_VOLUME 128
#define MIX_CHANNELS   8

/* DJGPP: the main thread's stack (the AI thread gets its own, below). */
unsigned _stklen = 1024 * 1024;

/* ======================================================================
 * 1. pthreads
 * ====================================================================== */

/* The AI search keeps a few kB of move lists per ply on the stack. */
#define DOS_THREAD_STACK (1024 * 1024)
/* How long the AI thread runs before it lets the main loop (drawing,
 * input) and SDL's audio thread have the CPU again. */
#define DOS_AI_SLICE_NS  (12 * SDL_NS_PER_MS)

struct dos_pthread {
	SDL_Thread* thread;
	SDL_ThreadID id;
	void* (*fn)(void*);
	void* arg;
	void* ret;
	volatile int cancel;
	int jb_valid;
	jmp_buf jb;
};

/* Our threads, to find the running one's record (SDL_GetTLS isn't reliable
 * on SDL3's DOS port). Cooperative threads: no locking needed. */
#define DOS_PTHREADS_MAX 16
static struct dos_pthread* dos_threads[DOS_PTHREADS_MAX];

static struct dos_pthread* dos_self(void)
{
	SDL_ThreadID me = SDL_GetCurrentThreadID();
	for (int i = 0; i < DOS_PTHREADS_MAX; i++)
		if (dos_threads[i] && dos_threads[i]->id == me) return dos_threads[i];
	return NULL;
}

static void dos_forget(struct dos_pthread* t)
{
	for (int i = 0; i < DOS_PTHREADS_MAX; i++)
		if (dos_threads[i] == t) dos_threads[i] = NULL;
}

static int SDLCALL dos_thread_main(void* p)
{
	struct dos_pthread* self = (struct dos_pthread*)p;
	self->id = SDL_GetCurrentThreadID();
	for (int i = 0; i < DOS_PTHREADS_MAX; i++)
		if (!dos_threads[i]) { dos_threads[i] = self; break; }
	if (setjmp(self->jb) == 0) {
		self->jb_valid = 1;
		self->ret = self->fn(self->arg);
	} else {
		self->ret = PTHREAD_CANCELED;   /* left through pthread_testcancel */
	}
	self->jb_valid = 0;
	dos_forget(self);
	return 0;
}

int pthread_create(pthread_t* t, const pthread_attr_t* attr, void* (*fn)(void*), void* arg)
{
	(void)attr;
	struct dos_pthread* th = (struct dos_pthread*)SDL_calloc(1, sizeof(*th));
	if (!th) return 12; /* ENOMEM */
	th->fn = fn;
	th->arg = arg;
	SDL_PropertiesID props = SDL_CreateProperties();
	SDL_SetPointerProperty(props, SDL_PROP_THREAD_CREATE_ENTRY_FUNCTION_POINTER, (void*)dos_thread_main);
	SDL_SetStringProperty(props, SDL_PROP_THREAD_CREATE_NAME_STRING, "beatchess");
	SDL_SetPointerProperty(props, SDL_PROP_THREAD_CREATE_USERDATA_POINTER, th);
	SDL_SetNumberProperty(props, SDL_PROP_THREAD_CREATE_STACKSIZE_NUMBER, DOS_THREAD_STACK);
	th->thread = SDL_CreateThreadWithProperties(props);
	SDL_DestroyProperties(props);
	if (!th->thread) {
		SDL_Log("pthread_create: %s", SDL_GetError());
		SDL_free(th);
		return 11; /* EAGAIN */
	}
	*t = th;
	return 0;
}

void pthread_testcancel(void)
{
	struct dos_pthread* self = dos_self();
	if (self && self->cancel && self->jb_valid)
		longjmp(self->jb, 1);
}

int pthread_cancel(pthread_t t)
{
	if (t) t->cancel = 1;   /* acted on at the thread's next cancellation point */
	return 0;
}

int pthread_join(pthread_t t, void** ret)
{
	if (!t) return 3; /* ESRCH */
	SDL_WaitThread(t->thread, NULL);   /* yields until the thread is done */
	if (ret) *ret = t->ret;
	SDL_free(t);
	return 0;
}

int pthread_detach(pthread_t t)
{
	if (t) SDL_DetachThread(t->thread);
	return 0;
}

int pthread_mutex_init(pthread_mutex_t* m, const pthread_mutexattr_t* a) { (void)a; *m = SDL_CreateMutex(); return *m ? 0 : 12; }
int pthread_mutex_destroy(pthread_mutex_t* m) { SDL_DestroyMutex(*m); *m = NULL; return 0; }
int pthread_mutex_lock(pthread_mutex_t* m)    { SDL_LockMutex(*m); return 0; }
int pthread_mutex_unlock(pthread_mutex_t* m)  { SDL_UnlockMutex(*m); return 0; }

int pthread_cond_init(pthread_cond_t* c, const pthread_condattr_t* a) { (void)a; *c = SDL_CreateCondition(); return *c ? 0 : 12; }
int pthread_cond_destroy(pthread_cond_t* c)   { SDL_DestroyCondition(*c); *c = NULL; return 0; }
int pthread_cond_wait(pthread_cond_t* c, pthread_mutex_t* m) { SDL_WaitCondition(*c, *m); return 0; }
int pthread_cond_signal(pthread_cond_t* c)    { SDL_SignalCondition(*c); return 0; }
int pthread_cond_broadcast(pthread_cond_t* c) { SDL_BroadcastCondition(*c); return 0; }

int dos_usleep(unsigned int usec)
{
	pthread_testcancel();
	SDL_DelayNS((Uint64)usec * 1000);   /* yields to the other threads */
	pthread_testcancel();
	return 0;
}

void dos_coop_yield(void)
{
	static unsigned calls;
	static Uint64 slice_start;
	if (++calls & 127) return;
	Uint64 now = SDL_GetTicksNS();
	if (slice_start == 0) slice_start = now;
	if (now - slice_start < DOS_AI_SLICE_NS) return;
	SDL_DelayNS(0);                     /* DOS_Yield: run the other threads */
	slice_start = SDL_GetTicksNS();
	pthread_testcancel();
}

void dos_frame_yield(void)
{
	SDL_DelayNS(0);
}

/* ======================================================================
 * 2. Textures
 * ====================================================================== */

#define SCALED_MAX 6

typedef struct TexEntry {
	SDL_Texture* tex;
	SDL_Surface* pixels;            /* copy of the texture's pixels (RGBA32) */
	struct { int w, h; SDL_Texture* t; Uint32 used; } scaled[SCALED_MAX];
	struct TexEntry* next;
} TexEntry;

static TexEntry* tex_list;
static Uint32 tex_clock;

static TexEntry* tex_find(SDL_Texture* t)
{
	for (TexEntry* e = tex_list; e; e = e->next)
		if (e->tex == t) return e;
	return NULL;
}

static void tex_drop_scaled(TexEntry* e)
{
	for (int i = 0; i < SCALED_MAX; i++) {
		if (e->scaled[i].t) SDL_DestroyTexture(e->scaled[i].t);
		e->scaled[i].t = NULL;
		e->scaled[i].w = e->scaled[i].h = 0;
	}
}

SDL_Texture* SDL2_CreateTexture(SDL_Renderer* r, SDL_PixelFormat fmt, int access, int w, int h)
{
	SDL_Texture* t = SDL_CreateTexture(r, fmt, (SDL_TextureAccess)access, w, h);
	if (t && access == SDL_TEXTUREACCESS_STATIC) {
		TexEntry* e = (TexEntry*)SDL_calloc(1, sizeof(*e));
		if (e) { e->tex = t; e->next = tex_list; tex_list = e; }
	}
	return t;
}

int SDL2_UpdateTexture(SDL_Texture* t, const SDL_Rect* rect, const void* pixels, int pitch)
{
	if (!SDL_UpdateTexture(t, rect, pixels, pitch)) return -1;
	TexEntry* e = tex_find(t);
	if (e && rect == NULL) {
		SDL_DestroySurface(e->pixels);
		e->pixels = NULL;
		tex_drop_scaled(e);
		SDL_Surface* view = SDL_CreateSurfaceFrom(t->w, t->h, t->format, (void*)pixels, pitch);
		if (view) {
			e->pixels = SDL_ConvertSurface(view, SDL_PIXELFORMAT_RGBA32);
			SDL_DestroySurface(view);
		}
	}
	return 0;
}

void SDL2_DestroyTexture(SDL_Texture* t)
{
	if (!t) return;
	for (TexEntry** pp = &tex_list; *pp; pp = &(*pp)->next) {
		if ((*pp)->tex == t) {
			TexEntry* e = *pp;
			*pp = e->next;
			tex_drop_scaled(e);
			SDL_DestroySurface(e->pixels);
			SDL_free(e);
			break;
		}
	}
	SDL_DestroyTexture(t);
}

/* Area-average (box filter) resize of an RGBA32 surface, with the colour
 * weighted by alpha so transparent edges don't darken. Upscaling falls back
 * to SDL's linear scaler. The result is ARGB8888, for which SDL has fast
 * blended blitters to the 15/16/32-bit screen formats. */
static SDL_Surface* resize_rgba(SDL_Surface* src, int dw, int dh)
{
	if (dw >= src->w || dh >= src->h) {
		SDL_Surface* s = SDL_ScaleSurface(src, dw, dh, SDL_SCALEMODE_LINEAR);
		if (!s) return NULL;
		SDL_Surface* c = SDL_ConvertSurface(s, SDL_PIXELFORMAT_ARGB8888);
		SDL_DestroySurface(s);
		return c;
	}
	SDL_Surface* dst = SDL_CreateSurface(dw, dh, SDL_PIXELFORMAT_ARGB8888);
	if (!dst) return NULL;
	const int sw = src->w, sh = src->h;
	for (int y = 0; y < dh; y++) {
		int y0 = y * sh / dh, y1 = (y + 1) * sh / dh;
		if (y1 <= y0) y1 = y0 + 1;
		Uint32* drow = (Uint32*)((Uint8*)dst->pixels + y * dst->pitch);
		for (int x = 0; x < dw; x++) {
			int x0 = x * sw / dw, x1 = (x + 1) * sw / dw;
			if (x1 <= x0) x1 = x0 + 1;
			unsigned long r = 0, g = 0, b = 0, a = 0, n = 0;
			for (int sy = y0; sy < y1; sy++) {
				const Uint8* p = (const Uint8*)src->pixels + sy * src->pitch + x0 * 4;
				for (int sx = x0; sx < x1; sx++, p += 4) {
					unsigned pa = p[3];
					r += p[0] * pa; g += p[1] * pa; b += p[2] * pa; a += pa;
					n++;
				}
			}
			Uint32 A = (Uint32)(a / n), R = 0, G = 0, B = 0;
			if (a) { R = (Uint32)(r / a); G = (Uint32)(g / a); B = (Uint32)(b / a); }
			drow[x] = (A << 24) | (R << 16) | (G << 8) | B;
		}
	}
	return dst;
}

static SDL_Texture* tex_scaled(SDL_Renderer* r, TexEntry* e, int w, int h)
{
	int slot = 0;
	for (int i = 0; i < SCALED_MAX; i++) {
		if (e->scaled[i].t && e->scaled[i].w == w && e->scaled[i].h == h) {
			e->scaled[i].used = ++tex_clock;
			return e->scaled[i].t;
		}
		if (!e->scaled[i].t) slot = i;
		else if (e->scaled[slot].t && e->scaled[i].used < e->scaled[slot].used) slot = i;
	}
	SDL_Surface* s = resize_rgba(e->pixels, w, h);
	if (!s) return NULL;
	SDL_Texture* t = SDL_CreateTextureFromSurface(r, s);
	SDL_DestroySurface(s);
	if (!t) return NULL;
	SDL_BlendMode bm = SDL_BLENDMODE_BLEND;
	SDL_GetTextureBlendMode(e->tex, &bm);
	SDL_SetTextureBlendMode(t, bm);
	if (e->scaled[slot].t) SDL_DestroyTexture(e->scaled[slot].t);
	e->scaled[slot].t = t;
	e->scaled[slot].w = w;
	e->scaled[slot].h = h;
	e->scaled[slot].used = ++tex_clock;
	return t;
}

int SDL2_RenderCopy(SDL_Renderer* r, SDL_Texture* t, const SDL_Rect* src, const SDL_Rect* dst)
{
	if (!t) return -1;
	SDL_FRect fs, fd;
	if (dst) { fd.x = (float)dst->x; fd.y = (float)dst->y; fd.w = (float)dst->w; fd.h = (float)dst->h; }
	if (!src && dst && dst->w > 0 && dst->h > 0 && (dst->w != t->w || dst->h != t->h)) {
		TexEntry* e = tex_find(t);
		if (e && e->pixels) {
			SDL_Texture* st = tex_scaled(r, e, dst->w, dst->h);
			if (st) return SDL_RenderTexture(r, st, NULL, &fd) ? 0 : -1;
		}
	}
	if (src) { fs.x = (float)src->x; fs.y = (float)src->y; fs.w = (float)src->w; fs.h = (float)src->h; }
	return SDL_RenderTexture(r, t, src ? &fs : NULL, dst ? &fd : NULL) ? 0 : -1;
}

/* ======================================================================
 * 3. SDL_ttf on stb_truetype
 * ====================================================================== */

typedef struct Glyph {
	int cp;
	int w, h, xoff, yoff;
	float adv;
	unsigned char* bmp;
} Glyph;

struct TTF_Font {
	stbtt_fontinfo info;
	float scale;
	int ascent, height;
	Glyph ascii[128];
	unsigned char ascii_done[128];
	Glyph* extra;             /* everything past ASCII */
	int extra_n, extra_cap;
};

int  TTF_Init(void) { return 0; }
void TTF_Quit(void) {}

TTF_Font* TTF_OpenFontRW(SDL_IOStream* src, int freesrc, int ptsize)
{
	if (!src) return NULL;
	const unsigned char* data = (const unsigned char*)SDL_GetPointerProperty(
		SDL_GetIOProperties(src), SDL_PROP_IOSTREAM_MEMORY_POINTER, NULL);
	if (freesrc) SDL_CloseIO(src);
	if (!data) { SDL_SetError("TTF_OpenFontRW: only memory streams are supported"); return NULL; }
	TTF_Font* f = (TTF_Font*)SDL_calloc(1, sizeof(*f));
	if (!f) return NULL;
	if (!stbtt_InitFont(&f->info, data, stbtt_GetFontOffsetForIndex(data, 0))) {
		SDL_free(f);
		SDL_SetError("TTF_OpenFontRW: not a TrueType font");
		return NULL;
	}
	if (ptsize < 1) ptsize = 1;
	f->scale = stbtt_ScaleForMappingEmToPixels(&f->info, (float)ptsize);
	int asc, desc, gap;
	stbtt_GetFontVMetrics(&f->info, &asc, &desc, &gap);
	f->ascent = (int)ceilf(asc * f->scale);
	f->height = f->ascent - (int)floorf(desc * f->scale);
	return f;
}

void TTF_CloseFont(TTF_Font* f)
{
	if (!f) return;
	for (int i = 0; i < 128; i++) if (f->ascii_done[i]) stbtt_FreeBitmap(f->ascii[i].bmp, NULL);
	for (int i = 0; i < f->extra_n; i++) stbtt_FreeBitmap(f->extra[i].bmp, NULL);
	SDL_free(f->extra);
	SDL_free(f);
}

int TTF_FontHeight(const TTF_Font* f) { return f ? f->height : 0; }

static void glyph_make(TTF_Font* f, Glyph* g, int cp)
{
	int adv, lsb;
	g->cp = cp;
	stbtt_GetCodepointHMetrics(&f->info, cp, &adv, &lsb);
	g->adv = adv * f->scale;
	g->bmp = stbtt_GetCodepointBitmap(&f->info, f->scale, f->scale, cp, &g->w, &g->h, &g->xoff, &g->yoff);
}

static const Glyph* glyph_get(TTF_Font* f, int cp)
{
	if (cp >= 0 && cp < 128) {
		if (!f->ascii_done[cp]) { glyph_make(f, &f->ascii[cp], cp); f->ascii_done[cp] = 1; }
		return &f->ascii[cp];
	}
	for (int i = 0; i < f->extra_n; i++) if (f->extra[i].cp == cp) return &f->extra[i];
	if (f->extra_n == f->extra_cap) {
		int cap = f->extra_cap ? f->extra_cap * 2 : 16;
		Glyph* n = (Glyph*)SDL_realloc(f->extra, cap * sizeof(Glyph));
		if (!n) return NULL;
		f->extra = n; f->extra_cap = cap;
	}
	Glyph* g = &f->extra[f->extra_n++];
	glyph_make(f, g, cp);
	return g;
}

/* One UTF-8 code point; bad bytes come out as U+FFFD. */
static int utf8_next(const char** s)
{
	const unsigned char* p = (const unsigned char*)*s;
	int cp, n;
	if (p[0] < 0x80)      { cp = p[0]; n = 1; }
	else if ((p[0] & 0xE0) == 0xC0 && (p[1] & 0xC0) == 0x80) { cp = ((p[0] & 0x1F) << 6) | (p[1] & 0x3F); n = 2; }
	else if ((p[0] & 0xF0) == 0xE0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) {
		cp = ((p[0] & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F); n = 3;
	} else if ((p[0] & 0xF8) == 0xF0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80 && (p[3] & 0xC0) == 0x80) {
		cp = ((p[0] & 0x07) << 18) | ((p[1] & 0x3F) << 12) | ((p[2] & 0x3F) << 6) | (p[3] & 0x3F); n = 4;
	} else { cp = 0xFFFD; n = 1; }
	*s += n;
	return cp;
}

int TTF_SizeUTF8(TTF_Font* f, const char* text, int* w, int* h)
{
	if (!f || !text) return -1;
	float x = 0;
	while (*text) {
		const Glyph* g = glyph_get(f, utf8_next(&text));
		if (g) x += g->adv;
	}
	if (w) *w = (int)ceilf(x);
	if (h) *h = f->height;
	return 0;
}

SDL_Surface* TTF_RenderUTF8_Blended(TTF_Font* f, const char* text, SDL_Color fg)
{
	int w, h;
	if (TTF_SizeUTF8(f, text, &w, &h) != 0) return NULL;
	if (w < 1) w = 1;
	SDL_Surface* s = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_ARGB8888);
	if (!s) return NULL;
	SDL_memset(s->pixels, 0, (size_t)s->pitch * s->h);
	const Uint32 rgb = ((Uint32)fg.r << 16) | ((Uint32)fg.g << 8) | fg.b;
	const unsigned fa = fg.a;
	float pen = 0;
	while (*text) {
		const Glyph* g = glyph_get(f, utf8_next(&text));
		if (!g) continue;
		int gx = (int)floorf(pen + 0.5f) + g->xoff;
		int gy = f->ascent + g->yoff;
		for (int y = 0; y < g->h; y++) {
			int sy = gy + y;
			if (sy < 0 || sy >= h) continue;
			Uint32* row = (Uint32*)((Uint8*)s->pixels + sy * s->pitch);
			const unsigned char* src = g->bmp + y * g->w;
			for (int x = 0; x < g->w; x++) {
				int sx = gx + x;
				if (sx < 0 || sx >= w || !src[x]) continue;
				unsigned a = src[x] * fa / 255;
				unsigned old = row[sx] >> 24;
				if (a > old) row[sx] = (a << 24) | rgb;
			}
		}
		pen += g->adv;
	}
	SDL_SetSurfaceBlendMode(s, SDL_BLENDMODE_BLEND);
	return s;
}

/* ======================================================================
 * 4. SDL_mixer (chunks only)
 * ====================================================================== */

static SDL_AudioStream* mix_stream;
static int mix_channels_n;       /* audio channels: 1 mono, 2 stereo */
static struct {
	Mix_Chunk* chunk;
	Uint32 pos;
	int loops;
	int volume;
} mix_ch[MIX_CHANNELS];

static int mix_any_playing(void)
{
	for (int i = 0; i < MIX_CHANNELS; i++) if (mix_ch[i].chunk) return 1;
	return 0;
}

/* SDL asks for more audio: mix the playing chunks (S16). When nothing is
 * playing, nothing is queued and the device plays silence, which costs no
 * conversion time. */
static void SDLCALL mix_callback(void* userdata, SDL_AudioStream* stream, int additional, int total)
{
	(void)userdata; (void)total;
	Sint16 buf[1024];
	while (additional > 0 && mix_any_playing()) {
		int bytes = additional < (int)sizeof(buf) ? additional : (int)sizeof(buf);
		bytes &= ~(2 * mix_channels_n - 1);
		if (bytes <= 0) break;
		int samples = bytes / 2;
		int acc[1024];
		SDL_memset(acc, 0, samples * sizeof(int));
		for (int c = 0; c < MIX_CHANNELS; c++) {
			Mix_Chunk* ch = mix_ch[c].chunk;
			if (!ch) continue;
			int vol = mix_ch[c].volume * ch->volume / MIX_MAX_VOLUME;
			const Sint16* src = (const Sint16*)ch->abuf;
			Uint32 n = ch->alen / 2;
			for (int i = 0; i < samples; i++) {
				if (mix_ch[c].pos >= n) {
					if (mix_ch[c].loops == 0) { mix_ch[c].chunk = NULL; break; }
					if (mix_ch[c].loops > 0) mix_ch[c].loops--;
					mix_ch[c].pos = 0;
				}
				acc[i] += src[mix_ch[c].pos++] * vol / MIX_MAX_VOLUME;
			}
		}
		for (int i = 0; i < samples; i++)
			buf[i] = (Sint16)(acc[i] > 32767 ? 32767 : acc[i] < -32768 ? -32768 : acc[i]);
		SDL_PutAudioStreamData(stream, buf, bytes);
		additional -= bytes;
	}
}

int Mix_OpenAudio(int frequency, Uint16 format, int channels, int chunksize)
{
	(void)chunksize;
	if (mix_stream) return 0;
	if (format != SDL_AUDIO_S16) return SDL_SetError("Mix_OpenAudio: only 16-bit audio is supported"), -1;
	if (!SDL_WasInit(SDL_INIT_AUDIO) && !SDL_InitSubSystem(SDL_INIT_AUDIO)) return -1;
	SDL_AudioSpec spec;
	spec.format = SDL_AUDIO_S16;
	spec.channels = channels;
	spec.freq = frequency;
	mix_channels_n = channels;
	mix_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, mix_callback, NULL);
	if (!mix_stream) return -1;
	for (int i = 0; i < MIX_CHANNELS; i++) mix_ch[i].volume = MIX_MAX_VOLUME;
	SDL_ResumeAudioStreamDevice(mix_stream);
	return 0;
}

void Mix_CloseAudio(void)
{
	if (!mix_stream) return;
	SDL_DestroyAudioStream(mix_stream);
	mix_stream = NULL;
	SDL_memset(mix_ch, 0, sizeof(mix_ch));
}

int Mix_PlayChannel(int channel, Mix_Chunk* chunk, int loops)
{
	if (!mix_stream || !chunk) return -1;
	SDL_LockAudioStream(mix_stream);
	if (channel < 0 || channel >= MIX_CHANNELS) {
		channel = -1;
		for (int i = 0; i < MIX_CHANNELS; i++) if (!mix_ch[i].chunk) { channel = i; break; }
		if (channel < 0) channel = 0;   /* all busy: take the first */
	}
	mix_ch[channel].chunk = chunk;
	mix_ch[channel].pos = 0;
	mix_ch[channel].loops = loops;
	SDL_UnlockAudioStream(mix_stream);
	return channel;
}

int Mix_HaltChannel(int channel)
{
	if (!mix_stream) return 0;
	SDL_LockAudioStream(mix_stream);
	for (int i = 0; i < MIX_CHANNELS; i++)
		if (channel < 0 || channel == i) mix_ch[i].chunk = NULL;
	SDL_UnlockAudioStream(mix_stream);
	return 0;
}

int Mix_Volume(int channel, int volume)
{
	int old = channel >= 0 && channel < MIX_CHANNELS ? mix_ch[channel].volume : MIX_MAX_VOLUME;
	if (volume >= 0) {
		if (volume > MIX_MAX_VOLUME) volume = MIX_MAX_VOLUME;
		for (int i = 0; i < MIX_CHANNELS; i++)
			if (channel < 0 || channel == i) mix_ch[i].volume = volume;
	}
	return old;
}

void Mix_FreeChunk(Mix_Chunk* chunk)
{
	if (!chunk) return;
	Mix_HaltChannel(-1);
	if (chunk->allocated) SDL_free(chunk->abuf);
	SDL_free(chunk);
}

void Mix_FreeMusic(Mix_Music* music) { (void)music; }
