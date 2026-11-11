#include "play_input.h"
#include <assert.h>
#include <math.h>
static void events(PlayInput *p) {
  SDL_Event e;
  SDL_PumpEvents();
  while (SDL_PollEvent(&e))
    play_input_event(p, &e);
  play_input_poll(p);
}
int main(void) {
  assert(!SDL_Init(SDL_INIT_GAMECONTROLLER));
  PlayInput p;
  play_input_init(&p);
  /* Test runs in an isolated virtual-only SDL environment. */
  assert(!p.pad);
  int index =
      SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 6, 15, 0);
  assert(index >= 0);
  events(&p);
  assert(p.pad);
  SDL_Joystick *j = SDL_GameControllerGetJoystick(p.pad);
  assert(!SDL_JoystickSetVirtualAxis(j, 0, 3000));
  assert(!SDL_JoystickSetVirtualAxis(j, 1, -3000));
  SDL_JoystickUpdate();
  events(&p);
  assert(p.move_x == 0 && p.move_y == 0);
  assert(!SDL_JoystickSetVirtualAxis(j, 0, 32767));
  assert(!SDL_JoystickSetVirtualAxis(j, 1, -32768));
  assert(!SDL_JoystickSetVirtualAxis(j, 2, -32768));
  SDL_JoystickUpdate();
  events(&p);
  assert(p.move_x > 0 && p.move_y < 0 &&
         fabsf(hypotf(p.move_x, p.move_y) - 1) < .0001f && p.look_x < -.99f);
  assert(!SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_A, 1));
  SDL_JoystickUpdate();
  events(&p);
  assert(p.jump && p.jump_held);
  p.jump = 0;
  events(&p);
  assert(p.jump_held && !p.jump);
  assert(!p.jump);
  assert(!SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_START, 1));
  SDL_JoystickUpdate();
  events(&p);
  assert(p.pause);
  assert(!SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_RIGHTSTICK, 1));
  SDL_JoystickUpdate();
  events(&p);
  assert(p.recenter);
  p.recenter = 0;
  events(&p);
  assert(!p.recenter);
  assert(!SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_RIGHTSTICK, 0));
  events(&p);
  assert(!SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_RIGHTSTICK, 1));
  events(&p);
  assert(p.recenter);
  assert(!SDL_JoystickDetachVirtual(index));
  events(&p);
  assert(!p.pad && !p.move_x && !p.look_x && !p.jump && !p.pause && !p.recenter);
  index = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 6, 15, 0);
  assert(index >= 0);
  events(&p);
  assert(p.pad);
  assert(!SDL_JoystickDetachVirtual(index));
  events(&p);
  play_input_close(&p);
  SDL_Quit();
  return 0;
}
