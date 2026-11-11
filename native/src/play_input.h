#ifndef MESSIAH_PLAY_INPUT_H
#define MESSIAH_PLAY_INPUT_H
#include <SDL.h>
typedef struct {
  SDL_GameController *pad;
  float move_x, move_y, look_x, look_y;
  int jump, reset, pause, recenter, jump_held;
} PlayInput;
void play_input_init(PlayInput *input);
void play_input_event(PlayInput *input, const SDL_Event *event);
void play_input_poll(PlayInput *input);
void play_input_close(PlayInput *input);
#endif
