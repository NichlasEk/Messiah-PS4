#include "play_landing.h"
#include "messiah_runtime.h"
#include "messiah_action_animation.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
enum { SCRIPT_COUNT = 6 };
static const uint16_t ids[SCRIPT_COUNT] = {2583,2585,2546,2672,2641,2637};
struct PlayLanding {
  const uint8_t *cmp; size_t size;
  MessiahCmpProgram programs[SCRIPT_COUNT];
  MessiahActorVariables globals;
  MessiahActorInstance *actor;
  MessiahCameraState camera;
  MessiahCameraControls controls;
  int grounded;
  uint32_t *phase;
  float *movement;
  int (*spawn)(void *, uint32_t); void *context;
};
void play_landing_destroy(PlayLanding *s) {
  if (!s) return;
  for (unsigned i=0;i<SCRIPT_COUNT;++i) {
    free(s->programs[i].records); free(s->programs[i].links);
    free(s->programs[i].commands); free(s->programs[i].operations);
  }
  free(s->globals.data); free(s);
}
PlayLanding *play_landing_create(const uint8_t *cmp, size_t size) {
  PlayLanding *s=calloc(1,sizeof *s); if (!s) return NULL;
  s->cmp=cmp;s->size=size;s->controls.interpolate=1;
  MessiahCmpStats stats;
  if (messiah_cmp_scan(cmp,size,&stats,NULL,NULL) || !stats.programs) goto fail;
  for (unsigned i=0;i<SCRIPT_COUNT;++i) {
    size_t ordinal; MessiahCmpProgram *p=s->programs+i;
    if (messiah_cmp_find_subroutine(cmp,size,ids[i],&ordinal)) goto fail;
    int rc=messiah_cmp_load_program(cmp,size,ordinal,p);
    if ((rc && rc!=-2) || p->command_count>10000 || p->operation_count>10000) goto fail;
    p->command_capacity=p->command_count;p->operation_capacity=p->operation_count;
    p->records=calloc(p->command_count,32);p->links=calloc(p->command_count,sizeof *p->links);
    p->commands=calloc(p->command_count,sizeof *p->commands);
    p->operations=calloc(p->operation_count,sizeof *p->operations);
    if (!p->records || !p->links || !p->commands || !p->operations ||
        messiah_cmp_load_program(cmp,size,ordinal,p)) goto fail;
  }
  int rc=messiah_global_variables_from_cmp(cmp,size,stats.programs-1,&s->globals);
  if (rc && rc!=-2) goto fail;
  s->globals.data=malloc(s->globals.size?s->globals.size:1);s->globals.capacity=s->globals.size;
  if (!s->globals.data || messiah_global_variables_from_cmp(cmp,size,stats.programs-1,&s->globals)) goto fail;
  return s;
fail: play_landing_destroy(s);return NULL;
}
static const MessiahCmpProgram *lookup(void *context,uint16_t id) {
  PlayLanding *s=context;
  for (unsigned i=0;i<SCRIPT_COUNT;++i) if (ids[i]==id) return s->programs+i;
  return NULL;
}
static int query(void *context,int16_t id,int32_t mask,int32_t *value) {
  PlayLanding *s=context;
  if (id==17 && s->phase) return messiah_animation_frame_query(1,*s->phase,NULL,value);
  if (!s->actor) return -1;
  if (id==4) {
    uint32_t flags=s->actor->core.flags & ~UINT32_C(0x80000);
    if (s->grounded) flags|=0x80000;
    uint32_t result=flags&(uint32_t)mask;
    *value=result<=INT32_MAX?(int32_t)result:(int32_t)((int64_t)result-INT64_C(4294967296));return 0;
  }
  return messiah_actor_query(s->actor,id,mask,value);
}
static int state(void *context,uint16_t mode,uint32_t mask,uint32_t replacement) {
  return messiah_actor_state(((PlayLanding *)context)->actor,NULL,mode,mask,replacement);
}
static int spawn(void *context,uint32_t id) {
  PlayLanding *s=context;return s->spawn(s->context,id);
}
static int clearance(void *context,float value) {
  return messiah_camera_ground_clearance(&((PlayLanding *)context)->camera,value);
}
static int pair(void *context,uint8_t type,float distance,float angle) {
  PlayLanding *s=context;return messiah_camera_pair(&s->camera,&s->controls,type,distance,angle);
}
int play_landing_run(PlayLanding *s,MessiahActorInstance *actor,int grounded,
                     int (*action)(void *,uint32_t),void *context) {
  if (!s || !actor || !action) return -1;
  s->actor=actor;s->grounded=!!grounded;s->spawn=action;s->context=context;
  uint8_t parameter[6]={0};float landing=588;memcpy(parameter+2,&landing,4);
  MessiahMutableScalarScope scope={actor->variables.data,s->globals.data,parameter,
                                   actor->variables.count,s->globals.count,1};
  MessiahScriptCalls calls={.context=s,.lookup=lookup,.max_call_depth=4,.query=query,
    .state=state,.spawn_action=spawn,.camera_ground_clearance=clearance,.camera_pair=pair};
  MessiahScalarRun report;size_t budget=1000;
  int rc=messiah_run_script_calls(s->cmp,s->size,s->programs,&scope,&actor->model,&calls,&budget,&report);
  if (rc) fprintf(stderr,"landing script failed: stage=%d operation=%zu\n",report.failure,report.fault_operation);
  else if (grounded) printf("play landing script: sub=2583 operations=%zu conditions=%zu action=%u\n",report.operations,report.conditions,actor->current_action);
  s->actor=NULL;s->spawn=NULL;s->context=NULL;return rc;
}
const MessiahCameraState *play_landing_camera(const PlayLanding *s) {return s?&s->camera:NULL;}

static int set_frame(void *context,uint32_t phase) {
  PlayLanding *s=context;if (!s->phase) return -1;*s->phase=phase;return 0;
}
static int movement(void *context,const uint8_t *op,size_t size,const MessiahMutableScalarScope *scope) {
  PlayLanding *s=context;
  MessiahScalarScope input={scope->locals,scope->globals,scope->parameters,
    scope->local_count,scope->global_count,scope->parameter_count};
  return s->movement?messiah_script_velocity_add(op,size,&input,s->movement):-1;
}
int play_flap_run(PlayLanding *s,uint32_t *phase,float *strength,float delta[3]) {
  if (!s || !phase || !strength || !delta || !isfinite(*strength)) return -1;
  for (unsigned i=0;i<3;++i) if (!isfinite(delta[i])) return -1;
  uint32_t next_phase=*phase;float next_delta[3];memcpy(next_delta,delta,12);
  uint8_t local[8]={0,0,1,0},parameter[6]={1,0};memcpy(local+4,strength,4);
  MessiahMutableScalarScope scope={local,s->globals.data,parameter,1,s->globals.count,1};
  MessiahScriptCalls calls={.context=s,.max_call_depth=1,.query=query,
    .set_frame=set_frame,.animation_velocity=movement};
  s->phase=&next_phase;s->movement=next_delta;
  MessiahScalarRun report;size_t budget=1000;
  int rc=messiah_run_script_calls(s->cmp,s->size,s->programs+3,&scope,NULL,&calls,&budget,&report);
  s->phase=NULL;s->movement=NULL;
  if (rc) return rc;
  *phase=next_phase;memcpy(strength,local+4,4);memcpy(delta,next_delta,12);
  return 0;
}

int play_jump_run(PlayLanding *s,MessiahActorInstance *actor,uint32_t phase,
                  float *counter,float *pull,float delta[3],
                  int (*action)(void *,uint32_t),void *context) {
  if (!s || !actor || !counter || !pull || !delta || !action ||
      !isfinite(*counter) || !isfinite(*pull)) return -1;
  for (unsigned i=0;i<3;++i) if (!isfinite(delta[i])) return -1;
  uint8_t locals[16]={0,0,1,0,0,0,0,0,0,0,1,0},parameters[36]={0};
  memcpy(locals+4,counter,4);memcpy(locals+12,pull,4);
  const float values[]={0,1,3,0,0,580};
  for (unsigned i=0;i<6;++i) {
    parameters[i*6]=i<2?1:0;memcpy(parameters+i*6+2,values+i,4);
  }
  float next_delta[3];memcpy(next_delta,delta,12);
  MessiahMutableScalarScope scope={locals,s->globals.data,parameters,2,s->globals.count,6};
  MessiahScriptCalls calls={.context=s,.lookup=lookup,.max_call_depth=2,.query=query,
    .state=state,.spawn_action=spawn,.animation_velocity=movement};
  s->actor=actor;s->grounded=0;s->phase=&phase;s->movement=next_delta;
  s->spawn=action;s->context=context;
  MessiahScalarRun report;size_t budget=1000;
  int rc=messiah_run_script_calls(s->cmp,s->size,s->programs+4,&scope,&actor->model,&calls,&budget,&report);
  s->actor=NULL;s->phase=NULL;s->movement=NULL;s->spawn=NULL;s->context=NULL;
  if (rc) return rc;
  memcpy(counter,locals+4,4);memcpy(pull,locals+12,4);memcpy(delta,next_delta,12);
  return 0;
}
