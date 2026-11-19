#include "messiah_interaction.h"
#include "messiah_particle.h"
#include "messiah_pose.h"
#include "messiah_trigger.h"
#include "messiah_vector.h"
#include "messiah_action_animation.h"
#include "messiah_runtime.h"
#include "messiah_collision.h"
#include "messiah_actor.h"
#include "messiah_actor_pending.h"
#include "messiah_scn.h"
#include "messiah_ai.h"
#include "messiah_camera.h"
#include "messiah_game.h"
#include <assert.h>
#include <string.h>
#include <math.h>

static void test_pending_actors(void) {
    MessiahPendingActor entries[3]={0};
    MessiahPendingActors queue={entries,0,3,UINT32_MAX};
    float point[3]={1,2,3},angles[3]={0},bad[12]={NAN};
    assert(!messiah_actor_pending_create(&queue,1,-3,point,angles,bad,7,2,-12));
    assert(queue.count==1 && !queue.next_serial && entries[0].serial==UINT16_MAX);
    assert(entries[0].matrix[0]==1 && entries[0].matrix[4]==1 && entries[0].matrix[8]==1);
    assert(entries[0].scene==7 && entries[0].has_script==2 && entries[0].script==-12);
    MessiahPendingActor first=entries[0];
    assert(!messiah_actor_pending_create(&queue,4,5,entries[0].position,NULL,entries[0].matrix,9,0,0));
    assert(!memcmp(&entries[1],&first,sizeof first));
    assert(!memcmp(entries[0].position,point,sizeof point) && entries[0].serial==0);
    MessiahPendingActors saved=queue;MessiahPendingActor before[3];memcpy(before,entries,sizeof before);
    assert(messiah_actor_pending_create(&queue,0,0,NULL,NULL,bad,0,0,0)==-1);
    assert(!memcmp(&saved,&queue,sizeof saved) && !memcmp(before,entries,sizeof before));
    assert(messiah_actor_pending_create(&queue,0,0,NULL,bad,NULL,0,0,0)==-1);
    assert(!memcmp(&saved,&queue,sizeof saved) && !memcmp(before,entries,sizeof before));
    assert(!messiah_actor_pending_create(&queue,0,0,NULL,NULL,NULL,0,0,0));
    float zero[12]={0};assert(!memcmp(entries[0].matrix,zero,sizeof zero));
    saved=queue;memcpy(before,entries,sizeof before);
    assert(messiah_actor_pending_create(&queue,0,0,NULL,NULL,NULL,0,0,0)==-2);
    assert(!memcmp(&saved,&queue,sizeof saved) && !memcmp(before,entries,sizeof before));
}

static void setfloat(uint8_t *p,float value) { memcpy(p,&value,4); }
static void test_init_actor(void) {
    uint8_t data[136]={0};data[56]=1;data[75]=255;data[88]=1;data[104]=2;
    data[106]=42;data[112]=1;
    uint8_t records[32];MessiahCommandLinks links;MessiahCmpCommand command;MessiahCmpSpan operation;
    MessiahCmpProgram program={records,&links,&command,&operation,1,1,0,0,{0,0}};
    assert(!messiah_cmp_load_program(data,sizeof data,0,&program));
    uint8_t variables[40]={0};variables[2]=2;variables[4]=16;variables[10]=5;variables[12]=28;
    setfloat(variables+16,12);setfloat(variables+20,34);setfloat(variables+24,56);
    setfloat(variables+32,100);
    MessiahActorVariables locals={variables,40,2,40};
    MessiahPendingActor entry;MessiahPendingActors queue={&entry,0,1,9};
    MessiahScriptInitActorContext context={.locals=&locals,.pending=&queue,.current_scene=7};
    MessiahScriptCalls calls={.context=&context,.max_call_depth=1,.init_actor=messiah_script_init_actor_operation};
    MessiahMutableScalarScope scope={variables,NULL,NULL,2,0,0};MessiahScalarRun report;size_t budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(report.operations==1 && queue.count==1 && queue.next_serial==10);
    assert(entry.actor_id==42 && entry.serial==9 && entry.scene==7 && entry.position[1]==34);
    float angle;memcpy(&angle,variables+32,4);assert(angle==-1948);
    uint8_t before[40];memcpy(before,variables,40);MessiahPendingActor previous=entry;
    budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1);
    assert(!memcmp(before,variables,40) && !memcmp(&previous,&entry,sizeof entry));
    memset(data+108,255,4); /* Startup requires an explicit real-world service. */
    budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1);
    assert(!memcmp(before,variables,40));
    calls.init_actor=NULL;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1);
    uint8_t named[37]={2,136};named[2]=42;named[8]=1;named[12]=5;memcpy(named+32,"S1r4",5);
    MessiahScriptInitActor decoded={0},saved=decoded;
    assert(!messiah_script_init_actor_decode(named,sizeof named,&locals,NULL,NULL,0,&decoded));
    assert(decoded.scene_length==4 && decoded.actor_id==42);
    decoded=saved;named[36]='x';
    assert(messiah_script_init_actor_decode(named,sizeof named,&locals,NULL,NULL,0,&decoded)==-1);
    assert(!memcmp(&decoded,&saved,sizeof saved));
    named[36]=0;context.pending->count=0;
    assert(messiah_script_init_actor_operation(&context,named,sizeof named,&scope)==-1);
    assert(!queue.count && !memcmp(before,variables,40)); /* Missing scene service. */
    MessiahScnInitial scene={0};strcpy(scene.entry.filename,"S1r4.3dx");scene.next=SIZE_MAX;
    MessiahScnRegistry registry={&scene,1,0,1};context.context=&registry;context.scene_lookup=messiah_scn_lookup;
    assert(!messiah_script_init_actor_operation(&context,named,sizeof named,&scope));
    assert(queue.count==1 && entry.scene==1); /* Unloaded scene is still a valid pending owner. */
    assert(!scene.loaded && !scene.entry.enabled);
    memcpy(&angle,variables+32,4);assert(angle==-3996);
}
static void test_script_light(void) {
    uint8_t data[136]={0};data[56]=1;data[75]=255;data[88]=1;data[104]=30;
    data[106]=2;data[114]=1;setfloat(data+116,-1);setfloat(data+120,10);
    uint8_t records[32];MessiahCommandLinks links;MessiahCmpCommand command;MessiahCmpSpan operation;
    MessiahCmpProgram program={records,&links,&command,&operation,1,1,0,0,{0,0}};
    assert(!messiah_cmp_load_program(data,sizeof data,0,&program));
    uint8_t variables[60]={0};
    for (unsigned i=0;i<3;++i) {variables[i*8+2]=2;variables[i*8+4]=(uint8_t)(24+i*12);}
    setfloat(variables+24,3);setfloat(variables+36,100);setfloat(variables+56,1);
    MessiahActorVariables locals={variables,60,3,60};
    uint8_t template[103]={0};template[0]=8;setfloat(template+8,1);
    MessiahLightEntry entry;MessiahLightRegistry registry={&entry,0,1,{1,2,3}};
    MessiahScriptLightContext context={.locals=&locals,.registry=&registry,.templates=template,
        .template_bytes=103,.next_id=1,.owner=7,.budget=10};
    MessiahScriptCalls calls={.context=&context,.max_call_depth=1,.light_operation=messiah_script_light_operation};
    MessiahMutableScalarScope scope={variables,NULL,NULL,3,0,0};MessiahScalarRun report;size_t budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(report.operations==1 && registry.count==1 && context.next_id==2);
    assert(entry.runtime.light.position[0]==3 && entry.runtime.base_color[0]==100 && entry.runtime.base_color[3]==0);
    assert(entry.runtime.light.direction[2]==1 && entry.runtime.light.owner==7);
    template[102]=1;context.gate=1;budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(registry.count==1 && context.next_id==2); /* Intentional skip, even when full. */
    context.gate=0;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(registry.count==1 && context.next_id==2);
    calls.light_operation=NULL;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    MessiahScriptLight decoded,saved;memset(&decoded,0xa5,sizeof decoded);saved=decoded;
    variables[18]=1;
    assert(messiah_script_light_decode(data+104,32,&locals,NULL,NULL,0,&decoded)==-1);
    assert(!memcmp(&decoded,&saved,sizeof decoded));
    /* KillLight matches the live coordinates and template identifier. */
    calls.light_operation=messiah_script_light_operation;
    data[104]=61;data[108]=7;template[4]=7;
    setfloat(data+120,32);
    entry.runtime.light.position[0]=4;
    budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(entry.runtime.factor==1 && registry.count==1);
    setfloat(variables+24,4);
    budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(entry.runtime.factor==0 && entry.runtime.remaining==32 && entry.runtime.total==32);
    setfloat(data+120,0);
    budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(registry.count==0 && context.next_id==2);
}
static int game_query(void *context,int16_t id,int32_t mask,int32_t *value) {
    return messiah_game_query(context,id,mask,value);
}
static int query(void *context,int16_t id,int32_t mask,int32_t *value) {
    return messiah_collision_query(context,id,mask,value);
}
static const MessiahCmpProgram *lookup(void *context,uint16_t id) {
    return id==8?context:NULL;
}
static int update_ai(void *context) {
    MessiahAIState *ai=context;
    MessiahAIWorldActor world={ai,0x100,8,SIZE_MAX,SIZE_MAX},scratch;
    MessiahAIUpdate next;
    int status=messiah_ai_update(&world,1,0,75,100,SIZE_MAX,SIZE_MAX,NULL,&scratch,1,100,&next);
    if (!status) *ai=next.state;
    return status;
}
static int target_check(void *context,const MessiahScriptTargetCheck *request) {
    *(MessiahScriptTargetCheck *)context=*request;return 0;
}
static int nearby(void *context,const MessiahScriptNearby *request) {
    *(MessiahScriptNearby *)context=*request;return 0;
}
static void test_nearby(void) {
    uint8_t data[136]={0};data[56]=1;data[75]=255;data[88]=1;
    data[104]=4;data[105]=1;data[108]=83;data[106]=128;
    data[112]=254;data[113]=255;data[114]=255;data[115]=127;
    uint8_t records[32];MessiahCommandLinks links;MessiahCmpCommand command;MessiahCmpSpan operation;
    MessiahCmpProgram program={records,&links,&command,&operation,1,1,0,0,{0,0}};
    assert(!messiah_cmp_load_program(data,sizeof data,0,&program));
    MessiahScriptNearby result={0};MessiahScriptCalls calls={.context=&result,.max_call_depth=1,.nearby=nearby};
    MessiahMutableScalarScope scope={0};MessiahScalarRun report;size_t budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(result.enabled==-2 && result.radius==32767 && result.set_target==1 && report.operations==1);
    calls.nearby=NULL;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1 && !report.operations);
    MessiahScriptNearby before=result;
    assert(messiah_script_nearby_decode(data+104,31,&result)==-1 && !memcmp(&before,&result,sizeof result));
}
static int ai_vision(void *context,uint8_t enabled) {
    return messiah_game_ai_vision_set(context,enabled);
}
static void test_ai_vision(void) {
    uint8_t data[136]={0};data[56]=1;data[75]=255;data[88]=1;data[104]=4;data[108]=157;
    data[112]=255;data[113]=255;
    uint8_t records[32];MessiahCommandLinks links;MessiahCmpCommand command;MessiahCmpSpan operation;
    MessiahCmpProgram program={records,&links,&command,&operation,1,1,0,0,{0,0}};
    assert(!messiah_cmp_load_program(data,sizeof data,0,&program));
    MessiahGameState game={0};MessiahScriptCalls calls={.context=&game,.max_call_depth=1,.ai_vision=ai_vision};
    MessiahMutableScalarScope scope={0};MessiahScalarRun report;size_t budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(game.ai_vision==1 && game.valid==MESSIAH_GAME_AI_VISION && report.operations==1);
    data[112]=data[113]=0;budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report) && !game.ai_vision);
    calls.ai_vision=NULL;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1 && !report.operations);
    uint8_t enabled=77;data[105]=1;
    assert(messiah_script_ai_vision_decode(data+104,32,NULL,&enabled)==-1 && enabled==77);
}
static void test_target_check(void) {
    uint8_t data[136]={0};data[56]=1;data[75]=255;data[88]=1;data[104]=4;data[108]=201;
    data[112]=254;data[113]=255;data[115]=128;data[128]=255;data[131]=128;
    uint8_t records[32];MessiahCommandLinks links;MessiahCmpCommand command;MessiahCmpSpan operation;
    MessiahCmpProgram program={records,&links,&command,&operation,1,1,0,0,{0,0}};
    assert(!messiah_cmp_load_program(data,sizeof data,0,&program));
    MessiahScriptTargetCheck request={0};MessiahScriptCalls calls={.context=&request,.max_call_depth=1,.ai_target_check=target_check};
    MessiahMutableScalarScope scope={0};MessiahScalarRun report;size_t budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(report.operations==1 && request.key==0x800000ff && request.interval==-2 && request.force==1);
    calls.ai_target_check=NULL;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1);
    assert(report.operations==0);
    MessiahScriptTargetCheck before=request;data[105]=1;data[112]=0;data[113]=0;
    assert(messiah_script_target_check_decode(data+104,32,NULL,&request)==-1);
    assert(!memcmp(&before,&request,sizeof request));
    data[105]=0;assert(messiah_script_target_check_decode(data+104,31,NULL,&request)==-1);
    data[108]=202;assert(messiah_script_target_check_decode(data+104,32,NULL,&request)==-1);
}
typedef struct { int16_t mode,mask;unsigned calls;int status; } InteractCall;
static int interact_call(void *context,int16_t mode,int16_t mask) {
    InteractCall *c=context;c->mode=mode;c->mask=mask;++c->calls;return c->status;
}
static void test_interact_call(void) {
    uint8_t data[136]={0};data[56]=1;data[75]=255;data[88]=1;data[104]=4;data[105]=0x11;
    data[112]=252;data[113]=255;data[114]=128;data[115]=255;
    uint8_t records[32];MessiahCommandLinks links;MessiahCmpCommand command;MessiahCmpSpan operation;
    MessiahCmpProgram program={records,&links,&command,&operation,1,1,0,0,{0,0}};
    assert(!messiah_cmp_load_program(data,sizeof data,0,&program));
    InteractCall context={0};MessiahScriptCalls calls={.context=&context,.max_call_depth=1,.interact=interact_call};
    MessiahMutableScalarScope scope={0};MessiahScalarRun report;size_t budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(context.calls==1 && context.mode==-4 && context.mask==-128 && report.operations==1);
    context.status=-3;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1 && !report.operations);
    calls.interact=NULL;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1 && context.calls==2);
}
static void test_ai_update(void) {
    uint8_t data[136]={0};data[56]=1;data[75]=255;data[88]=1;data[104]=4;data[108]=208;
    uint8_t records[32];MessiahCommandLinks links;MessiahCmpCommand command;MessiahCmpSpan operation;
    MessiahCmpProgram program={records,&links,&command,&operation,1,1,0,0,{0,0}};
    assert(!messiah_cmp_load_program(data,sizeof data,0,&program));
    uint8_t header[542]={0};header[8]=8;
    MessiahAIState ai;assert(!messiah_ai_init(header,sizeof header,0,&ai));
    MessiahScriptCalls calls={.context=&ai,.max_call_depth=1,.ai_update=update_ai};
    MessiahMutableScalarScope scope={0};MessiahScalarRun report;size_t budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(report.operations==1 && ai.record[0xa8]==75 && ai.record[0xc]==1);
    calls.ai_update=NULL;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1);
    assert(ai.record[0xc]==1);
}
static void test_callsub(void) {
    uint8_t data[262]={0}; data[24]=2;
    data[44]=7; data[56]=1; data[72+16]=1;
    data[104]=32; data[108]=8; data[120]=1; data[136]=1;
    data[142]=8; data[154]=1; data[170+16]=1;
    data[202]=17; data[203]=1; data[212]=10; setfloat(data+206,2);
    uint8_t records[2][32]; MessiahCommandLinks links[2]; MessiahCmpCommand command[2]; MessiahCmpSpan operation[2];
    MessiahCmpProgram programs[2];
    for (unsigned i=0;i<2;++i) {
        programs[i]=(MessiahCmpProgram){records[i],links+i,command+i,operation+i,1,1,0,0,{0,0}};
        assert(messiah_cmp_load_program(data,sizeof(data),i,programs+i)==0);
    }
    size_t ordinal=99;
    assert(messiah_cmp_find_subroutine(data,sizeof(data),8,&ordinal)==0 && ordinal==1);
    assert(messiah_cmp_find_subroutine(data,sizeof(data),9,&ordinal)==-1 && ordinal==1);
    uint8_t local[8]={0,0,1,0}, prior[6]={0}; setfloat(local+4,4); setfloat(prior+2,77);
    MessiahMutableScalarScope scope={local,NULL,prior,1,0,1};
    MessiahScriptCalls calls={lookup,programs+1,4,NULL,NULL,NULL,0,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL}; MessiahScalarRun report; size_t budget=100;
    assert(messiah_run_script_calls(data,sizeof(data),programs,&scope,NULL,&calls,&budget,&report)==0);
    float value; memcpy(&value,local+4,4); assert(value==6 && report.operations==2);
    assert(scope.parameters==prior && scope.parameter_count==1);
    calls.context=programs; calls.max_call_depth=2; budget=100;
    assert(messiah_run_script_calls(data,sizeof(data),programs,&scope,NULL,&calls,&budget,&report)==-1);
    assert(scope.parameters==prior && report.fault_operation==0);
    calls.lookup=NULL; budget=100;
    assert(messiah_run_script_calls(data,sizeof(data),programs,&scope,NULL,&calls,&budget,&report)==-1);
}
static int print_query_reserved(void *context,int16_t id,int32_t mask,int32_t *value) {
    (void)context;(void)id;(void)mask;*value=100000000;return 0;
}
static int fractional_query(void *context,int16_t id,float *value) {
    (void)context;
    if (id!=55) return -1;
    *value=-0.625f;
    return 0;
}
static int print_sink(void *context,const MessiahScriptPrint *output) {
    unsigned *count=context;
    assert(output->length==1 && output->text[0]=='%' && !output->has_value);
    ++*count;return 0;
}
static void test_print(void) {
    uint8_t data[138]={0};data[56]=1;data[75]=255;data[88]=1;
    data[104]=23;data[105]=0x88;memset(data+108,255,4);data[116]=2;data[136]='%';
    uint8_t records[32];MessiahCommandLinks links;MessiahCmpCommand command;MessiahCmpSpan operation;
    MessiahCmpProgram program={records,&links,&command,&operation,1,1,0,0,{0,0}};
    assert(!messiah_cmp_load_program(data,sizeof data,0,&program));
    MessiahMutableScalarScope scope={0};MessiahScalarRun report;size_t budget=100;
    unsigned count=0;
    MessiahScriptCalls calls={NULL,&count,1,NULL,NULL,print_sink,0,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL};
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(count==1 && report.operations==1);
    calls.print=NULL;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1);
    calls.suppress_print=1;data[105]=0x89;budget=100; /* Filter precedes invalid local lookup. */
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    MessiahScriptPrint output={0},saved=output;
    assert(messiah_script_print_decode(data+104,34,NULL,&output)==-1);
    assert(!memcmp(&output,&saved,sizeof output));
    data[105]=0x88;
    assert(!messiah_script_print_decode(data+104,34,NULL,&output));
    saved=output;data[137]='x';
    assert(messiah_script_print_decode(data+104,34,NULL,&output)==-1);
    assert(!memcmp(&output,&saved,sizeof output));
}
typedef struct {
    MessiahActorInstance actor;
    MessiahAnimationPlayback playback;
    MessiahAnimationRandom random;
    MessiahActionAnimations resources;
    uint8_t next[52];uint16_t previous;uint8_t ordinal;
} SpawnContext;
static int spawn_action(void *context,uint32_t id) {
    SpawnContext *s=context;
    return messiah_actor_spawn_action(&s->actor,&s->playback,&s->random,id,s->next,
        &s->resources,0,100,-10,&s->previous,&s->ordinal);
}
static void test_spawn_action(void) {
    uint8_t data[136]={0};data[56]=1;data[75]=255;data[88]=1;data[104]=7;data[108]=2;
    uint8_t records[32];MessiahCommandLinks links;MessiahCmpCommand command;MessiahCmpSpan operation;
    MessiahCmpProgram program={records,&links,&command,&operation,1,1,0,0,{0,0}};
    assert(!messiah_cmp_load_program(data,sizeof data,0,&program));
    SpawnContext context={0};uint8_t old[52]={1};
    MessiahActionAnimationGroup group={0};group.sequence.field0=10;group.threshold=255;
    group.class_filter=group.flag_filter=UINT32_MAX;
    context.next[0]=2;context.next[2]=3;context.actor.current_action=1;
    context.playback.action=old;context.playback.current_action=1;
    context.resources.groups=&group;context.resources.group_count=context.resources.group_capacity=1;
    MessiahScriptCalls calls={.context=&context,.max_call_depth=1,.spawn_action=spawn_action};
    MessiahMutableScalarScope scope={0};MessiahScalarRun report;size_t budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(context.actor.current_action==2 && context.previous==1 && context.actor.actor_flags==0x10000);
    int32_t current;
    assert(!messiah_actor_query(&context.actor,3,0,&current) && current==2);
    assert(!messiah_actor_query(&context.actor,3,510,&current) && current==2);
    assert(context.playback.group==&group && context.playback.action==context.next && context.playback.model_flags==1);
    assert(context.actor.core.body_radius==100 && context.actor.core.body_offset==-10 && report.operations==1);
    budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(context.previous==2);
    calls.spawn_action=NULL;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1);
    data[108]=0;budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    data[108]=3;context.next[0]=3;context.next[44]=1;calls.spawn_action=spawn_action;budget=100;
    SpawnContext saved=context;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1);
    assert(!memcmp(&saved,&context,sizeof context));
    uint32_t id=123;
    assert(messiah_script_spawn_action_decode(data+104,31,NULL,&id)==-1 && id==123);
    data[105]=1;
    assert(messiah_script_spawn_action_decode(data+104,32,NULL,&id)==-1 && id==123);
}
static int actor_flags(void *context,uint16_t mode,uint32_t mask) {
    return messiah_actor_flag(context,mode,mask);
}
static void test_actor_flags(void) {
    uint8_t data[136]={0};data[56]=1;data[75]=255;data[88]=1;
    data[104]=50;data[106]=38;data[111]=128;
    uint8_t records[32];MessiahCommandLinks links;MessiahCmpCommand command;MessiahCmpSpan operation;
    MessiahCmpProgram program={records,&links,&command,&operation,1,1,0,0,{0,0}};
    assert(!messiah_cmp_load_program(data,sizeof data,0,&program));
    MessiahActorInstance actor={0};actor.actor_flags=UINT32_C(0x80000021);
    MessiahMutableScalarScope scope={0};MessiahScalarRun report;size_t budget=100;
    MessiahScriptCalls calls={.context=&actor,.max_call_depth=1,.actor_flag=actor_flags};
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(actor.actor_flags==0x21 && report.operations==1);
    data[106]=8;budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(actor.actor_flags==UINT32_C(0x80000021)); /* set is OR, not replacement */
    calls.actor_flag=NULL;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1);
    assert(actor.actor_flags==UINT32_C(0x80000021));
    uint16_t mode=123;uint32_t mask=456;
    assert(messiah_script_actor_flag_decode(data+104,31,NULL,&mode,&mask)==-1 && mode==123 && mask==456);
    data[105]=1;
    assert(messiah_script_actor_flag_decode(data+104,32,NULL,&mode,&mask)==-1 && mode==123 && mask==456);
    calls.actor_flag=actor_flags;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1);
    assert(actor.actor_flags==UINT32_C(0x80000021));
    assert(!messiah_actor_flag(&actor,36,2) && actor.actor_flags==UINT32_C(0x80000023));
    assert(!messiah_actor_flag(&actor,38,1) && actor.actor_flags==UINT32_C(0x80000022));
    assert(!messiah_actor_flag(&actor,65535,UINT32_MAX) && actor.actor_flags==UINT32_C(0x80000022));
}
static int direction_flags(void *context,uint16_t mode,uint32_t mask) {
    return messiah_actor_direction(context,NULL,mode,mask);
}
static void test_direction(void) {
    uint8_t data[136]={0};data[56]=1;data[75]=255;data[88]=1;
    data[104]=9;data[106]=38;data[109]=1; /* Clear alive bit0x100. */
    uint8_t records[32];MessiahCommandLinks links;MessiahCmpCommand command;MessiahCmpSpan operation;
    MessiahCmpProgram program={records,&links,&command,&operation,1,1,0,0,{0,0}};
    assert(!messiah_cmp_load_program(data,sizeof data,0,&program));
    MessiahActorInstance actor={0};actor.core.flags=0x101;actor.actor_flags=0x100;
    MessiahMutableScalarScope scope={0};MessiahScalarRun report;size_t budget=100;
    MessiahScriptCalls calls={.context=&actor,.max_call_depth=1,.direction=direction_flags};
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(actor.core.flags==1 && actor.actor_flags==0x100 && report.operations==1);
    int32_t result=-1;
    assert(!messiah_actor_query(&actor,4,0x100,&result) && !result);
    data[106]=8;budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(actor.core.flags==0x101);
    data[106]=42;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1);
    assert(actor.core.flags==0x101);
    uint32_t linked=0x80000000;
    assert(!messiah_actor_direction(&actor,&linked,42,4) && linked==0x80000004 && actor.core.flags==0x101);
    assert(!messiah_actor_direction(&actor,&linked,43,0x80000000) && linked==4);
    assert(!messiah_actor_direction(&actor,&linked,44,0xffffffff) && actor.core.flags==0x105 && linked==4);
    assert(messiah_actor_direction(&actor,NULL,43,0)==-1 && actor.core.flags==0x105);
    assert(messiah_actor_direction(&actor,NULL,44,0)==-1 && actor.core.flags==0x105);
    assert(!messiah_actor_direction(&actor,NULL,0,0xffffffff) && actor.core.flags==0x105);
    uint16_t mode=123;uint32_t mask=456;
    assert(messiah_script_direction_decode(data+104,31,NULL,&mode,&mask)==-1 && mode==123 && mask==456);
    data[105]=1;data[106]=38;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1 && actor.core.flags==0x105);
    data[105]=0;calls.direction=NULL;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1 && actor.core.flags==0x105);
}
static int actor_state(void *context,uint16_t mode,uint32_t mask,uint32_t replacement) {
    return messiah_actor_state(context,NULL,mode,mask,replacement);
}
static void test_state(void) {
    uint8_t data[136]={0};data[56]=1;data[75]=255;data[88]=1;
    data[104]=8;data[106]=39;data[108]=4;data[116]=8;
    uint8_t records[32];MessiahCommandLinks links;MessiahCmpCommand command;MessiahCmpSpan operation;
    MessiahCmpProgram program={records,&links,&command,&operation,1,1,0,0,{0,0}};
    assert(!messiah_cmp_load_program(data,sizeof data,0,&program));
    MessiahActorInstance actor={0};actor.state=7;actor.field214=42;actor.active_time=55;
    MessiahMutableScalarScope scope={0};MessiahScalarRun report;size_t budget=100;
    MessiahScriptCalls calls={.context=&actor,.max_call_depth=1,.state=actor_state};
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(actor.state==11 && !actor.field214 && actor.active_time==55 && report.operations==1);
    int32_t result=-1;
    assert(!messiah_actor_query(&actor,7,-1,&result) && result==11);
    assert(!messiah_actor_state(&actor,NULL,8,2,0) && actor.state==2);
    assert(!messiah_actor_state(&actor,NULL,36,4,0) && actor.state==6);
    assert(!messiah_actor_state(&actor,NULL,38,2,0) && actor.state==4);
    uint32_t linked=16;
    assert(!messiah_actor_state(&actor,&linked,44,0xffffffff,0) && actor.state==20 && linked==16);
    actor.field214=7;
    assert(messiah_actor_state(&actor,NULL,44,0,0)==-1 && actor.state==20 && actor.field214==7);
    assert(!messiah_actor_state(&actor,NULL,65535,0xffffffff,0xffffffff) && actor.state==20 && !actor.field214);
    actor.field214=9;data[105]=4; /* Valid first operand; missing local for second. */
    uint16_t mode=123;uint32_t mask=456,replacement=789;
    assert(messiah_script_state_decode(data+104,32,NULL,&mode,&mask,&replacement)==-1);
    assert(mode==123 && mask==456 && replacement==789);
    budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1);
    assert(actor.state==20 && actor.field214==9);
    data[106]=38; /* Second operand is ignored except for mode39. */
    assert(!messiah_script_state_decode(data+104,32,NULL,&mode,&mask,&replacement) && mask==4 && replacement==0);
    calls.state=NULL;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1 && actor.field214==9);
}
static void test_camera_mode_previous(void) {
    MessiahCameraModeState state={.mode=1,.request=42,.selection=9,.fixed_source=77,
        .euler={1,2,3},.desired_angle=4,.field1c4=5};
    MessiahCameraModeControls controls={.player_present=1,.audio_available=1,
        .restore_angle=123,.restore_field1c4=456};uint8_t sound=99;
    assert(!messiah_camera_mode_previous(&state,&controls,0,&sound));
    assert(state.mode==0 && state.request==0 && state.selection==9 && sound==1);
    assert(state.euler[0]==1 && state.fixed_source==77);
    assert(!messiah_camera_mode_previous(&state,&controls,0,&sound));
    assert(state.mode==-1 && state.request==-1 && state.selection==-1 && !state.fixed_source);
    assert(state.euler[0]==0 && state.euler[1]==0 && state.euler[2]==0);
    assert(state.desired_angle==123 && state.field1c4==456 && sound==1);
    MessiahCameraModeState before=state;
    assert(!messiah_camera_mode_previous(&state,&controls,123,&sound));
    assert(!memcmp(&state,&before,sizeof state) && sound==0);
    state.mode=0;controls.gate5d25e0=1;
    assert(!messiah_camera_mode_previous(&state,&controls,123,&sound));
    assert(state.mode==0 && state.request==123 && sound==0);
    before=state;sound=99;
    assert(messiah_camera_mode_previous(&state,NULL,0,&sound)==-1);
    assert(!memcmp(&state,&before,sizeof state) && sound==99);
}
static int timeline_control(void *context,int32_t selector,int32_t mode,uint32_t value) {
    return messiah_camera_timeline_control(context,selector,mode,value);
}
static void test_camera_timeline_call(void) {
    uint8_t data[136]={0};data[56]=1;data[75]=255;data[88]=1;
    data[104]=4;data[108]=94;data[112]=2;data[114]=0xd0;data[115]=7;
    uint8_t records[32];MessiahCommandLinks links;MessiahCmpCommand command;MessiahCmpSpan operation;
    MessiahCmpProgram program={records,&links,&command,&operation,1,1,0,0,{0,0}};
    assert(!messiah_cmp_load_program(data,sizeof data,0,&program));
    MessiahCameraTimeline timeline={.step=1,.flags=7,.active=1};
    MessiahMutableScalarScope scope={0};MessiahScalarRun report;size_t budget=100;
    MessiahScriptCalls calls={.context=&timeline,.max_call_depth=1,.camera_timeline=timeline_control};
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(timeline.step==2 && timeline.flags==7 && report.operations==1);
    data[112]=1;data[114]=0x26;data[115]=0;data[106]=2;budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(timeline.flags==5 && timeline.step==2);
    calls.camera_timeline=NULL;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(timeline.flags==5 && timeline.step==2);
    int32_t selector=9,mode=10;uint32_t value=11;
    assert(messiah_script_camera_timeline_decode(data+104,31,NULL,&selector,&mode,&value)==-1);
    assert(selector==9 && mode==10 && value==11);
}
static int camera_clearance(void *context,float value) {
    return messiah_camera_ground_clearance(context,value);
}
static void test_camera_clearance(void) {
    uint8_t data[136]={0};data[56]=1;data[75]=255;data[88]=1;
    data[104]=38;data[108]=100;
    uint8_t records[32];MessiahCommandLinks links;MessiahCmpCommand command;MessiahCmpSpan operation;
    MessiahCmpProgram program={records,&links,&command,&operation,1,1,0,0,{0,0}};
    assert(!messiah_cmp_load_program(data,sizeof data,0,&program));
    MessiahCameraState camera={0},other={.ground_clearance=123,.valid=1};
    MessiahMutableScalarScope scope={0};MessiahScalarRun report;size_t budget=100;
    MessiahScriptCalls calls={.context=&camera,.max_call_depth=1,.camera_ground_clearance=camera_clearance};
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(camera.ground_clearance==100 && camera.valid==MESSIAH_CAMERA_GROUND_CLEARANCE && report.operations==1);
    calls.context=&other;data[108]=200;budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(other.ground_clearance==200 && camera.ground_clearance==100);
    float value=17;
    assert(messiah_script_camera_clearance_decode(data+104,31,NULL,&value)==-1 && value==17);
    data[105]=1;
    assert(messiah_script_camera_clearance_decode(data+104,32,NULL,&value)==-1 && value==17);
    budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1 && other.ground_clearance==200);
    data[105]=0;calls.camera_ground_clearance=NULL;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1 && other.ground_clearance==200);
    assert(messiah_camera_ground_clearance(NULL,100)==-1);
}
typedef struct { MessiahCameraState camera; MessiahCameraControls controls; } CameraContext;
static int camera_pair(void *context,uint8_t type,float distance,float angle) {
    CameraContext *c=context;
    return messiah_camera_pair(&c->camera,&c->controls,type,distance,angle);
}
static int camera_obstacle_fixture(void *context,const float start[3],const float end[3],
    MessiahCameraObstacleContact *out) {
    assert(start[0]==1 && start[1]==-53 && start[2]==3);
    assert(end[0]==5 && end[1]==7 && end[2]==9);
    *out=*(MessiahCameraObstacleContact *)context;return 0;
}
static void test_camera_obstacle(void) {
    const float desired[3]={1,2,3},reference[3]={1,2,3},offset[3]={4,5,6},target[3]={10,0,0};
    MessiahCameraObstacleContact contact={{10,20,30},{1,0,0},8,0,8};
    float corrected[3],adjusted[3];uint32_t flags;
    assert(!messiah_camera_obstacle_clearance(desired,reference,offset,target,0,1,
        camera_obstacle_fixture,NULL,&contact,corrected,adjusted,&flags));
    assert(flags==8 && !memcmp(corrected,contact.position,sizeof corrected) && adjusted[0]==8);
    contact.fraction=.25f;
    assert(!messiah_camera_obstacle_clearance(desired,reference,offset,target,0,1,
        camera_obstacle_fixture,NULL,&contact,corrected,adjusted,&flags));
    assert(!memcmp(adjusted,target,sizeof adjusted));
    MessiahCameraMotion motion={0};memcpy(motion.target,adjusted,sizeof adjusted);
    MessiahCameraMotionControls controls={.interpolate=1,.fixed_smoothing=1};uint8_t snapped=99;
    assert(!messiah_camera_motion_step(&motion,corrected,target,reference,&controls,&snapped));
    assert(!snapped && motion.position[2]==5 && motion.target[0]==10);
}
static void test_camera_follow(void) {
    const float position[3]={10,20,30},euler[3]={0,0,0};
    const float orientation[12]={1,0,0,0,1,0,0,0,1,999,999,999};
    MessiahCameraState properties={0};MessiahCameraControls controls={0};
    assert(!messiah_camera_pair(&properties,&controls,15,-100,60));
    assert(!messiah_camera_pair(&properties,&controls,16,0,40));
    MessiahCameraFollow follow;
    assert(!messiah_camera_actor_follow(position,orientation,7,euler,&properties,&follow));
    assert(follow.reference[0]==10 && follow.reference[1]==70 && follow.reference[2]==30);
    assert(follow.position[0]==10 && follow.position[1]==80 && follow.position[2]==-70);
    assert(follow.target[0]==10 && follow.target[1]==60 && follow.target[2]==30);
    assert(follow.ground_clearance==67);
    /* Player turns subtract from residual angles before camera source update.
     * Consume that residual here before smoothing the desired position. */
    MessiahCameraOrbit orbit={{0,2048,0},17};
    assert(!messiah_camera_orbit(position,0x20000,0,0,&orbit,follow.position));
    assert(orbit.angles[1]==1024 && orbit.factor==17);
    assert(fabsf(follow.position[0]+90)<0.001f && fabsf(follow.position[2]-30)<0.001f);
    assert(follow.target[0]==10 && follow.target[1]==60 && follow.target[2]==30);
    MessiahCameraMotion motion={0};MessiahCameraMotionControls motion_controls={0};uint8_t snapped;
    assert(!messiah_camera_motion_step(&motion,follow.position,follow.target,follow.reference,&motion_controls,&snapped));
    assert(snapped && !memcmp(motion.position,follow.position,sizeof motion.position));
    float view[12],up[3]={0,1,0};
    assert(!messiah_camera_view(motion.position,motion.target,up,view));
    MessiahCameraFollow saved=follow;properties.valid=0;
    assert(messiah_camera_actor_follow(position,orientation,7,euler,&properties,&follow)==-1);
    assert(!memcmp(&follow,&saved,sizeof saved));
}
static void test_camera_path(void) {
    const MessiahCameraKey keys[2]={{.time=10,.position={0,0,0}},
        {.time=20,.position={100,200,300}}};
    float out[3];
    assert(!messiah_camera_path_sample(keys,2,15,out));
    assert(out[0]==50 && out[1]==100 && out[2]==150);
    assert(!messiah_camera_path_sample(keys,2,9,out));
    assert(out[0]==100 && out[1]==200 && out[2]==300);
    assert(!messiah_camera_path_sample(keys,2,10,out) && out[0]==0);
    assert(!messiah_camera_path_sample(keys,2,20,out) && out[0]==100);
    assert(!messiah_camera_path_sample(keys,1,NAN,out) && out[0]==0);
    float saved[3];memcpy(saved,out,sizeof out);
    assert(messiah_camera_path_sample(keys,2,NAN,out)==-1 && !memcmp(saved,out,sizeof out));
    assert(messiah_camera_path_sample(keys,0,0,out)==-1 && !memcmp(saved,out,sizeof out));
}
static void test_camera_motion(void) {
    MessiahCameraMotion motion={0};
    MessiahCameraMotionControls controls={.interpolate=1,.fixed_smoothing=1};
    const float desired[3]={60,0,0},target[3]={60,0,60},reference[3]={0,0,0},up[3]={0,1,0};
    uint8_t snapped=99;float view[12];
    assert(!messiah_camera_motion_step(&motion,desired,target,reference,&controls,&snapped));
    assert(!snapped && motion.position[0]==10 && motion.target[0]==10 && motion.target[2]==10);
    assert(!messiah_camera_view(motion.position,motion.target,up,view));
    assert(view[8]==1 && view[9]==10 && view[11]==0);
    controls.interpolate=0;
    assert(!messiah_camera_motion_step(&motion,desired,target,reference,&controls,&snapped));
    assert(snapped==1 && !memcmp(motion.position,desired,sizeof desired) && !memcmp(motion.target,target,sizeof target));
    MessiahCameraMotion saved=motion;snapped=99;
    assert(messiah_camera_motion_step(&motion,NULL,target,reference,&controls,&snapped)==-1);
    assert(!memcmp(&motion,&saved,sizeof saved) && snapped==99);
}
static void test_camera_pairs(void) {
    uint8_t data[136]={0};data[56]=1;data[75]=255;data[88]=1;
    data[104]=15;data[108]=250;data[112]=70;
    uint8_t records[32];MessiahCommandLinks links;MessiahCmpCommand command;MessiahCmpSpan operation;
    MessiahCmpProgram program={records,&links,&command,&operation,1,1,0,0,{0,0}};
    assert(!messiah_cmp_load_program(data,sizeof data,0,&program));
    CameraContext c={0};c.controls.interpolate=1;c.controls.override_enabled=1;c.controls.override_distance=12;
    c.camera.current_distance=77;c.camera.current_angle=33;
    MessiahMutableScalarScope scope={0};MessiahScalarRun report;size_t budget=100;
    MessiahScriptCalls calls={.context=&c,.max_call_depth=1,.camera_pair=camera_pair};
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(c.camera.distance==250 && c.camera.angle==70 && c.camera.current_distance==77 && c.camera.current_angle==33);
    assert(c.camera.valid==MESSIAH_CAMERA_PAIR && c.controls.override_distance==250);
    MessiahCameraState unknown=c.camera;
    assert(messiah_camera_interpolate_properties(&c.camera,1)==-1 && !memcmp(&unknown,&c.camera,sizeof unknown));
    data[104]=16;c.controls.interpolate=0;budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(c.camera.target_distance==250 && c.camera.target_angle==70 && c.camera.current_target_distance==250 && c.camera.current_target_angle==70);
    assert(c.camera.current_distance==77 && c.controls.override_distance==250);
    CameraContext before=c;float distance=17,angle=19;
    data[105]=2; /* Missing second local; first output must remain unpublished. */
    assert(messiah_script_camera_pair_decode(data+104,32,NULL,&distance,&angle)==-1 && distance==17 && angle==19);
    budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1 && !memcmp(&before,&c,sizeof c));
    data[105]=0;data[112]=0;data[113]=128;
    assert(!messiah_script_camera_pair_decode(data+104,32,NULL,&distance,&angle) && angle==-32768);
    calls.camera_pair=NULL;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1 && !memcmp(&before,&c,sizeof c));
    assert(messiah_camera_pair(&c.camera,NULL,15,1,2)==-1 && !memcmp(&before,&c,sizeof c));
    assert(messiah_camera_pair(&c.camera,&c.controls,38,1,2)==-1 && !memcmp(&before,&c,sizeof c));
    c.controls.override_distance=0;
    assert(!messiah_camera_pair(&c.camera,&c.controls,15,123,45) && c.controls.override_distance==0 && c.camera.current_distance==123);
    c.controls.interpolate=1;calls.camera_pair=camera_pair;
    data[104]=15;data[108]=203;data[112]=85;data[113]=0;budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(!messiah_camera_interpolate_properties(&c.camera,1));
    assert(c.camera.current_distance==133 && c.camera.current_angle==50);
    assert(c.camera.current_target_distance==250 && c.camera.current_target_angle==70);
    MessiahCameraState saved=c.camera;
    assert(!messiah_camera_interpolate_properties(&c.camera,0) && !memcmp(&saved,&c.camera,sizeof saved));
    assert(messiah_camera_interpolate_properties(NULL,1)==-1);
}
typedef struct { MessiahActorVariables variables;MessiahActorPosition position; } VectorContext;
static int vector_copy(void *context,const uint8_t *op,size_t size,const MessiahMutableScalarScope *scope) {
    VectorContext *v=context;
    return messiah_vector_operation(op,size,&v->variables,NULL,scope->parameters,scope->parameter_count,&v->position);
}
static void test_vectors(void) {
    uint8_t table[28]={0};table[2]=2;table[4]=16;table[10]=1;
    VectorContext v={{table,sizeof table,2,sizeof table},{{{1,2,3}},1}};
    uint8_t data[136]={0};data[56]=1;data[75]=255;data[88]=1;data[104]=18;data[114]=15;
    uint8_t records[32];MessiahCommandLinks links;MessiahCmpCommand command;MessiahCmpSpan operation;
    MessiahCmpProgram program={records,&links,&command,&operation,1,1,0,0,{0,0}};
    assert(!messiah_cmp_load_program(data,sizeof data,0,&program));
    MessiahMutableScalarScope scope={table,NULL,NULL,2,0,0};
    MessiahScriptCalls calls={.context=&v,.max_call_depth=1,.vector_operation=vector_copy};
    MessiahScalarRun report;size_t budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(!memcmp(table+16,v.position.positions[0],12));
    data[114]=26;data[108]=1;budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    float value;memcpy(&value,table+12,4);assert(value==2);
    uint8_t saved[28];memcpy(saved,table,28);data[114]=15;v.position.valid=0;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1);
    assert(!memcmp(saved,table,28));
    v.position.valid=1;table[4]=27;memcpy(saved,table,28);budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1);
    assert(!memcmp(saved,table,28));
    table[4]=16;uint8_t parameter[6]={0};scope.parameters=parameter;scope.parameter_count=1;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1);
}
static void test_trigger_activation(void) {
    MessiahTriggerNode nodes[3]={{1,0,2,0,0},{2,0,2,0,0},{SIZE_MAX,0,0,0,0}};
    MessiahTriggerAnimationLink links[3]={{0,1},{SIZE_MAX,1},{99,0}};
    MessiahTriggerAnimation animations[2]={{7,8,9},{10,11,12}},before[2];
    assert(!messiah_trigger_activate_chain(nodes,links,3,0,animations,2,65535,255,128,3));
    assert(animations[0].state==128 && animations[0].mode==255 && animations[0].frame==65535 && animations[1].frame==12);
    memcpy(before,animations,sizeof before);links[1].has_mesh=0;
    assert(messiah_trigger_activate_chain(nodes,links,3,0,animations,2,1,1,1,3)==-1 && !memcmp(before,animations,sizeof before));
    links[1].has_mesh=1;nodes[1].next=0;
    assert(messiah_trigger_activate_chain(nodes,links,3,0,animations,2,1,1,1,4)==-1 && !memcmp(before,animations,sizeof before));
    nodes[1].next=2;
    assert(messiah_trigger_activate_chain(nodes,links,3,0,animations,2,1,1,1,1)==-2 && !memcmp(before,animations,sizeof before));
    assert(!messiah_trigger_activate_chain(NULL,NULL,0,SIZE_MAX,NULL,0,1,1,1,0));
}
static void test_trigger_camera_nearest(void) {
    MessiahTriggerCameraPoint points[2]={{{-1,0,0},1},{{1,0,0},SIZE_MAX}};
    MessiahTriggerCameraControls controls={0};float position[3]={0},target[3]={4,5,6};
    assert(!messiah_trigger_camera_nearest(points,2,0,position,&controls,target,2));
    assert(controls.locked && target[0]==-1);
    controls.locked=0;points[0].position[0]=10000;points[0].next=SIZE_MAX;target[0]=4;
    assert(!messiah_trigger_camera_nearest(points,2,0,position,&controls,target,1) && target[0]==4 && controls.locked);
    controls.locked=0;points[0].next=0;
    assert(messiah_trigger_camera_nearest(points,2,0,position,&controls,target,3)==-1 && !controls.locked && target[0]==4);
    points[0].next=SIZE_MAX;
    assert(messiah_trigger_camera_nearest(points,2,0,position,&controls,target,0)==-2 && !controls.locked && target[0]==4);
    assert(!messiah_trigger_camera_nearest(NULL,0,SIZE_MAX,position,&controls,target,0) && controls.locked && target[0]==4);
}
static void test_trigger_camera(void) {
    MessiahTriggerNode nodes[2]={{SIZE_MAX,0,0x40,0,0},{SIZE_MAX,0,0x40,0,0}};
    MessiahTriggerPass state={0,1,SIZE_MAX,123.5,-456.5};
    MessiahTriggerCameraControls controls={0};
    assert(!messiah_trigger_camera_enter(nodes,2,0,&state,&controls,-5,-6));
    assert(state.camera_trigger==0 && nodes[0].saved_distance==123 && nodes[0].saved_height==65080);
    assert(state.camera_distance==-5 && state.camera_height==-6);
    assert(!messiah_trigger_camera_enter(nodes,2,1,&state,&controls,7,8));
    assert(state.camera_trigger==0 && !nodes[1].saved_distance && !nodes[1].saved_height);
    assert(!messiah_trigger_pass(1,nodes,2,SIZE_MAX,&state,NULL,NULL,0));
    assert(state.camera_trigger==SIZE_MAX && state.camera_distance==123 && state.camera_height==65080);
    MessiahTriggerPass before=state;controls.scene_camera_count=1;
    assert(messiah_trigger_camera_enter(nodes,2,0,&state,&controls,0,0)==-3 && !memcmp(&state,&before,sizeof state));
    controls.locked=1;
    assert(!messiah_trigger_camera_enter(nodes,2,0,&state,&controls,9,9) && !memcmp(&state,&before,sizeof state));
    controls.locked=0;controls.scene_camera_count=0;
    assert(messiah_trigger_camera_enter(nodes,2,2,&state,&controls,9,9)==-1 && !memcmp(&state,&before,sizeof state));
}
static void test_trigger_contact(void) {
    MessiahTriggerActor a={0};MessiahTriggerContact t={0};uint8_t hit=77;
    a.body_radius=1;t.radius=1;t.flags=0x5818;t.linked_animation_active=1;
    assert(!messiah_trigger_contact(&a,&t,1,&hit) && hit==1 && a.core_flags==0x2000000 && t.state==0x8000 && !a.actor_flags);
    t.flags|=0x2000;
    assert(!messiah_trigger_contact(&a,&t,1,&hit) && a.actor_flags==2);
    a.core_flags=0;a.actor_flags=0;t.state=0;t.flags=0x10;
    assert(!messiah_trigger_contact(&a,&t,1,&hit) && hit==1 && !a.core_flags && !t.state);
    t.flags=1;hit=77;MessiahTriggerActor saved_a=a;MessiahTriggerContact saved_t=t;
    assert(messiah_trigger_contact(&a,&t,1,&hit)==-3 && hit==77 && !memcmp(&a,&saved_a,sizeof a) && !memcmp(&t,&saved_t,sizeof t));
    t.flags=0x208;t.has_message=1;a.is_player=1;saved_a=a;saved_t=t;
    assert(messiah_trigger_contact(&a,&t,1,&hit)==-3 && hit==77 && !memcmp(&a,&saved_a,sizeof a) && !memcmp(&t,&saved_t,sizeof t));
    t.has_message=0;
    assert(!messiah_trigger_contact(&a,&t,1,&hit) && hit==1 && t.flags==8);
}
static int trigger_visit(void *context,size_t index,uint8_t *hit) {
    unsigned *calls=context;++*calls;*hit=index==0;return index==2?-9:0;
}
static void test_trigger_pass(void) {
    MessiahTriggerNode nodes[3]={{1,0xffff,2,0,0},{2,0xffff,2,0,0},{SIZE_MAX,0xffff,0,0,0}};
    MessiahTriggerPass state={0xffffffff,0,SIZE_MAX,1,2},before=state;
    unsigned calls=0;
    assert(messiah_trigger_pass(3,nodes,3,0,&state,trigger_visit,&calls,2)==-2);
    assert(!calls && nodes[0].state==0xffff && !memcmp(&state,&before,sizeof state));
    nodes[2].next=0;
    assert(messiah_trigger_pass(3,nodes,3,0,&state,trigger_visit,&calls,100)==-1 && !calls);
    nodes[2].next=SIZE_MAX;
    assert(messiah_trigger_pass(3,nodes,3,0,&state,trigger_visit,&calls,3)==-9);
    assert(calls==2 && nodes[0].state==0x7fff && nodes[1].state==0xffff && nodes[2].state==0x7fff);
    assert(state.actor_flags==0xffffdff9);
    before=state;
    assert(!messiah_trigger_pass(0,NULL,0,123,&state,NULL,NULL,0) && !memcmp(&state,&before,sizeof state));
}
static void test_trigger_sphere(void) {
    float position[3]={2,0,0},offset[3]={0,0,0},center[3]={0,0,0};uint8_t inside=77;
    assert(!messiah_trigger_sphere_test(position,offset,1,center,1,1,&inside) && !inside);
    offset[0]=-1;
    assert(!messiah_trigger_sphere_test(position,offset,1,center,1,1,&inside) && inside);
    assert(!messiah_trigger_sphere_test(position,offset,1,center,-3,1,&inside) && inside);
    assert(!messiah_trigger_sphere_test(position,offset,0,center,0,0,&inside) && inside);
    assert(!messiah_trigger_sphere_test(position,offset,1,center,NAN,1,&inside) && !inside);
    assert(!messiah_trigger_sphere_test(position,offset,1,center,NAN,0,&inside) && inside);
    inside=77;
    assert(messiah_trigger_sphere_test(NULL,offset,1,center,1,1,&inside)==-1 && inside==77);
}
typedef struct { unsigned calls;uint32_t flags;int status;float start[3],end[3]; } InteractionRayTest;
static int interaction_ray(void *context,uint64_t scene,int32_t kind,const float start[3],const float end[3],uint32_t *flags) {
    InteractionRayTest *c=context;assert(scene==123 && kind==1);++c->calls;
    memcpy(c->start,start,sizeof c->start);memcpy(c->end,end,sizeof c->end);
    *flags=c->flags;return c->status;
}
static void test_interaction_probe(void) {
    float position[3]={0},matrix[12]={0};
    MessiahInteractionCandidate candidate={.handle=2,.position={0,65,0},.type=16,.scene_present=1,.scene_enabled=1};
    MessiahInteractionProbe result={0},before=result;InteractionRayTest ray={0};
    assert(messiah_interaction_probe(&candidate,1,1,0,position,matrix,1,1,16,1,123,NULL,NULL,&result)==-3);
    assert(!memcmp(&result,&before,sizeof result));
    assert(!messiah_interaction_probe(&candidate,1,1,0,position,matrix,1,1,16,1,123,interaction_ray,&ray,&result));
    assert(ray.calls==1 && result.ready && result.selection.raised && ray.start[1]==65 && ray.end[1]==65);
    ray.flags=0x80000000u;
    assert(!messiah_interaction_probe(&candidate,1,1,0,position,matrix,1,1,16,1,123,interaction_ray,&ray,&result));
    assert(!result.ready && result.collision_flags==0x80000000u);
    before=result;ray.status=-7;
    assert(messiah_interaction_probe(&candidate,1,1,0,position,matrix,1,1,16,1,123,interaction_ray,&ray,&result)==-7);
    assert(!memcmp(&result,&before,sizeof result));
    candidate.scene_enabled=0;
    assert(!messiah_interaction_probe(&candidate,1,1,0,position,matrix,1,1,16,1,123,NULL,NULL,&result));
    assert(result.selection.selected==SIZE_MAX && !result.ready && !result.collision_flags && ray.calls==3);
}
static void test_interaction_selection(void) {
    float position[3]={0},matrix[12]={0};
    MessiahInteractionCandidate candidates[2]={0};
    for (unsigned i=0;i<2;++i) {
        candidates[i].handle=i+2;candidates[i].type=16;
        candidates[i].scene_present=candidates[i].scene_enabled=1;
        candidates[i].position[0]=120;
    }
    MessiahInteractionSelection result;
    assert(!messiah_interaction_select(candidates,2,1,0,position,matrix,1,0,16,2,&result));
    assert(result.selected==SIZE_MAX && result.distance_squared==14400);
    candidates[0].position[0]=candidates[1].position[0]=119;
    assert(!messiah_interaction_select(candidates,2,1,0,position,matrix,1,0,16,2,&result));
    assert(result.selected==0); /* strict tie retains first */
    candidates[0].position[0]=10;candidates[1].position[0]=0;candidates[1].position[1]=65;
    assert(!messiah_interaction_select(candidates,2,1,3,position,matrix,1,0,16,2,&result));
    assert(result.selected==0 && result.distance_squared==100 && result.raised==1);
    candidates[0].has_ai=1;candidates[0].ai_mask=2;candidates[1].scene_enabled=0;
    assert(!messiah_interaction_select(candidates,2,1,0,position,matrix,1,0,16,2,&result));
    assert(result.selected==SIZE_MAX);
    assert(!messiah_interaction_select(candidates,2,1,0,position,matrix,1,1,16,2,&result) && result.selected==0);
    MessiahInteractionSelection before=result;
    assert(messiah_interaction_select(candidates,2,1,0,position,matrix,1,1,16,1,&result)==-2);
    assert(!memcmp(&before,&result,sizeof result));
    matrix[0]=NAN;
    assert(messiah_interaction_select(candidates,2,1,0,position,matrix,1,1,16,2,&result)==-1);
    assert(!memcmp(&before,&result,sizeof result));
}
static void test_script_flags(void) {
    MessiahGameState game={0},before=game;int32_t value=77;
    assert(messiah_game_query(&game,103,1,&value)==-1 && value==77);
    assert(messiah_game_script_flag(&game,8,1)==-1 && !memcmp(&game,&before,sizeof game));
    assert(!messiah_game_script_flag(&game,0,1) && !memcmp(&game,&before,sizeof game));
    assert(!messiah_game_script_flags_set(&game,0x80000001u));
    assert(!messiah_game_query(&game,103,-1,&value) && value==(-2147483647));
    assert(!messiah_game_query(&game,103,0,&value) && value==0);
    assert(!messiah_game_query(&game,103,32,&value) && value==32);
    assert(!messiah_game_query(&game,103,63,&value) && value==63);
    assert(!messiah_game_query(&game,103,1,&value) && value==0 && game.script_flags==0x80000001u);
    assert(!messiah_game_script_flag(&game,8,-31) && game.last_script_flag==-31);
    assert(!messiah_game_query(&game,103,1,&value) && value==1);
    assert(!messiah_game_script_flag(&game,38,33) && game.script_flags==0x80000001u && game.last_script_flag==-31);
}
static void test_script_random(void) {
    MessiahGameState game={0};int32_t value=123;uint32_t seed[3]={1,2,3};
    assert(messiah_game_random_query(&game,&value)==-1 && value==123);
    assert(!messiah_game_random_set(&game,seed));
    MessiahGameState before=game;
    assert(messiah_game_random_query(&game,NULL)==-1 && !memcmp(&game,&before,sizeof game));
    assert(!messiah_game_random_query(&game,&value) && value==0);
    assert(game.script_random[0]==2 && game.script_random[1]==1 && game.script_random[2]==6);
    assert(!messiah_game_random_set(&game,seed) && !memcmp(&game,&before,sizeof game));
    {
        uint8_t op[32]={17,1},local[8]={0};local[2]=1;op[10]=31;
        float amplitude=4096;memcpy(op+4,&amplitude,4);
        MessiahMutableScalarScope scope={local,NULL,NULL,1,0,0};
        assert(!messiah_scalar_random_operation(op,32,&scope,game.script_random));
        float result;memcpy(&result,local+4,4);assert(result==-2048);
        assert(game.script_random[0]==2 && game.script_random[1]==1 && game.script_random[2]==6);
        uint32_t saved_random[3];memcpy(saved_random,game.script_random,sizeof saved_random);
        uint8_t saved_local[8];memcpy(saved_local,local,8);op[8]=1;
        assert(messiah_scalar_random_operation(op,32,&scope,game.script_random)==-1);
        assert(!memcmp(saved_random,game.script_random,sizeof saved_random) && !memcmp(saved_local,local,8));
        op[8]=0;op[1]=3;amplitude=99;memcpy(op+4,&amplitude,4);
        assert(messiah_scalar_random_operation(op,32,&scope,game.script_random)==-1);
        assert(!memcmp(saved_random,game.script_random,sizeof saved_random) && !memcmp(saved_local,local,8));
    }

}
static void test_camera_override(void) {
    MessiahGameState game={0};int32_t value=99;
    assert(messiah_game_query(&game,79,-1,&value)==-1 && value==99);
    assert(!messiah_game_counter_set(&game,123));
    for (unsigned i=0;i<256;++i) {
        assert(!messiah_game_camera_override_set(&game,(uint8_t)i));
        MessiahGameState before=game;
        assert(!messiah_game_query(&game,79,0,&value));
        assert(value==(i<128?(int32_t)i:(int32_t)i-256));
        assert(game.counter==123 && !memcmp(&before,&game,sizeof game));
    }
}
static void test_level_index(void) {
    MessiahGameState level={0};int32_t value=77;
    assert(messiah_game_query(&level,27,20,&value)==-1 && value==77);
    assert(!messiah_game_level_index_set(&level,UINT32_MAX));
    assert(!messiah_game_query(&level,27,20,&value) && value==-1);
    assert(!(level.valid&MESSIAH_GAME_SCRIPT_FLAGS));
    assert(!messiah_game_level_index_initialize(&level,-128));
    assert(level.level_index==0xffffff80u && level.script_flags==1);
    assert(!messiah_game_script_flag(&level,36,20));
    assert(!messiah_game_query(&level,27,-1,&value) && value==-128);
    assert(!messiah_game_level_index_set(&level,20) && level.script_flags==0x100001);
}
static void test_ai_aim(void) {
    float pos[3]={0},matrix[12]={0};matrix[8]=1;
    MessiahAIAimCandidate first={{0,2,10},1},last={{10,4,0},2};
    const MessiahAIAimCandidate *contacts[]={&first,NULL,&last};
    MessiahAIAim state={{9,8,7},6};
    assert(!messiah_ai_aim(0,NULL,NULL,NULL,0,NULL,99,0,0,&state));
    assert(state.angle==0 && state.position[0]==9);
    assert(!messiah_ai_aim(1,NULL,NULL,&first,123,NULL,99,0,0,&state));
    assert(state.angle==123 && state.position[1]==2);
    MessiahAIAim before=state;
    assert(messiah_ai_aim(1,pos,matrix,NULL,0,contacts,3,3,2,&state)==-2);
    assert(!memcmp(&before,&state,sizeof state));
    assert(!messiah_ai_aim(1,pos,matrix,NULL,0,contacts,3,3,3,&state));
    assert(state.position[0]==10 && state.position[1]==4);
    assert(!messiah_ai_aim(1,pos,matrix,NULL,0,contacts,3,1,3,&state));
    assert(state.position[0]==0 && state.position[1]==2);
    before=state;matrix[5]=NAN;
    assert(messiah_ai_aim(1,pos,matrix,NULL,0,contacts,3,3,3,&state)==-1);
    assert(!memcmp(&before,&state,sizeof state));
}
static void test_rotation_scale(void) {
    MessiahModelRotation entries[3]={0};entries[0].node=22;entries[1].node=22;entries[2].node=1;
    entries[0].angles[0]=2;entries[1].angles[0]=9;
    MessiahModelRotations list={entries,3,3};uint8_t op[32]={22};op[2]=22;
    float factor=0.5f;memcpy(op+4,&factor,4);
    assert(!messiah_model_rotations_scale(&list,op,32,NULL,3));
    assert(list.count==3 && entries[0].angles[0]==1 && entries[1].angles[0]==9);
    assert(!messiah_model_rotations_scale(&list,op,32,NULL,3));
    assert(list.count==2 && entries[0].angles[0]==9 && entries[1].node==1);
    MessiahModelRotation before[3];memcpy(before,entries,sizeof before);
    assert(messiah_model_rotations_scale(&list,op,32,NULL,0)==-2);
    assert(!memcmp(before,entries,sizeof before));
    op[1]=1; /* Invalid factor reference is not read when node is absent. */
    op[2]=99;assert(!messiah_model_rotations_scale(&list,op,32,NULL,3));
    op[2]=22;assert(messiah_model_rotations_scale(&list,op,32,NULL,3)==-1);
    assert(!memcmp(before,entries,sizeof before));
    list.count=0;op[1]=255;assert(!messiah_model_rotations_scale(&list,op,32,NULL,0));
}
static void test_frame_query(void) {
    int32_t value=99;uint32_t linked=0x8000abcd;
    assert(messiah_animation_frame_query(0,0,NULL,&value)==-1 && value==99);
    assert(!messiah_animation_frame_query(0,0x7fff0000,&linked,&value) && value==-32768);
    for (uint32_t high=0;high<=65535;++high) {
        uint32_t phase=(high<<16)|0xfedc;
        assert(!messiah_animation_frame_query(1,phase,NULL,&value));
        assert(value==(high<32768?(int32_t)high:(int32_t)high-65536));
    }
}
static int accept_frame(void *context,uint32_t phase) {
    *(uint32_t *)context=phase;return 0;
}
static void test_set_frame(void) {
    uint8_t data[136]={0};data[56]=1;data[75]=255;data[88]=1;data[104]=28;data[108]=11;
    uint8_t records[32];MessiahCommandLinks links;MessiahCmpCommand command;MessiahCmpSpan operation;
    MessiahCmpProgram program={records,&links,&command,&operation,1,1,0,0,{0,0}};
    assert(!messiah_cmp_load_program(data,sizeof data,0,&program));
    uint32_t phase=123;MessiahMutableScalarScope scope={0};MessiahScalarRun report;size_t budget=100;
    MessiahScriptCalls calls={.context=&phase,.max_call_depth=1,.set_frame=accept_frame};
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(phase==11u<<16 && report.operations==1);
    calls.set_frame=NULL;budget=100;phase=123;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(phase==123 && report.operations==0);
    assert(messiah_script_set_frame_decode(data+104,31,NULL,&phase));assert(phase==123);
    int32_t negative=-1;memcpy(data+108,&negative,4);
    assert(!messiah_script_set_frame_decode(data+104,32,NULL,&phase));assert(phase==0xffff0000u);
    data[105]=1;phase=123;
    assert(messiah_script_set_frame_decode(data+104,32,NULL,&phase));assert(phase==123);
}
static void test_velocity_add(void) {
    uint8_t op[32]={6};float x=1,y=-2,z=3,velocity[3]={4,5,6};
    memcpy(op+4,&x,4);memcpy(op+12,&y,4);memcpy(op+16,&z,4);
    assert(!messiah_script_velocity_add(op,sizeof op,NULL,velocity));
    assert(velocity[0]==5 && velocity[1]==3 && velocity[2]==9);
    op[1]=4;float before[3];memcpy(before,velocity,sizeof before);
    assert(messiah_script_velocity_add(op,sizeof op,NULL,velocity)==-1);
    assert(!memcmp(before,velocity,sizeof before));
}
static void test_rotation_add(void) {
    uint8_t op[32]={12};int32_t x=90;int16_t y=-45,z=1;
    memcpy(op+4,&x,4);memcpy(op+8,&y,2);memcpy(op+10,&z,2);
    float angles[3]={1,2,3};assert(!messiah_script_rotation_add(op,32,NULL,angles));
    assert(angles[0]==91 && angles[1]==-43 && angles[2]==4);
    op[1]=4;assert(messiah_script_rotation_add(op,32,NULL,angles)==-1);
    assert(angles[0]==181 && angles[1]==-88 && angles[2]==4);
}
static void test_apply_rotation(void) {
    float delta[3]={0},orientation[12]={1,0,0,0,1,0,0,0,1,10,20,30},alternate[12]={0};
    uint16_t flags=0;float before[12];memcpy(before,orientation,sizeof before);
    assert(!messiah_pose_apply_rotation(0,NULL,delta,NULL,NULL,1,NULL));
    delta[1]=1024;
    assert(messiah_pose_apply_rotation(0,&flags,delta,orientation,alternate,1,NULL)==-1);
    assert(delta[1]==1024 && !memcmp(before,orientation,sizeof before));
    assert(!messiah_pose_apply_rotation(0x20,&flags,delta,orientation,alternate,0,NULL));
    assert(flags==0x10 && delta[1]==0 && !memcmp(before,orientation,sizeof before));
    assert(alternate[9]==10 && alternate[10]==20 && alternate[11]==30);
    assert(memcmp(alternate,orientation,9*sizeof(float)));
    delta[1]=1024;alternate[9]=99;
    assert(!messiah_pose_apply_rotation(0x20,&flags,delta,orientation,alternate,0,NULL));
    assert(alternate[9]==10 && alternate[0]<-0.999f);
}
static int capture_attached(void *context,uint8_t mode) {
    *(unsigned *)context=mode;return 0;
}
static int count_collision_buffer_clears(void *context) {
    ++*(unsigned *)context;
    return 0;
}
static void test_attached_dispatch(void) {
    uint8_t data[136]={0};data[56]=1;data[75]=255;data[88]=1;data[104]=4;
    data[108]=1;data[113]=255;
    uint8_t records[32];MessiahCommandLinks links;MessiahCmpCommand command;MessiahCmpSpan operation;
    MessiahCmpProgram program={records,&links,&command,&operation,1,1,0,0,{0,0}};
    assert(!messiah_cmp_load_program(data,sizeof data,0,&program));
    data[105]=255; /* Set ignored runtime flags after loading the fixed-size fixture. */
    unsigned captured=999;MessiahScriptCalls calls={.context=&captured,.max_call_depth=1,.attached_actors=capture_attached};
    MessiahMutableScalarScope scope={0};MessiahScalarRun report;size_t budget;
    for (unsigned mode=0;mode<256;++mode) {
        data[112]=(uint8_t)mode;budget=100;captured=999;
        assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
        assert(captured==mode && report.operations==1);
    }
    calls.attached_actors=NULL;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1);
    data[108]=122;budget=100;captured=0;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report)==-1);
    calls.clear_collision_buffers=count_collision_buffer_clears;budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(captured==1 && report.operations==1);
}
typedef struct { unsigned calls;uint32_t contacts;int error; } OffsetTest;
static int offset_collision(void *context,const float start[3],const float end[3],
    float response[3],uint32_t *contacts) {
    OffsetTest *test=context;++test->calls;
    assert(start[0]==11 && start[1]==22 && start[2]==33);
    assert(end[0]==101 && end[1]==202 && end[2]==300);
    response[0]=40;response[1]=50;response[2]=60;
    *contacts=test->contacts;return test->error;
}
static void test_offset_change(void) {
    float identity[12]={1,0,0,0,1,0,0,0,1,99,88,77};
    float offset[3]={1,2,3},previous[3]={10,20,30},current[3]={100,200,300},delta[3]={0,0,-3};
    OffsetTest test={0,0,-2};
    assert(messiah_pose_offset_change(offset,previous,current,delta,identity,identity,offset_collision,&test)==-2);
    assert(offset[2]==3 && previous[2]==30 && current[2]==300);
    test.error=0;
    assert(!messiah_pose_offset_change(offset,previous,current,delta,identity,identity,offset_collision,&test));
    assert(offset[2]==0 && previous[2]==30 && current[2]==300);
    offset[2]=3;test.contacts=1;
    assert(!messiah_pose_offset_change(offset,previous,current,delta,identity,identity,offset_collision,&test));
    assert(offset[2]==0 && previous[0]==39 && previous[1]==48 && previous[2]==60);
    assert(!memcmp(previous,current,sizeof previous) && test.calls==3);
    delta[0]=NAN;
    assert(messiah_pose_offset_change(offset,previous,current,delta,identity,identity,offset_collision,&test)==-1);
    assert(test.calls==3 && previous[0]==39 && offset[0]==1);
}
static void test_spawn_request(void) {
    uint8_t op[32]={1};op[2]=0xfe;op[3]=0xff;op[8]=1;
    setfloat(op+4,1);setfloat(op+12,2);setfloat(op+16,3);
    float extra[3]={10,20,30},matrix[12]={1,0,0,0,1,0,0,0,1,100,200,300};
    MessiahScriptSpawnRequest out={0};
    assert(!messiah_script_spawn_request(op,32,NULL,extra,matrix,0,0,0,&out));
    assert(out.actor_id==-2 && out.attach==1 && out.position[0]==111 && out.position[1]==222 && out.position[2]==333);
    assert(!messiah_script_spawn_request(op,32,NULL,extra,NULL,1,0,0,&out));
    assert(out.position[0]==11 && out.position[2]==33);
    assert(!messiah_script_spawn_request(op,32,NULL,extra,NULL,1,1,-1,&out));
    MessiahScriptSpawnRequest before=out;
    assert(messiah_script_spawn_request(op,32,NULL,extra,NULL,1,0,-1,&out)==-1);
    assert(!memcmp(&before,&out,sizeof out));
    op[10]=1;
    assert(!messiah_script_spawn_request(op,32,NULL,extra,NULL,0,0,-1,&out));
    op[1]=1;before=out;
    assert(messiah_script_spawn_request(op,32,NULL,extra,NULL,0,0,-1,&out)==-1);
    assert(!memcmp(&before,&out,sizeof out));
    op[1]=0;extra[0]=NAN;
    assert(messiah_script_spawn_request(op,32,NULL,extra,NULL,0,0,-1,&out)==-1);
    assert(!memcmp(&before,&out,sizeof out));
}
typedef struct { unsigned calls;int status;int32_t delay; } TimedCreateTest;
static int timed_create(void *context,int32_t *delay) {
    TimedCreateTest *test=context;++test->calls;*delay=test->delay;return test->status;
}
static void test_timed_create(void) {
    MessiahAITimer entry={7,5};MessiahAITimers timers={&entry,1,1};uint32_t flags=0xffffffff;
    TimedCreateTest test={0,0,0};
    assert(!messiah_actor_timed_create(&timers,7,5,&flags,NULL,NULL));
    assert(flags==0xfbffffff && entry.deadline==5);
    assert(messiah_actor_timed_create(&timers,8,6,&flags,timed_create,&test)==-2 && !test.calls);
    assert(messiah_actor_timed_create(&timers,7,6,&flags,NULL,NULL)==-4 && entry.deadline==5);
    test.status=-3;
    assert(messiah_actor_timed_create(&timers,7,6,&flags,timed_create,&test)==-3);
    assert(entry.deadline==5 && flags==0xfbffffff && test.calls==1);
    test.status=0;
    assert(!messiah_actor_timed_create(&timers,7,6,&flags,timed_create,&test));
    assert(entry.deadline==6 && flags==0xfbffffff && test.calls==2);
    test.delay=-128;
    assert(!messiah_actor_timed_create(&timers,7,7,&flags,timed_create,&test));
    assert(entry.deadline==-121 && flags==0xffffffff && test.calls==3);
    test.delay=0;entry.deadline=-1;
    assert(!messiah_actor_timed_create(&timers,7,0,&flags,timed_create,&test));
    assert(flags==0xffffffff && entry.deadline==0); /* Zero creation does not clear a prior bit. */
    entry.deadline=INT32_MIN;
    assert(!messiah_actor_timed_create(&timers,7,UINT32_C(0x80000000),&flags,NULL,NULL));
    assert(flags==0xfbffffff); /* Signed equality skips. */
}
static void test_particle_request(void) {
    uint8_t bytes[48]={0},op[32]={29,1};bytes[2]=2;bytes[4]=24;
    bytes[10]=5;bytes[12]=36;bytes[18]=1;
    MessiahActorVariables vars={bytes,sizeof bytes,3,sizeof bytes};
    op[2]=1;op[4]=41;op[16]=3;memset(op+12,255,4);
    for (unsigned i=0;i<6;++i) setfloat(bytes+24+i*4,(float)i+1);
    MessiahScriptParticle out;
    assert(!messiah_script_particle_decode(op,32,&vars,NULL,NULL,0,&out));
    assert(out.template_index==41 && out.override_value==-1 && out.transform_selector==0 && out.mode==3);
    assert(out.vectors[0][0]==1 && out.vectors[1][2]==6);
    op[1]=5;memset(op+12,0,4);op[12]=2;setfloat(bytes+20,-9.75f);
    assert(!messiah_script_particle_decode(op,32,&vars,NULL,NULL,0,&out));
    assert(out.override_value==-9);
    MessiahScriptParticle before=out;op[2]=3;
    assert(messiah_script_particle_decode(op,32,&vars,NULL,NULL,0,&out)==-1);
    assert(!memcmp(&before,&out,sizeof out));
}
static void test_vector_angle(void) {
    uint8_t bytes[24]={0},op[32]={18,1};bytes[2]=2;bytes[4]=8;op[10]=33;
    MessiahActorVariables vars={bytes,sizeof bytes,1,sizeof bytes};
    setfloat(op+4,20);
    assert(!messiah_vector_operation(op,32,&vars,NULL,NULL,0,NULL));
    float v[3];memcpy(v,bytes+8,sizeof v);
    assert(v[0]==0 && signbit(v[0]) && v[1]==0 && !signbit(v[1]) && v[2]==20);
    op[2]=0;op[3]=4; /* Quarter turn in original4096-unit circle. */
    assert(!messiah_vector_operation(op,32,&vars,NULL,NULL,0,NULL));
    memcpy(v,bytes+8,sizeof v);assert(v[0]==-20 && v[1]==0 && fabsf(v[2])<1e-6f);
    uint8_t before[24];memcpy(before,bytes,sizeof bytes);op[1]=3;op[2]=1;op[3]=0;
    assert(messiah_vector_operation(op,32,&vars,NULL,NULL,0,NULL)==-1);
    assert(!memcmp(before,bytes,sizeof bytes));
}
static void test_vector_copy_add(void) {
    uint8_t bytes[32]={0},op[32]={18,3};bytes[2]=2;bytes[4]=16;bytes[10]=5;bytes[12]=20;
    MessiahActorVariables vars={bytes,sizeof bytes,2,sizeof bytes};op[8]=1;op[10]=32;
    for (unsigned i=0;i<4;++i) setfloat(bytes+16+i*4,(float)i+1);
    assert(!messiah_vector_operation(op,32,&vars,NULL,NULL,0,NULL));
    float values[4];memcpy(values,bytes+16,sizeof values);
    assert(values[0]==1 && values[1]==1 && values[2]==1 && values[3]==1);
    for (unsigned i=0;i<4;++i) setfloat(bytes+16+i*4,(float)i+1);
    op[10]=10;
    assert(!messiah_vector_operation(op,32,&vars,NULL,NULL,0,NULL));
    memcpy(values,bytes+16,sizeof values);
    assert(values[0]==1 && values[1]==3 && values[2]==6 && values[3]==10);
    uint8_t before[32];memcpy(before,bytes,sizeof bytes);op[2]=2;
    assert(messiah_vector_operation(op,32,&vars,NULL,NULL,0,NULL)==-1);
    assert(!memcmp(before,bytes,sizeof bytes));
}
static void test_particle_visibility(void) {
    float position[3]={0,0,0};float camera[5][4]={{0,0,0,1},{0,0,0,1},{0,0,0,1},{0,0,0,1},{0,0,0,-2}};
    float scene[4][4]={{0,0,0,1},{0,0,0,1},{0,0,0,1},{0,0,0,1}};int8_t visible=99;
    assert(!messiah_particle_visibility(position,2,camera,NULL,&visible) && !visible);
    assert(!messiah_particle_visibility(position,2,camera,scene,&visible) && visible);
    scene[3][3]=-2;
    assert(!messiah_particle_visibility(position,2,camera,scene,&visible) && !visible);
    scene[3][3]=NAN;
    assert(!messiah_particle_visibility(position,2,camera,scene,&visible) && !visible);
    scene[3][3]=1;
    assert(!messiah_particle_visibility(position,NAN,camera,scene,&visible) && !visible);
    visible=99;
    assert(messiah_particle_visibility(NULL,2,camera,scene,&visible)==-1 && visible==99);
}
static void test_particle_template_image(void) {
    uint8_t record[516]={0},before[516];record[0xd0]=26;record[0xf2]=7;
    MessiahParticleImageBinding source={123,456,0x42,99};
    memcpy(before,record,516);
    assert(messiah_particle_template_image(record,516,0,NULL)==-3);
    assert(!memcmp(record,before,516));
    assert(!messiah_particle_template_image(record,516,0,&source));
    assert(record[0xd2]==1 && record[0xd3]==7 && record[0xd4]==0x42 && record[0x104]==99);
    source.flags=0x30;source.radius=88;
    assert(!messiah_particle_template_image(record,516,789,&source));
    assert(record[0x104]==99 && record[0xd4]==0x42); /* Warm path ignores new flags/radius. */
    assert(messiah_particle_template_image(record,516,0,&source)==1);
    assert(record[0xd4]==0x30 && record[0x104]==99); /* Rejection keeps original partial writes. */
    memset(record,0,516);record[0xd0]=26;record[0xf2]=9;source.header=0;
    assert(messiah_particle_template_image(record,516,0,&source)==1);
    assert(record[0xd2]==1 && record[0xd3]==9 && !record[0x1f4]);
    record[0xce]=1;record[0xd2]=0;memcpy(before,record,516);
    assert(messiah_particle_template_image(record,516,0,&source)==-2);
    assert(!memcmp(record,before,516));
}
static void test_particle_template_script(void) {
    uint8_t record[516]={0},before[516];
    MessiahParticleScriptBinding source={123,456,3};
    memcpy(before,record,516);
    assert(messiah_particle_template_script(record,516,7,NULL)==-2);
    assert(!memcmp(record,before,516));
    assert(!messiah_particle_template_script(record,516,7,&source));
    memcpy(before,record,516);source.variables=99;source.count=4;
    assert(!messiah_particle_template_script(record,516,7,&source));
    assert(!memcmp(record,before,516)); /* Live program cache ignores new source. */
    assert(!messiah_particle_template_script(record,516,-1,NULL));
    assert(record[0x152]==255 && record[0x153]==255);
    assert(!memcmp(record+0x184,(uint8_t[4]){0},4));
    assert(record[0x180]==123 && record[0x17c]==3); /* Source metadata persists. */
    assert(!messiah_particle_template_script(record,516,7,&source));
    assert(record[0x180]==99 && record[0x17c]==4);
    source.program=0;
    assert(!messiah_particle_template_script(record,516,8,&source));
    assert(messiah_particle_template_script(record,516,8,NULL)==-2);
    memcpy(before,record,516);source.count=32768;
    assert(messiah_particle_template_script(record,516,8,&source)==-1);
    assert(messiah_particle_template_script(record,516,65543,&source)==-1);
    assert(!memcmp(record,before,516));
}
static void test_particle_identity(void) {
    uint8_t record[516];memset(record,0xa5,516);
    MessiahParticleIdentity identity={11,22,33,44,55,-1,66,77};
    assert(!messiah_particle_init_identity(record,516,&identity));
    assert(record[0]==11 && record[0x10]==22 && record[0x14]==33 && record[0x200]==44);
    assert(!record[0x100] && record[0x101]==77 && record[0x102]==66 && !record[0x103]);
    assert(!memcmp(record+0x180,(uint8_t[8]){0},8));
    record[0x184]=99;identity.override_value=7;
    assert(!messiah_particle_init_identity(record,516,&identity));
    assert(record[0x180]==55 && record[0x184]==99);
    uint8_t saved[516];memcpy(saved,record,516);
    assert(messiah_particle_init_identity(record,515,&identity)==-1);
    assert(!memcmp(saved,record,516));
}
static void test_particle_entry_gate(void) {
    assert(messiah_particle_scene_gate(0,1,1,1)==2);
    assert(messiah_particle_scene_gate(1,0,1,1)==2);
    assert(messiah_particle_scene_gate(1,1,0,1)==2);
    assert(messiah_particle_scene_gate(1,1,1,0)==3);
    assert(!messiah_particle_scene_gate(1,255,255,255));
    uint8_t record[516]={0};record[0x15c]=2;record[0x18c]=1;
    assert(messiah_particle_entry_gate(record,516,0,2,1)==2);
    assert(messiah_particle_entry_gate(record,516,1,2,1)==1);
    assert(!messiah_particle_entry_gate(record,516,1,2,0));
    assert(!messiah_particle_entry_gate(record,516,0,NAN,NAN));
    record[0x15c]=3;
    assert(!messiah_particle_entry_gate(record,516,0,INFINITY,-0.0f));
    record[0x15c]=record[0x15d]=255;
    assert(messiah_particle_entry_gate(record,516,0,2,0)==2);
    assert(messiah_particle_entry_gate(record,515,0,0,0)==-1);
}
static void test_particle_vectors(void) {
    uint8_t record[516]={0};
    float p[3]={1,2,3},d[3]={4,5,6};
    float m[12]={0,1,0,-1,0,0,0,0,1,10,20,30};
    record[0xcd]=1;setfloat(record+0x134,9);
    assert(!messiah_particle_init_vectors(record,516,p,d,m));
    float out[3];memcpy(out,record+0x54,12);
    assert(out[0]==8 && out[1]==21 && out[2]==33);
    memcpy(out,record+0x78,12);assert(out[0]==-5 && out[1]==4 && out[2]==6);
    assert(!memcmp(record+0x48,record+0x54,12));
    assert(!memcmp(record+0x6c,record+0x78,12));
    assert(!memcmp(record+0x1c8,record+0x134,12));
    assert(record[0x1f2]==255 && record[0x1f3]==255);
    record[0xfa]=1;
    assert(!messiah_particle_init_vectors(record,516,p,d,m));
    assert(!memcmp(record+0x54,p,12) && !memcmp(record+0x78,d,12));
    record[0xfa]=0;
    assert(!messiah_particle_init_vectors(record,516,p,d,NULL));
    assert(!memcmp(record+0x54,p,12));
    uint8_t before[516];memcpy(before,record,516);
    assert(messiah_particle_init_vectors(record,516,NULL,d,m)==-1);
    assert(!memcmp(record,before,516));
}
static void test_particle_ownership(void) {
    uint8_t data[21]={1,0,0,0,1,0,0,0,1,0,0,0,18,0,0,0,0,0,1,1,0};
    uint8_t palette[512]={0};palette[2]=31;
    MessiahPikImage *image=NULL;
    assert(!messiah_pik_image_create(data,sizeof data,palette,512,4096,&image));
    MessiahParticleList *list=NULL,*other=NULL;
    assert(!messiah_particle_list_create(2,&list));
    assert(!messiah_particle_list_create(1,&other));
    uint8_t prepared[516]={0},expected[516];setfloat(prepared+0x54,7);
    prepared[0x148]=1;memcpy(expected,prepared,516);
    MessiahAnimationRandom rng={{1,2,3}},want=rng;
    assert(!messiah_particle_init_numeric(expected,516,1,&want));
    const MessiahParticle *a=NULL,*b=NULL,*saved;
    assert(!messiah_particle_list_insert(list,prepared,516,image,&rng,&a));
    assert(!memcmp(messiah_particle_record(a),expected,516));
    assert(!memcmp(&rng,&want,sizeof rng));
    assert(!messiah_particle_list_insert(list,prepared,516,image,&rng,&b));
    saved=b;want=rng;
    assert(messiah_particle_list_insert(list,prepared,516,image,&rng,&b)==-2);
    assert(b==saved && !memcmp(&rng,&want,sizeof rng));
    assert(messiah_particle_list_first(list)==b && messiah_particle_next(b)==a);
    assert(!messiah_particle_next(a));
    assert(messiah_particle_list_remove(other,a)==-1);
    memset(prepared,0,516);memset(data,0,sizeof data);memset(palette,0,512);
    messiah_pik_image_release(image); /* Both instances must keep pixels alive. */
    MessiahPikFrameView view;
    assert(!messiah_particle_frame(a,0,&view) && view.rgb[2]==248);
    assert(!messiah_particle_list_remove(list,a)); /* Remove non-head. */
    assert(!messiah_particle_next(b));
    assert(!messiah_particle_frame(b,0,&view) && view.rgb[2]==248);
    messiah_particle_list_destroy(list); /* Releases last image reference. */
    messiah_particle_list_destroy(other);
}
static void test_particle_numeric(void) {
    uint8_t record[516]={0};MessiahAnimationRandom rng={{1,2,3}},old=rng;
    setfloat(record+0x54,3);record[0xe0]=99;
    assert(!messiah_particle_init_angles(record,516,&rng));
    float position;memcpy(&position,record+4,4);
    assert(position==3 && record[0xd5]==1 && record[0xe0]==99 && !memcmp(&rng,&old,sizeof rng));
    record[0x16e]=1;record[0x170]=1;record[0x168]=9;
    assert(!messiah_particle_init_angles(record,516,&rng));
    assert(!record[0x168] && !record[0x169] && !record[0xe0]); /* Y still uses166. */
    setfloat(record+0x84,10);record[0x148]=1;record[0x149]=0;
    uint8_t before[516];memcpy(before,record,516);old=rng;
    assert(messiah_particle_init_numeric(record,516,0,&rng)==-1);
    assert(!memcmp(record,before,516) && !memcmp(&rng,&old,sizeof rng));
    assert(!messiah_particle_init_numeric(record,516,8,&rng));
    assert(memcmp(&rng,&old,sizeof rng) && record[0xd5]==1);
}
static void test_particle_spread(void) {
    uint8_t record[516]={0};MessiahAnimationRandom rng={{1,2,3}},before=rng;
    setfloat(record+0x54,10);setfloat(record+0x78,1);
    assert(!messiah_particle_init_spread(record,sizeof record,&rng));
    assert(!memcmp(&rng,&before,sizeof rng));
    setfloat(record+0x84,4);record[0xb4]=2;
    assert(!messiah_particle_init_spread(record,sizeof record,&rng));
    float value;memcpy(&value,record+0x54,4);assert(value==6);
    assert(rng.words[0]==2 && rng.words[1]==7 && rng.words[2]==3);
    setfloat(record+0x84,0);setfloat(record+0x90,3);record[0xb7]=1;
    assert(!messiah_particle_init_spread(record,sizeof record,&rng));
    memcpy(&value,record+0x78,4);assert(fabsf(value)<1e-6f);
    setfloat(record+0x90,NAN);before=rng;
    assert(!messiah_particle_init_spread(record,sizeof record,&rng));
    assert(!memcmp(&rng,&before,sizeof rng));
    uint8_t saved[516];memcpy(saved,record,sizeof record);
    assert(messiah_particle_init_spread(record,515,&rng)==-1);
    assert(!memcmp(saved,record,sizeof record) && !memcmp(&rng,&before,sizeof rng));
}
static void test_particle_size(void) {
    uint8_t record[516]={0};MessiahAnimationRandom rng={{1,2,3}},before=rng;
    setfloat(record+0x140,8);setfloat(record+0x144,12);record[0x15c]=4;record[0xd7]=1;
    record[0xce]=1;setfloat(record+0x54,1);setfloat(record+0x78,2);
    assert(!messiah_particle_init_size(record,sizeof record,&rng));
    assert(!memcmp(&rng,&before,sizeof rng));
    float x,y;memcpy(&x,record+0xd8,4);memcpy(&y,record+0xdc,4);assert(x==2 && y==3);
    memcpy(&x,record+0x54,4);memcpy(&y,record+0x1b0,4);assert(x==17 && y==1);
    record[0xd7]=2;record[0xf8]=4;record[0xf9]=8;record[0xce]=0;
    assert(!messiah_particle_init_size(record,sizeof record,&rng));
    memcpy(&x,record+0x140,4);memcpy(&y,record+0xd8,4);assert(x==4 && y==-1);
    record[0x1dd]=1;setfloat(record+0x1d4,0);setfloat(record+0x1d8,0);
    assert(!messiah_particle_init_size(record,sizeof record,&rng));
    assert(memcmp(&rng,&before,sizeof rng));
    uint8_t saved[516];memcpy(saved,record,sizeof record);before=rng;
    assert(messiah_particle_init_size(record,515,&rng)==-1);
    assert(!memcmp(saved,record,sizeof record) && !memcmp(&rng,&before,sizeof rng));
}
static void test_particle_tail(void) {
    uint8_t record[516]={0};MessiahAnimationRandom rng={{1,2,3}};
    record[0x108]=255;record[0x109]=255;record[0x10a]=255;
    record[0x114]=1;record[0xf0]=255;record[0xbb]=255;
    assert(!messiah_particle_init_tail(record,sizeof record,0,&rng));
    assert(rng.words[0]==2 && rng.words[1]==7 && rng.words[2]==3);
    assert(record[0x108]==255 && record[0x109]==15 && !record[0x10a]);
    assert(record[0x18f]==1 && !record[0xf0] && !record[0xbb]);
    float phase,opacity;memcpy(&phase,record+0xec,4);memcpy(&opacity,record+0xc0,4);
    assert(phase==0 && opacity==1);
    record[0x148]=1;record[0x149]=0;
    uint8_t before[516];memcpy(before,record,sizeof record);MessiahAnimationRandom old=rng;
    assert(messiah_particle_init_tail(record,sizeof record,0,&rng)==-1);
    assert(!memcmp(record,before,sizeof record) && !memcmp(&rng,&old,sizeof rng));
    assert(messiah_particle_init_tail(record,sizeof record-1,8,&rng)==-1);
    assert(!memcmp(record,before,sizeof record) && !memcmp(&rng,&old,sizeof rng));
    assert(!messiah_particle_init_tail(record,sizeof record,1,&rng));
    float frame;memcpy(&frame,record+0xc4,4);assert(frame==0);
}
int main(void) {
    test_particle_visibility();
    test_particle_template_image();
    test_particle_template_script();
    test_particle_identity();
    test_particle_entry_gate();
    test_particle_vectors();
    test_particle_ownership();
    test_particle_numeric();
    test_particle_spread();
    test_particle_size();
    test_particle_tail();
    test_particle_request();
    test_vector_angle();
    test_vector_copy_add();
    test_timed_create();
    test_spawn_request();
    test_offset_change();
    test_attached_dispatch();
    test_apply_rotation();
    test_set_frame();
    test_rotation_add();
    test_velocity_add();
    test_frame_query();
    test_rotation_scale();
    test_ai_aim();
    test_level_index();
    test_camera_override();
    test_script_random();
    test_script_flags();
    test_interaction_selection();
    test_interaction_probe();
    test_trigger_sphere();
    test_trigger_pass();
    test_trigger_contact();
    test_trigger_camera();
    test_trigger_camera_nearest();
    test_trigger_activation();
    {
        float p[3]={0,0,0},previous[3]={1,0,0};
        float planes[5][4]={{1,0,0,0},{0,1,0,-1},{0,-1,0,-1},{0,0,1,-1},{0,0,-1,-1}};
        uint8_t crossed=77;
        assert(!messiah_trigger_plane_test(p,previous,planes,&crossed) && crossed);
        previous[0]=0;
        assert(!messiah_trigger_plane_test(p,previous,planes,&crossed) && !crossed);
        previous[0]=1;p[1]=1;
        assert(!messiah_trigger_plane_test(p,previous,planes,&crossed) && !crossed);
        crossed=77;
        assert(messiah_trigger_plane_test(p,NULL,planes,&crossed)==-1 && crossed==77);
    }
    test_init_actor();
    test_pending_actors();
    test_script_light();
    test_ai_update();
    test_interact_call();
    test_target_check();
    test_nearby();
    test_ai_vision();
    test_vectors();
    test_spawn_action();
    test_camera_pairs();
    test_camera_motion();
    test_camera_path();
    test_camera_follow();
    test_camera_obstacle();
    test_camera_clearance();
    test_camera_timeline_call();
    test_camera_mode_previous();
    test_state();
    test_direction();
    test_actor_flags();
    test_print();
    test_callsub();
    uint8_t data[232]={0}, records[96], local[8]={0,0,1,0}, global[8]={0,0,1,0};
    data[56]=3;
    data[73]=1; data[74]=1; data[75]=255; data[82]=0x10; setfloat(data+84,1);
    data[104]=1; data[107]=255; data[120]=1;
    data[136]=17; data[146]=8; setfloat(data+140,2);
    data[171]=255; data[184]=1;
    data[200]=17; data[210]=12; setfloat(data+204,3);
    MessiahCommandLinks links[3]; MessiahCmpCommand commands[3]; MessiahCmpSpan operations[2];
    MessiahCmpProgram program={records,links,commands,operations,3,2,0,0,{0,0}};
    MessiahMutableScalarScope scope={local,global,NULL,1,1,0}; MessiahScalarRun report;
    assert(messiah_cmp_load_program(data,sizeof(data),0,&program)==0);
    setfloat(global+4,1);
    for (int pass=0;pass<2;++pass) {
        setfloat(local+4,4); setfloat(records+12,(float)(1-pass));
        size_t budget=100;
        assert(messiah_run_scalar(data,sizeof(data),&program,&scope,&budget,&report)==0);
        float value; memcpy(&value,local+4,4);
        assert(value==(pass?12:6)); assert(report.conditions==1);
        assert(report.operations==(size_t)(pass?1:2) && report.value==1 && !report.failure);
    }
    setfloat(records+12,1); setfloat(local+4,4); data[210]=9;
    size_t budget=100;
    assert(messiah_run_scalar(data,sizeof(data),&program,&scope,&budget,&report)==-1);
    float value; memcpy(&value,local+4,4);
    assert(value==2 && report.failure==2 && report.fault_command==2 && report.fault_operation==1);
    data[210]=12; records[10]=0; budget=100;
    assert(messiah_run_scalar(data,sizeof(data),&program,&scope,&budget,&report)==-1);
    assert(report.failure==1 && report.fault_command==0 && report.operations==0);
    records[10]=0x10; budget=2;
    assert(messiah_run_scalar(data,sizeof(data),&program,&scope,&budget,&report)==-1);
    assert(report.operations==0 && !budget);
    memset(data+136,0,32); data[136]=4; data[140]=30;
    data[144]=255; data[146]=128; data[138]=64;
    MessiahModelState model={{1,1,1}}; budget=100;
    assert(messiah_run_script(data,sizeof(data),&program,&scope,&model,&budget,&report)==0);
    assert(model.ambient[0]==1.0f && model.ambient[1]==(float)(128.0L*(1.0f/255.0f)));
    assert(model.ambient[2]==(float)(64.0L*(1.0f/255.0f)));
    model.ambient[0]=.2f;
    assert(messiah_model_ambient(&model,-4,-7,-7)==0 && model.ambient[0]==.2f);
    assert(messiah_model_ambient(NULL,1,1,1)==-1);
    budget=100;
    assert(messiah_run_scalar(data,sizeof(data),&program,&scope,&budget,&report)==-1);
    assert(report.failure==2 && report.fault_operation==0);
    MessiahCollisionState collision={45,-90,UINT32_C(0x80000001),7};
    MessiahScriptCalls services={NULL,&collision,1,NULL,query,NULL,0,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL};
    int32_t answer=123;
    assert(messiah_collision_query(&collision,44,-1,&answer)==0 && answer==-90);
    assert(messiah_collision_query(&collision,26,-1,&answer)==0 && answer==INT32_MIN+1);
    assert(messiah_collision_query(&collision,26,1,&answer)==0 && answer==1);
    answer=123;
    assert(messiah_collision_query(&collision,99,-1,&answer)==-1 && answer==123);
    records[10]=0; records[8]=18; setfloat(records+12,45);
    memset(data+136,0,32); data[136]=17; data[137]=1; data[146]=9; setfloat(data+140,18);
    budget=100;
    assert(messiah_run_script_calls(data,sizeof(data),&program,&scope,NULL,&services,&budget,&report)==0);
    memcpy(&value,local+4,4); assert(value==135 && report.conditions==1 && report.operations==2);
    collision.valid=0; budget=100;
    assert(messiah_run_script_calls(data,sizeof(data),&program,&scope,NULL,&services,&budget,&report)==-1);
    assert(report.failure==1 && report.operations==0);
    /* The equality condition and query assignment must both retain the fraction. */
    services.query=print_query_reserved;services.query_float=fractional_query;
    records[8]=55;setfloat(records+12,-0.625f);setfloat(data+140,55);budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&services,&budget,&report));
    memcpy(&value,local+4,4);assert(value==-1.875f && report.conditions==1 && report.operations==2);
    services.query_float=NULL;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&services,&budget,&report)==-1);
    MessiahGameState game={0},prior=game;answer=123;
    assert(messiah_game_query(&game,28,0,&answer)==-1 && answer==123);
    assert(messiah_game_counter_advance(&game)==-1 && !memcmp(&game,&prior,sizeof game));
    assert(!messiah_game_counter_set(&game,UINT32_MAX));
    assert(!messiah_game_query(&game,28,0,&answer) && answer==-1);
    assert(!messiah_game_counter_advance(&game) && !game.counter);
    assert(!messiah_game_counter_set(&game,2));
    services.query=game_query;services.context=&game;
    records[8]=28;setfloat(records+12,2);setfloat(data+140,28);budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&services,&budget,&report));
    assert(report.conditions==1 && report.operations==2 && game.counter==2);
    game.valid=0;budget=100;
    assert(messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&services,&budget,&report)==-1);
    assert(report.failure==1 && !report.operations && game.counter==2);
    answer=123;
    assert(messiah_game_query(&game,99,-1,&answer)==-1 && answer==123);
    assert(messiah_game_counter_set(NULL,2)==-1);
    return 0;
}
