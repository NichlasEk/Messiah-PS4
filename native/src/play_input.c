#include "play_input.h"
#include "play_pad.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
static void open_pad(PlayInput *p) {
  if (p->pad)
    return;
  for (int i = 0; i < SDL_NumJoysticks(); ++i)
    if (SDL_IsGameController(i)) {
      p->pad = SDL_GameControllerOpen(i);
      if (p->pad) {
        printf("controller: %s\n", SDL_GameControllerName(p->pad));
        return;
      }
    }
}
void play_input_init(PlayInput *p) {
  memset(p, 0, sizeof *p);
  open_pad(p);
}
void play_input_close(PlayInput *p) {
  if (p->pad)
    SDL_GameControllerClose(p->pad);
  memset(p, 0, sizeof *p);
}
static void stick(Sint16 raw_x, Sint16 raw_y, float *x, float *y) {
  float a = raw_x / (raw_x < 0 ? 32768.0f : 32767.0f),
        b = raw_y / (raw_y < 0 ? 32768.0f : 32767.0f);
  play_stick(a, b, x, y);
}
void play_input_event(PlayInput *p, const SDL_Event *e) {
  if (e->type == SDL_CONTROLLERDEVICEADDED)
    open_pad(p);
  if (e->type == SDL_CONTROLLERDEVICEREMOVED && p->pad &&
      e->cdevice.which ==
          SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(p->pad))) {
    play_input_close(p);
    open_pad(p);
  }
  if (e->type == SDL_CONTROLLERBUTTONDOWN && p->pad &&
      e->cbutton.which ==
          SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(p->pad))) {
    if (e->cbutton.button == SDL_CONTROLLER_BUTTON_RIGHTSTICK)
      p->recenter = 1;
    if (e->cbutton.button == SDL_CONTROLLER_BUTTON_A)
      p->jump = 1;
    if (e->cbutton.button == SDL_CONTROLLER_BUTTON_Y)
      p->reset = 1;
    if (e->cbutton.button == SDL_CONTROLLER_BUTTON_START)
      p->pause = 1;
  }
}
void play_input_poll(PlayInput *p) {
  p->move_x = p->move_y = p->look_x = p->look_y = 0;
  p->jump_held = 0;
  if (!p->pad || !SDL_GameControllerGetAttached(p->pad))
    return;
  p->jump_held = SDL_GameControllerGetButton(p->pad, SDL_CONTROLLER_BUTTON_A);
  stick(SDL_GameControllerGetAxis(p->pad, SDL_CONTROLLER_AXIS_LEFTX),
        SDL_GameControllerGetAxis(p->pad, SDL_CONTROLLER_AXIS_LEFTY),
        &p->move_x, &p->move_y);
  stick(SDL_GameControllerGetAxis(p->pad, SDL_CONTROLLER_AXIS_RIGHTX),
        SDL_GameControllerGetAxis(p->pad, SDL_CONTROLLER_AXIS_RIGHTY),
        &p->look_x, &p->look_y);
}
