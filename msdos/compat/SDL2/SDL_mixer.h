/*
 * SDL2/SDL_mixer.h for the MS-DOS build of BeatChess.
 *
 * The part of SDL_mixer that chess_sound.cpp uses -- playing in-memory
 * sample chunks on a few channels -- implemented in dos_compat.c on an SDL3
 * audio stream (Sound Blaster via SDL3's DOS port). No music.
 */
#ifndef BEATCHESS_SDL_MIXER_COMPAT_H
#define BEATCHESS_SDL_MIXER_COMPAT_H

#include <SDL2/SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MIX_MAX_VOLUME     128
#define MIX_CHANNELS       8
#define MIX_DEFAULT_FORMAT SDL_AUDIO_S16

typedef struct Mix_Chunk {
	int    allocated;
	Uint8* abuf;
	Uint32 alen;
	Uint8  volume;
} Mix_Chunk;

typedef struct Mix_Music Mix_Music;

/* format: an SDL_AudioFormat (MIX_DEFAULT_FORMAT); chunks are in the format
 * opened, as with SDL_mixer. */
int  Mix_OpenAudio(int frequency, Uint16 format, int channels, int chunksize);
void Mix_CloseAudio(void);
int  Mix_PlayChannel(int channel, Mix_Chunk* chunk, int loops);
int  Mix_HaltChannel(int channel);
int  Mix_Volume(int channel, int volume);
void Mix_FreeChunk(Mix_Chunk* chunk);
void Mix_FreeMusic(Mix_Music* music);

#ifdef __cplusplus
}
#endif

#endif /* BEATCHESS_SDL_MIXER_COMPAT_H */
