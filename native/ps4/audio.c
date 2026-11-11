#include "play_audio_device.h"
#include <orbis/AudioOut.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>
#include <stdio.h>
#include <stdlib.h>
struct PlayAudioDevice {
  MessiahAudioMixer *mixer;
  OrbisPthread thread;
  OrbisPthreadMutex mutex;
  int port, stop, error;
};
static void *render(void *context) {
  PlayAudioDevice *d = context;
  int16_t output[512 * 2];
  for (;;) {
    scePthreadMutexLock(&d->mutex);
    int stop = d->stop;
    if (!stop)
      messiah_audio_mix(d->mixer, output, 512);
    scePthreadMutexUnlock(&d->mutex);
    if (stop)
      break;
    int rc = sceAudioOutOutput(d->port, output);
    if (rc < 0) {
      scePthreadMutexLock(&d->mutex);
      d->error = rc;
      scePthreadMutexUnlock(&d->mutex);
      break;
    }
  }
  return NULL;
}
PlayAudioDevice *play_audio_device_open(MessiahAudioMixer *mixer) {
  int rc = sceAudioOutInit();
  if (rc < 0 && (unsigned)rc != ORBIS_AUDIO_OUT_ERROR_ALREADY_INIT)
    return NULL;
  int user = -1;
  if (sceUserServiceGetInitialUser(&user))
    return NULL;
  PlayAudioDevice *d = calloc(1, sizeof *d);
  if (!d)
    return NULL;
  d->mixer = mixer;
  d->port = sceAudioOutOpen(user, ORBIS_AUDIO_OUT_PORT_TYPE_MAIN, 0, 512, 48000,
                            ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_STEREO);
  if (d->port < 0) {
    fprintf(stderr, "audio port failed %d\n", d->port);
    free(d);
    return NULL;
  }
  if (scePthreadMutexInit(&d->mutex, NULL, "messiah_audio")) {
    sceAudioOutClose(d->port);
    free(d);
    return NULL;
  }
  if (scePthreadCreate(&d->thread, NULL, render, d, "messiah_audio")) {
    scePthreadMutexDestroy(&d->mutex);
    sceAudioOutClose(d->port);
    free(d);
    return NULL;
  }
  return d;
}
void play_audio_device_close(PlayAudioDevice *d) {
  scePthreadMutexLock(&d->mutex);
  d->stop = 1;
  scePthreadMutexUnlock(&d->mutex);
  scePthreadJoin(d->thread, NULL);
  sceAudioOutOutput(d->port, NULL);
  sceAudioOutClose(d->port);
  scePthreadMutexDestroy(&d->mutex);
  free(d);
}
void play_audio_device_lock(PlayAudioDevice *d) {
  scePthreadMutexLock(&d->mutex);
}
void play_audio_device_unlock(PlayAudioDevice *d) {
  scePthreadMutexUnlock(&d->mutex);
}
int play_audio_device_error(PlayAudioDevice *d) { return d->error; }

void play_audio_device_wait(unsigned milliseconds) { sceKernelUsleep(milliseconds*1000u); }
