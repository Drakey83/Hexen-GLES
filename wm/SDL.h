/* The part of SDL's sound that HHexen's mixer asks for, over waveOut (snd_wm.c). */
#ifndef HX_SDL_H
#define HX_SDL_H
#include <stdint.h>
typedef uint8_t Uint8;typedef uint16_t Uint16;typedef uint32_t Uint32;
#define AUDIO_U8 0x0008
#define AUDIO_S8 0x8008
#define AUDIO_U16SYS 0x0010
#define AUDIO_S16SYS 0x8010
#define SDL_INIT_AUDIO 0x10
typedef struct {int freq;Uint16 format;Uint8 channels,silence;Uint16 samples,padding;Uint32 size;void(*callback)(void*,Uint8*,int);void*userdata;} SDL_AudioSpec;
int SDL_OpenAudio(SDL_AudioSpec*,SDL_AudioSpec*);void SDL_CloseAudio(void);void SDL_PauseAudio(int);void SDL_LockAudio(void);void SDL_UnlockAudio(void);
#define SDL_InitSubSystem(f) 0
#define SDL_QuitSubSystem(f) ((void)0)
#define SDL_GetError() "waveOut"
#endif
