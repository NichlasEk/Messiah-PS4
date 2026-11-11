#ifndef MESSIAH_PLAY_AUDIO_DEVICE_H
#define MESSIAH_PLAY_AUDIO_DEVICE_H
#include "messiah_audio.h"
typedef struct PlayAudioDevice PlayAudioDevice;
PlayAudioDevice *play_audio_device_open(MessiahAudioMixer *);
void play_audio_device_close(PlayAudioDevice *);
void play_audio_device_lock(PlayAudioDevice *);
void play_audio_device_unlock(PlayAudioDevice *);
int play_audio_device_error(PlayAudioDevice *);
void play_audio_device_wait(unsigned milliseconds);
#endif
