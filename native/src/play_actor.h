#ifndef MESSIAH_PLAY_ACTOR_H
#define MESSIAH_PLAY_ACTOR_H
/* Host prototype Bob renderer. Prototype idle/walk/air animation states, not the original actor scheduler. */
typedef struct PlayActor PlayActor;
PlayActor *play_actor_create(const char *app);
/* Call once per 60 Hz simulation tick, using resolved horizontal travel. */
void play_actor_tick(PlayActor *actor,float travel,int grounded);
int play_actor_draw(PlayActor *actor,const float position[3],float yaw,unsigned tick);
void play_actor_destroy(PlayActor *actor);
#endif
