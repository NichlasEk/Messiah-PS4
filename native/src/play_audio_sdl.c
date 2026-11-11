#include "play_audio_device.h"
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
struct PlayAudioDevice {
  SDL_AudioDeviceID id;
  MessiahAudioMixer *mixer;
};
static void render(void *context, Uint8 *bytes, int size) {
  PlayAudioDevice *d = context;
  messiah_audio_mix(d->mixer, (int16_t *)bytes, (size_t)size / 4);
}
PlayAudioDevice *play_audio_device_open(MessiahAudioMixer *mixer) {
  if (SDL_InitSubSystem(SDL_INIT_AUDIO))
    return NULL;
  PlayAudioDevice *d = calloc(1, sizeof *d);
  if (!d)
    return NULL;
  d->mixer = mixer;
  SDL_AudioSpec wanted = {0};
  wanted.freq = MESSIAH_AUDIO_RATE;
  wanted.format = AUDIO_S16SYS;
  wanted.channels = 2;
  wanted.samples = 512;
  wanted.callback = render;
  wanted.userdata = d;
  d->id = SDL_OpenAudioDevice(NULL, 0, &wanted, NULL, 0);
  if (!d->id) {
    fprintf(stderr, "SDL audio: %s\n", SDL_GetError());
    free(d);
    return NULL;
  }
  SDL_PauseAudioDevice(d->id, 0);
  return d;
}
void play_audio_device_close(PlayAudioDevice *d) {
  SDL_CloseAudioDevice(d->id);
  free(d);
}
void play_audio_device_lock(PlayAudioDevice *d) { SDL_LockAudioDevice(d->id); }
void play_audio_device_unlock(PlayAudioDevice *d) {
  SDL_UnlockAudioDevice(d->id);
}
int play_audio_device_error(PlayAudioDevice *d) {
  (void)d;
  return 0;
}

void play_audio_device_wait(unsigned milliseconds) { SDL_Delay(milliseconds); }
