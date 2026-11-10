#ifndef MESSIAH_PLAY_ACTOR_H
#define MESSIAH_PLAY_ACTOR_H
/* Host prototype Bob renderer. Idle animation only; not an actor scheduler. */
typedef struct PlayActor PlayActor;
PlayActor *play_actor_create(const char *app);
int play_actor_draw(PlayActor *actor,const float position[3],float yaw,unsigned tick);
void play_actor_destroy(PlayActor *actor);
#endif
