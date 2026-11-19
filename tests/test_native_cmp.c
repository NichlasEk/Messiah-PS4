#include "messiah_cmp.h"
#include "messiah_particle.h"
#include "messiah_vector.h"
#include "messiah_actor.h"
#include "messiah_ai.h"
#include "messiah_world_actor.h"
#include "messiah_skin.h"
#include <math.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {unsigned calls,fail;float start[2][3],end[2][3];} CameraGroundTest;
static int camera_ground_test(void *opaque,const float start[3],const float end[3],uint32_t *flags,float normal[3]) {
    CameraGroundTest *c=opaque;assert(c->calls<2);unsigned i=c->calls++;
    memcpy(c->start[i],start,12);memcpy(c->end[i],end,12);
    if (c->calls==c->fail) return -2;
    if (i) {*flags|=4;normal[0]=normal[2]=0;normal[1]=1;}
    return 0;
}
static void camera_sound_test(void *context) {++*(unsigned *)context;}
static int camera_override_test(void *context,const uint8_t *op,size_t size) {
    (void)op;(void)size;++*(unsigned *)context;return -4;
}
static int vector_override(void *context,const uint8_t *op,size_t size,const MessiahMutableScalarScope *scope) {
    (void)op;(void)size;(void)scope;++*(unsigned *)context;return -4;
}
static int offset_miss(void *context,const float start[3],const float end[3],float out[3],uint32_t *contacts) {
    unsigned *calls=context;++*calls;(void)start;memcpy(out,end,3*sizeof(float));*contacts=0;return 0;
}
typedef struct { unsigned queries;float clearance;const MessiahCmpProgram *callee;unsigned lookups; } ScriptExternal;
static int world_script_aim_capture(void *context,int32_t mask,float unused) {
    int *calls=context;assert(mask==152 && unused==10000);++*calls;return 0;
}
static int world_sound_capture(void *context,const MessiahScriptSound *request) {
    assert(request->type==5 && request->id==6 && request->actor_position);
    ++*(unsigned *)context;return 0;
}
static int world_sound_playing(void *context,const MessiahScriptSound *request,int *playing) {
    assert(request->type==77 && request->id==6 && request->actor_position);
    ++*(unsigned *)context;*playing=1;return 0;
}
typedef struct {uint64_t owner;float point[3];unsigned calls;uint8_t space;} SoundPositionTest;
static int world_sound_position(void *context,const MessiahScriptSound *request) {
    SoundPositionTest *c=context;
    assert(request->owner==c->owner && request->position_valid && request->position_space==c->space);
    assert(!memcmp(request->position,c->point,12));++c->calls;return 0;
}
typedef struct {uint64_t handles[8];size_t count;} RemovedAudioOwners;
static void world_audio_owner_removed(void *context,uint64_t handle) {
    RemovedAudioOwners *c=context;assert(c->count<8);c->handles[c->count++]=handle;
}
static int world_script_query(void *context,int16_t id,int32_t mask,int32_t *out) {
    ScriptExternal *external=context;(void)mask;++external->queries;
    if (id!=999) return -1;
    *out=77;return 0;
}
static const MessiahCmpProgram *world_script_lookup(void *context,uint16_t id) {
    ScriptExternal *external=context;++external->lookups;
    return id==7?external->callee:NULL;
}
static int world_script_clearance(void *context,float value) {
    ScriptExternal *external=context;external->clearance=value;return 0;
}
typedef struct {
    MessiahWorldActors *world;uint64_t actor,player;uint32_t token;
    MessiahTriggerScene *scene;MessiahTriggerPass pass;
    MessiahTriggerCameraControls controls;float target[3];MessiahTriggerSceneReport report;
} TriggerWorldTest;
static int world_script_triggers(void *context) {
    TriggerWorldTest *c=context;
    return messiah_world_actor_check_triggers(c->world,c->actor,c->player,c->token,c->scene,
        &c->pass,&c->controls,c->target,NULL,100,&c->report);
}
typedef struct { size_t scene;float start[3],end[3];int fail,hit; } SightRay;
static int sight_ray(void *context,size_t scene,int32_t kind,const float start[3],const float end[3],int *hit) {
    SightRay *r=context;assert(kind==1);r->scene=scene;memcpy(r->start,start,12);memcpy(r->end,end,12);
    *hit=r->hit;return r->fail;
}
static void visibility_boundaries(void) {
    MessiahAISearchActor a={0},b={0};a.scene=7;b.scene=8;
    a.position[0]=1;b.position[0]=2;a.sight_point[0]=3;b.sight_point[0]=4;
    a.sight_bone=b.sight_bone=1;
    SightRay ray={0};MessiahAISearchServices services={&ray,NULL,NULL,sight_ray};int blocked=99;
    for (unsigned matrices=0;matrices<4;++matrices) {
        a.has_sight_point=(matrices&1)!=0;b.has_sight_point=(matrices&2)!=0;
        assert(!messiah_ai_visibility(&a,&b,&services,&blocked));
        assert(!blocked && ray.scene==SIZE_MAX);
        assert(ray.start[0]==(matrices==3?3:1) && ray.end[0]==(matrices==3?4:2));
    }
    a.sight_bone=0;b.scene=7;ray.hit=-7;
    assert(!messiah_ai_visibility(&a,&b,&services,&blocked));
    assert(blocked==1 && ray.scene==7 && ray.start[0]==1 && ray.end[0]==4);
    ray.fail=1;blocked=99;
    assert(messiah_ai_visibility(&a,&b,&services,&blocked)==-1 && blocked==99);
    services.object_blocked=NULL;
    assert(messiah_ai_visibility(&a,&b,&services,&blocked)==-1 && blocked==99);
}
static int search_angle(void *context,size_t own,size_t other,uint8_t bone,int32_t *out) {
    (void)context;assert(own==0 && other==1 && bone==0);*out=0;return 0;
}
static int search_visibility(void *context,size_t own,size_t other,int *out) {
    assert(own==0 && other==1);*out=0;return *(int *)context;
}
static void search_boundaries(void) {
    MessiahAIState ai[2]={0};ai[0].valid=ai[1].valid=1;
    ai[1].record[0]=1;ai[0].record[0xac]=90;ai[0].record[0xb4]=100;
    ai[0].record[0xb3]=77;ai[0].record[0x18]=123;
    ai[1].record[0x18f]=9;
    MessiahAISearchActor world[2]={0};world[0].ai=ai;world[1].ai=ai+1;
    world[1].position[0]=1;
    size_t order[2]={0,1};uint8_t scratch[2],seen[2]={42,43};
    MessiahAISearchResult out,before;memset(&out,0xa5,sizeof out);before=out;
    int failure=1;MessiahAISearchServices services={&failure,search_angle,search_visibility,NULL};
    assert(messiah_ai_search(world,2,order,2,NULL,0,0,SIZE_MAX,SIZE_MAX,10,8,
        &services,scratch,seen,&out)==-1);
    assert(!memcmp(&out,&before,sizeof out) && seen[0]==42 && seen[1]==43);
    assert(messiah_ai_search(world,2,order,2,NULL,0,0,SIZE_MAX,SIZE_MAX,10,3,
        &services,scratch,seen,&out)==-2);
    assert(!memcmp(&out,&before,sizeof out) && seen[1]==43);
    failure=0;
    assert(!messiah_ai_search(world,2,order,2,NULL,0,0,SIZE_MAX,SIZE_MAX,10,8,
        &services,scratch,seen,&out));
    assert(out.count==1 && out.contacts[0].actor==1 && out.contacts[0].kind==1);
    assert(out.flags==2 && out.previous_flags==2 && out.elapsed==0 && seen[1]==1);
    assert(ai[1].record[0x18f]==9 && ai[0].record[0x18]==123);
    /* Missing services must fail, never silently accept a clear sightline. */
    before=out;services.ai_blocked=NULL;seen[1]=43;
    assert(messiah_ai_search(world,2,order,2,NULL,0,0,SIZE_MAX,SIZE_MAX,10,8,
        &services,scratch,seen,&out)==-1);
    assert(!memcmp(&out,&before,sizeof out) && seen[1]==43);
    order[1]=0;
    assert(messiah_ai_search(world,2,order,2,NULL,0,0,SIZE_MAX,SIZE_MAX,10,8,
        &services,scratch,seen,&out)==-1);
    assert(!memcmp(&out,&before,sizeof out) && seen[1]==43);
}
static int world_ai_search(void *context,uint64_t handle,int32_t interval) {
    MessiahAIWork *seen=context;*seen=(MessiahAIWork){(size_t)handle,interval,201};return 0;
}
static int world_ai_search_fail(void *context,uint64_t handle,int32_t interval) {
    (void)context;(void)handle;(void)interval;return -1;
}
static int ai_work_run(void *context,const MessiahAIWork *work) {
    MessiahAIWork *seen=context;*seen=*work;return 0;
}
static int ai_work_fail(void *context,const MessiahAIWork *work) {
    (void)context;(void)work;return -1;
}
static int events(void *context,unsigned kind,size_t offset,size_t length,uint32_t count) {
    size_t *seen=context;
    assert(kind>=1 && kind<=3); assert(offset>=72); assert(length>=32);
    if (kind==1) { assert(offset==72 && count==1); }
    if (kind==2) { assert(offset==72 && count==1); }
    if (kind==3) { assert(offset==104 && count==0); }
    ++*seen; return 0;
}
static int abort_event(void *context,unsigned kind,size_t offset,size_t length,uint32_t count) {
    (void)context;(void)kind;(void)offset;(void)length;(void)count; return 1;
}
static int action(void *context,size_t node,int *value) {
    size_t *calls=context; assert(node==0); ++*calls; *value=71; return 0;
}
static void load(const uint8_t *data,size_t size,size_t ordinal) {
    MessiahCmpProgram p={0};
    int query=messiah_cmp_load_program(data,size,ordinal,&p);
    assert(query==0 || query==-2);
    p.command_capacity=p.command_count; p.operation_capacity=p.operation_count;
    p.records=malloc(p.command_count*32+1);
    p.links=malloc(p.command_count*sizeof(*p.links)+1);
    p.commands=malloc(p.command_count*sizeof(*p.commands)+1);
    p.operations=malloc(p.operation_count*sizeof(*p.operations)+1);
    assert(p.records && p.links && p.commands && p.operations);
    assert(messiah_cmp_load_program(data,size,ordinal,&p)==0);
    for (size_t i=0;i<p.command_count;++i) {
        assert(memcmp(p.records+i*32,data+p.commands[i].serialized.offset,32)==0);
        assert(p.commands[i].first_operation+p.commands[i].operation_count<=p.operation_count);
        assert(p.links[i].next==SIZE_MAX || p.links[i].next<p.command_count);
        assert(p.links[i].field20==SIZE_MAX || p.links[i].field20<p.command_count);
        assert(p.links[i].field24==SIZE_MAX || p.links[i].field24<p.command_count);
    }
    if (size==136) {
        size_t calls=0,budget=10,returned; int value=-1;
        assert(p.command_count==1 && p.operation_count==1);
        assert(p.commands[0].first_operation==0 && p.operations[0].offset==104);
        assert(messiah_program_run(p.records,32,p.links,0,0,&budget,&calls,
                                   NULL,action,&value,&returned)==0);
        assert(calls==1 && value==71 && returned==SIZE_MAX);
        p.operation_capacity=0;
        assert(messiah_cmp_load_program(data,size,ordinal,&p)==-2);
    }
    free(p.records); free(p.links); free(p.commands); free(p.operations);
}
static void test_position(void) {
    uint8_t header[542]={0};float spawn[3]={1,-2,3};
    MessiahActorPosition position;
    header[8]=8;header[32]=40;header[34]=10;
    assert(!messiah_actor_position_init(&position,header,sizeof header,spawn));
    for(unsigned i=0;i<5;++i)
        assert(position.positions[i][0]==1 && position.positions[i][1]==33 && position.positions[i][2]==3);
    assert(position.valid==1 && spawn[1]==-2);
    MessiahActorPosition saved=position;
    assert(messiah_actor_position_init(&position,header,541,spawn)==-1);
    assert(!memcmp(&saved,&position,sizeof position));
    uint32_t nan_bits=0x7fc00000;memcpy(spawn,&nan_bits,4);
    assert(messiah_actor_position_init(&position,header,sizeof header,spawn)==-1);
    assert(!memcmp(&saved,&position,sizeof position));
    spawn[0]=1;header[8]=0;
    assert(!messiah_actor_position_init(&position,header,sizeof header,spawn));
    assert(!memcmp(position.positions[0],spawn,12));
}
static void test_global_variables(void) {
    uint8_t data[120]={0},copy[48],saved[120];data[48]=3;
    data[74]=1;data[82]=2;data[90]=5;
    for(unsigned i=96;i<120;++i) data[i]=(uint8_t)i;
    memcpy(saved,data,sizeof data);
    MessiahActorVariables v={0};
    assert(messiah_global_variables_from_cmp(data,sizeof data,0,&v)==-2 && v.size==48 && v.count==3);
    v.data=copy;v.capacity=sizeof copy;
    assert(!messiah_global_variables_from_cmp(data,sizeof data,0,&v));
    uint8_t *payload=NULL;
    assert(!messiah_actor_variable_vector(&v,1,&payload) && payload==copy+24 && payload[0]==96);
    assert(!messiah_actor_variable_vector(&v,2,&payload) && payload==copy+36 && payload[0]==108);
    payload[0]=42;assert(!memcmp(data,saved,sizeof data));
    assert(messiah_actor_variables_from_cmp(data,sizeof data,0,&v)==-1);
    for(size_t n=0;n<sizeof data;++n) assert(messiah_global_variables_from_cmp(data,n,0,&v)==-1);
    v.data=data;v.capacity=sizeof data;
    assert(messiah_global_variables_from_cmp(data,sizeof data,0,&v)==-1);
    assert(!memcmp(data,saved,sizeof data));
}
static void model_dependency_chain(void) {
    uint8_t data[44+2*546+56]={0};size_t a=44,b=a+546,program=b+546;
    data[12]=2;data[20]=1;
    data[a]=data[b]=4;data[a+4]=10;data[b+4]=20;
    data[a+0x34]=20;data[b+0x34]=0xfe;data[b+0x35]=0xff;
    memcpy(data+a+542,"A.X",4);memcpy(data+b+542,"B.X",4);
    data[program+4]=10;data[program+6]=7;
    MessiahHeaderModelSpec chain[2],saved[2];memset(chain,0xa5,sizeof chain);memcpy(saved,chain,sizeof chain);
    size_t count=99;
    assert(messiah_actor_model_chain(data,sizeof data,7,chain,1,&count)==-2 && count==2);
    assert(!memcmp(chain,saved,sizeof chain));
    assert(!messiah_actor_model_chain(data,sizeof data,7,chain,2,&count));
    assert(count==2 && chain[0].header_id==10 && chain[1].header_id==20);
    assert(chain[0].shared_material_header==20 && chain[1].shared_material_header==-2);
    assert(chain[1].model_path.offset==b+542);
    memcpy(saved,chain,sizeof chain);count=99;
    for (size_t length=0;length<sizeof data;++length) {
        assert(messiah_actor_model_chain(data,length,7,chain,2,&count)==-1);
        assert(count==99 && !memcmp(chain,saved,sizeof chain));
    }
    data[b+0x34]=10;data[b+0x35]=0; /* cycle */
    assert(messiah_actor_model_chain(data,sizeof data,7,chain,2,&count)==-1);
    data[b+0x34]=30; /* missing dependency, no actor descriptor can hide it */
    assert(messiah_actor_model_chain(data,sizeof data,7,chain,2,&count)==-1);
    data[b+0x34]=0xff;data[b+0x35]=0xff;data[b+545]='x'; /* unterminated path */
    assert(messiah_actor_model_chain(data,sizeof data,7,chain,2,&count)==-1);
    assert(count==99 && !memcmp(chain,saved,sizeof chain));
}
static void actor_model_spec_boundaries(void) {
    static const char path[]="PC\\X.DCR";
    uint8_t data[44+542+sizeof path+28+28]={0};
    size_t h=44,program=h+542+sizeof path;
    data[12]=1;data[20]=1;data[h]=sizeof path;data[h+4]=2;
    data[h+0x33]=0x3e; /* resource scale0.125, independent of actor scale byte9 */
    data[h+9]=25;data[h+0x104]=0x10;data[h+0x34]=235;
    data[h+0x3c]=100;data[h+0x3e]=200;data[h+0x40]=255;
    memcpy(data+h+542,path,sizeof path);data[program+4]=2;data[program+6]=7;
    MessiahActorModelSpec out={0};
    assert(!messiah_actor_model_spec(data,sizeof data,7,&out));
    assert(out.definition.actor_id==7 && out.definition.header_id==2);
    assert(out.model_path.offset==h+542 && out.model_path.length==sizeof path-1);
    assert(out.resource_scale==0.125f && out.material_flags==0x80 && out.shared_material_header==235);
    assert(out.instance_capacity[0]==100 && out.instance_capacity[1]==200 && out.instance_capacity[2]==255);
    uint8_t geometry[200]={0},cache[2]={0};geometry[28]=1;geometry[32]=44;geometry[36]=184;geometry[56]=geometry[57]=255;
    MessiahModel *model=NULL;
    assert(!messiah_model_create_cached(geometry,sizeof geometry,cache,2,out.resource_scale,8,0,out.material_flags,1000,&model));
    MessiahWorldActors *world=NULL;
    assert(messiah_world_actors_create(2,0,&world)==-2 && !world);
    assert(!messiah_world_actors_create(2,10000,&world));
    uint64_t first=999,second=999,third=999;float point[3]={1,2,3};
    assert(messiah_world_actor_spawn(world,data,sizeof data,7,model,0,1,23,point,0,&first)==-2 && first==999);
    assert(!messiah_world_actor_count(world));
    assert(!messiah_world_actor_spawn(world,data,sizeof data,7,model,0,1,23,point,100000,&first));
    MessiahWorldActor *a=messiah_world_actor_get(world,first);
    assert(a && a->scene==1 && a->serial==23 && a->position.positions[0][0]==1);
    {
        MessiahSceneObjectRegistration item={77,0x400,1};size_t added=0,count=99;uint8_t slots[128];
        assert(!messiah_world_scene_objects_register(world,1,&item,1,129,&added) && added==1);
        MessiahSceneObjectSnapshot scene={1,1,1,&item,1};
        assert(messiah_world_scene_object_candidates(world,first,&scene,1,1000,slots,128,&count)==-4 && count==99);
        uint8_t category=a->action_record[2];a->animation_ready=1;a->action_record[2]=4;
        assert(!messiah_world_scene_object_candidates(world,first,&scene,1,1000,slots,128,&count));
        assert(count==1 && slots[0]==0);
        const float positions[1][3]={{0,0,-10}},origin[3]={0,0,0},facing[3]={0,0,1};
        scene.positions=positions;MessiahSceneObjectAim aim={0,101,SIZE_MAX};
        assert(!messiah_world_scene_object_select(world,first,&scene,1,origin,facing,0,1000,10,&aim));
        assert(aim.selected==0 && aim.angle_limit==0);
        MessiahWorldActor saved_actor=*a;
        MessiahWorldObjectTarget target={.matrix={1,0,0,0,1,0,0,0,1,7,8,9}};
        a->actor.actor_flags|=8;a->nearby_selected=123;a->runtime_flags186=1;
        a->animation_source=first;a->runtime_field138=99;
        aim=(MessiahSceneObjectAim){0,101,SIZE_MAX};
        assert(!messiah_world_scene_object_interact(world,first,&scene,1,origin,facing,origin,0,1000,10,&aim,&target));
        assert(a->selected_object==77 && a->selected_object_scene==1 && a->runtime_flags186==0x681);
        assert(!a->nearby_selected && !(a->actor.actor_flags&8) && !a->runtime_field138);
        assert(target.point[2]==-10 && target.radius==150 && target.matrix[5]==-1);
        assert(target.matrix[9]==7 && target.matrix[10]==8 && target.matrix[11]==9);
        aim=(MessiahSceneObjectAim){0,101,SIZE_MAX};
        assert(!messiah_world_scene_object_interact(world,first,&scene,1,origin,facing,origin,0,1000,10,&aim,&target));
        assert(a->runtime_flags186==0x481); /* Same target clears changed bit. */
        a->animation_source=999;
        MessiahWorldActor before=*a;MessiahWorldObjectTarget before_target=target;
        aim=(MessiahSceneObjectAim){0,101,SIZE_MAX};MessiahSceneObjectAim before_aim=aim;
        assert(messiah_world_scene_object_interact(world,first,&scene,1,origin,facing,origin,0,1000,10,&aim,&target)==-4);
        assert(!memcmp(a,&before,sizeof before) && !memcmp(&target,&before_target,sizeof target));
        assert(!memcmp(&aim,&before_aim,sizeof aim));
        a->animation_source=0;before=*a;
        assert(messiah_world_scene_object_interact(world,first,&scene,1,origin,facing,positions[0],0,1000,10,&aim,&target)==-1);
        assert(!memcmp(a,&before,sizeof before) && !memcmp(&target,&before_target,sizeof target));
        assert(!memcmp(&aim,&before_aim,sizeof aim));
        aim.distance_squared_limit=100;before_aim=aim;
        assert(messiah_world_scene_object_interact(world,first,&scene,1,origin,facing,origin,0,1000,10,&aim,&target)==1);
        assert(!memcmp(a,&before,sizeof before) && !memcmp(&aim,&before_aim,sizeof aim));
        *a=saved_actor;
        a->action_record[2]=2;
        assert(!messiah_world_scene_object_candidates(world,first,&scene,1,1000,slots,128,&count) && !count);
        a->animation_ready=0;a->action_record[2]=category;
        assert(!messiah_world_scene_objects_remove(world,1));
    }

    for (unsigned i=0;i<12;++i) assert(a->orientation[i]==((i==0 || i==4 || i==8)?1:0));
    assert(a->actor.definition.actor_id==7 && messiah_model_instance_get(a->model_instance)->vector_capacity==120);
    assert(!messiah_world_actor_spawn(world,data,sizeof data,7,model,1,2,24,point,100000,&second));
    assert(first!=second && messiah_world_actor_get(world,first)==a);
    {
        MessiahWorldActor *b=messiah_world_actor_get(world,second),save_a=*a,save_b=*b;
        MessiahSceneObjectRegistration object={77,4,0};size_t added;
        const float positions[1][3]={{0,0,-10}},zero[3]={0,0,0},facing[3]={0,0,1};
        MessiahSceneObjectSnapshot scene={2,1,1,&object,1,positions};
        assert(!messiah_world_scene_objects_register(world,2,&object,1,129,&added));
        a->animation_ready=1;a->action_record[2]=4;a->animation_source=second;
        a->selected_object=77;a->selected_object_scene=1; /* Same token, other scene is a new identity. */
        a->runtime_flags186=0;a->nearby_selected=123;a->runtime_field138=111;
        b->nearby_selected=456;b->runtime_field138=789;b->actor.actor_flags=0x18;
        MessiahWorldObjectTarget target={0};MessiahSceneObjectAim aim={0,101,SIZE_MAX};
        assert(!messiah_world_scene_object_interact(world,first,&scene,1,zero,facing,zero,0,1000,10,&aim,&target));
        assert(a->runtime_flags186==0x680 && a->selected_object_scene==2 && a->runtime_field138==111);
        assert(!a->nearby_selected && !b->nearby_selected && !b->runtime_field138 && b->actor.actor_flags==0x10);
        *a=save_a;*b=save_b;assert(!messiah_world_scene_objects_remove(world,2));
    }
    {
        MessiahWorldActors *selection=NULL;uint64_t one,two,three;
        assert(!messiah_world_actors_create(3,100000,&selection));
        assert(!messiah_world_actor_spawn(selection,data,sizeof data,7,model,0,1,1,point,100000,&one));
        assert(!messiah_world_actor_spawn(selection,data,sizeof data,7,model,0,1,2,point,100000,&two));
        assert(!messiah_world_actor_spawn(selection,data,sizeof data,7,model,0,1,3,point,100000,&three));
        MessiahWorldActor *x=messiah_world_actor_get(selection,one);
        MessiahWorldActor *y=messiah_world_actor_get(selection,two);
        MessiahWorldActor *z=messiah_world_actor_get(selection,three);
        const MessiahWorldPlayer *player=messiah_world_player(selection);
        assert(!player->player && !player->selected);
        x->actor.header_class=0;x->attached_next=three;
        x->actor.core.header_flags=y->actor.core.header_flags=z->actor.core.header_flags=0x1236;
        assert(messiah_world_player_select(selection,one,1)==-2);
        assert(!player->player && x->actor.core.header_flags==0x1236);
        assert(!messiah_world_player_select(selection,one,2));
        assert(player->player==one && player->selected==one);
        assert(x->actor.core.header_flags==0x1234 && z->actor.core.header_flags==0x1234);
        /* Old chain sets bit2, then new chain clears it, even on overlap. */
        y->attached_next=three;y->actor.header_class=0;
        assert(messiah_world_player_select(selection,two,3)==-2);
        assert(player->player==one && y->actor.core.header_flags==0x1236);
        assert(!messiah_world_player_select(selection,two,4));
        assert(x->actor.core.header_flags==0x1236 && y->actor.core.header_flags==0x1234 && z->actor.core.header_flags==0x1234);
        assert(player->player==two && player->selected==two);
        /* A cyclic or missing new chain fails without marking the old chain. */
        x->attached_next=one;
        assert(messiah_world_player_select(selection,one,100)==-1);
        assert(player->player==two && y->actor.core.header_flags==0x1234);
        x->attached_next=99999;
        assert(messiah_world_player_select(selection,one,100)==-1);
        assert(player->player==two && y->actor.core.header_flags==0x1234);
        x->attached_next=0;y->actor.header_class=0x10;
        /* Header bit10 suppresses old-chain traversal and writes. */
        y->attached_next=two;
        assert(!messiah_world_player_select(selection,one,1));
        assert(y->actor.core.header_flags==0x1234 && player->player==one);
        assert(!messiah_world_player_select(selection,one,2));
        assert(x->actor.core.header_flags==0x1234);
        MessiahCameraState camera={.current_distance=25,.current_angle=30};
        y->attached_next=one;y->ai_category=2;
        float original_y=y->position.positions[0][1];
        assert(messiah_world_camera_source_finish(selection,two,1,1,0,&camera,0)==-2);
        assert(player->player==one && !player->camera_actor_position_valid && camera.angle==0);
        assert(y->position.positions[0][1]==original_y);
        assert(!messiah_world_camera_source_finish(selection,two,1,1,0,&camera,3));
        assert(player->player==two && player->camera_actor_position_valid);
        assert(player->camera_actor_position[1]==original_y+69);
        assert(camera.angle==-512 && camera.distance==0 && camera.target_distance==0 && camera.target_angle==0);
        assert(camera.current_distance==25 && camera.current_angle==30);
        z->actor.runtime_id=-7;
        assert(!messiah_world_camera_source_finish(selection,three,1,0,1,&camera,0));
        assert(player->player==two && player->camera_actor_position[1]==point[1]-69);
        assert(!messiah_world_player_select(selection,one,1));
        assert(!messiah_world_camera(selection));
        {
            uint8_t script[136]={0},records[32];script[56]=1;script[75]=255;script[88]=1;
            script[104]=15;script[108]=200;script[112]=60;
            MessiahCommandLinks links;MessiahCmpCommand command;MessiahCmpSpan operation;
            MessiahCmpProgram program={records,&links,&command,&operation,1,1,0,0,{0,0}};
            assert(!messiah_cmp_load_program(script,sizeof script,0,&program));
            MessiahScalarRun report;size_t budget=100;
            assert(messiah_world_actor_run_script(selection,one,script,sizeof script,&program,NULL,NULL,&budget,&report)==-1);
            assert(!messiah_world_camera(selection));
            MessiahWorldCamera initial={0};initial.script_controls.override_enabled=1;initial.script_controls.override_distance=10;
            assert(!messiah_world_camera_restore(selection,&initial));budget=100;
            assert(!messiah_world_actor_run_script(selection,one,script,sizeof script,&program,NULL,NULL,&budget,&report));
            const MessiahWorldCamera *live=messiah_world_camera(selection);
            assert(live->update.properties.current_distance==200 && live->update.properties.current_angle==60);
            assert(live->script_controls.override_distance==200);
            script[104]=16;script[108]=100;script[112]=40;budget=100;
            assert(!messiah_world_actor_run_script(selection,two,script,sizeof script,&program,NULL,NULL,&budget,&report));
            assert(live->update.properties.current_target_distance==100 && live->update.properties.current_target_angle==40);
            assert(live->script_controls.override_distance==200);
            script[104]=38;script[108]=25;budget=100;
            assert(!messiah_world_actor_run_script(selection,three,script,sizeof script,&program,NULL,NULL,&budget,&report));
            assert(live->update.properties.ground_clearance==25);
            initial=*live;initial.script_controls.interpolate=1;
            assert(!messiah_world_camera_restore(selection,&initial));
            script[104]=15;script[108]=240;budget=100;
            assert(!messiah_world_actor_run_script(selection,two,script,sizeof script,&program,NULL,NULL,&budget,&report));
            assert(live->update.properties.distance==240 && live->update.properties.current_distance==200);
            MessiahWorldCameraSourceControls from_script={.mode=-1};
            assert(!messiah_world_camera_source(selection,one,&from_script,2));
            assert(live->update.desired_position[2]==x->position.positions[0][2]+200);
        }
        MessiahWorldCamera source={0};
        MessiahWorldCameraSourceControls source_controls={.mode=-1,.debug_enabled=1,.debug_up=1};
        MessiahCameraControls pairs={0};
        assert(!messiah_camera_pair(&source.update.properties,&pairs,15,-100,60));
        assert(!messiah_camera_pair(&source.update.properties,&pairs,16,0,40));
        assert(!messiah_world_camera_restore(selection,&source));
        x->ai_category=0;x->actor.core.body_radius=10;
        assert(messiah_world_camera_source(selection,one,&source_controls,1)==-2);
        assert(!memcmp(messiah_world_camera(selection),&source,sizeof source));
        assert(x->position.positions[0][1]==point[1]);
        source_controls.mode=0;
        assert(messiah_world_camera_source(selection,one,&source_controls,100)==-4);
        source_controls.mode=-1;source_controls.linked_lookup=1;x->actor.actor_flags|=0x200;
        assert(messiah_world_camera_source(selection,one,&source_controls,100)==-4);
        source_controls.linked_lookup=0;
        assert(!messiah_world_camera_source(selection,one,&source_controls,2));
        const MessiahWorldCamera *owned=messiah_world_camera(selection);
        assert(owned->update.reference[1]==point[1]+50);
        assert(owned->update.desired_position[1]==point[1]+60 && owned->update.desired_position[2]==point[2]-100);
        assert(owned->update.desired_target[1]==point[1]+40 && owned->update.properties.ground_clearance==70);
        assert(x->position.positions[0][1]==point[1]+69);
        {
            MessiahWorldCamera saved_camera=*owned,locked_camera=*owned;
            memset(locked_camera.euler,0,sizeof locked_camera.euler);locked_camera.timeline_known=0;
            assert(!messiah_world_camera_restore(selection,&locked_camera));
            MessiahWorldLockedCamera locked={0};
            MessiahWorldCameraSourceControls locked_controls=source_controls;
            locked_controls.mode=-1;locked_controls.fixed_smoothing=1;locked_controls.special_mode=1;
            locked_controls.debug_enabled=0;locked_controls.locked_source=&locked;
            float before_y=x->position.positions[0][1];
            assert(!messiah_world_camera_source(selection,one,&locked_controls,10));
            assert(owned->update.reference[1]==before_y);
            assert(owned->update.desired_position[1]==before_y+10 && owned->update.properties.angle==10);
            assert(owned->update.desired_target[2]==x->position.positions[0][2]-100);
            assert(owned->update.properties.ground_clearance==0 && !owned->timeline_known);
            locked.align_player=1;locked.yaw=2;
            float old_orientation[12];memcpy(old_orientation,y->orientation,sizeof old_orientation);
            memset(y->orientation,0,sizeof y->orientation);y->orientation[2]=-1;y->orientation[4]=1;y->orientation[6]=1;
            assert(!messiah_world_player_select(selection,two,10));
            assert(!messiah_world_camera_source(selection,one,&locked_controls,10));
            assert(owned->euler[0]==0 && owned->euler[1]==1024 && owned->euler[2]==0);
            assert(owned->source_yaw_known && owned->source_yaw==0);
            memcpy(y->orientation,old_orientation,sizeof old_orientation);
            locked.align_player=0;locked_camera=*owned;
            assert(!messiah_world_camera_source(selection,one,&locked_controls,10));
            assert(!memcmp(&locked_camera,owned,sizeof locked_camera)); /* Owned yaw0 beats stale supplied yaw2. */
            assert(messiah_world_camera_yaw_set(selection,NAN)==-1);
            assert(!memcmp(&locked_camera,owned,sizeof locked_camera));
            assert(!messiah_world_camera_yaw_set(selection,2));
            assert(!messiah_world_camera_source(selection,one,&locked_controls,10));
            assert(owned->source_yaw==2 && memcmp(owned->update.desired_target,locked_camera.update.desired_target,12));
            locked_camera=*owned;
            locked.player_header_flags=0x400000;
            assert(messiah_world_camera_source(selection,one,&locked_controls,10)==-4);
            assert(!memcmp(&locked_camera,owned,sizeof locked_camera));
            CameraGroundTest ground_test={0};locked.ground_ray=camera_ground_test;locked.ground_context=&ground_test;locked.player_height=17;
            memcpy(old_orientation,y->orientation,sizeof old_orientation);
            memset(y->orientation,0,sizeof y->orientation);y->orientation[0]=y->orientation[4]=y->orientation[8]=1;
            assert(!messiah_world_player_select(selection,two,10));
            assert(!messiah_world_camera_source(selection,one,&locked_controls,10));
            assert(ground_test.calls==2 && ground_test.start[0][1]==locked_camera.update.motion.position[1]+50);
            assert(ground_test.end[0][1]==locked_camera.update.motion.position[1]-50);
            assert(ground_test.start[1][1]==y->position.positions[0][1]+17);
            assert(ground_test.end[1][1]==ground_test.start[1][1]-100);
            assert(!memcmp(owned->update.reference,x->position.positions[4],12));
            assert(!memcmp(owned->update.desired_position,y->position.positions[4],12));
            assert(owned->update.desired_target[2]==y->position.positions[4][2]-10 && owned->update.properties.angle==20);
            locked_camera=*owned;ground_test.calls=0;ground_test.fail=2;
            assert(!messiah_world_player_select(selection,two,10));
            assert(messiah_world_camera_source(selection,one,&locked_controls,10)==-2);
            assert(!memcmp(&locked_camera,owned,sizeof locked_camera));
            assert(messiah_world_player(selection)->player==two);
            {
                /* Resolve old player's scene, stage both real world queries,
                 * then publish carry only after player selection succeeds. */
                MessiahCollisionScene scenes[2]={{.owner=999},{.owner=y->scene}};
                MessiahSceneMoveConfig config={.iterations=1};
                MessiahCollisionWorkspace sw={0},ow={0};
                MessiahWorldCollisionCarry carry=*messiah_world_collision_carry(selection);
                MessiahWorldPlayer player_before=*messiah_world_player(selection);
                int16_t runtime_id=x->actor.runtime_id;x->actor.runtime_id=0;
                assert(messiah_world_camera_source_collision(selection,one,&locked_controls,0,
                    scenes,2,5,&config,&sw,&ow)==-2);
                assert(!memcmp(&locked_camera,owned,sizeof locked_camera));
                assert(!memcmp(&carry,messiah_world_collision_carry(selection),sizeof carry));
                assert(!memcmp(&player_before,messiah_world_player(selection),sizeof player_before));
                scenes[1].owner=998;
                assert(messiah_world_camera_source_collision(selection,one,&locked_controls,10,
                    scenes,2,5,&config,&sw,&ow)==-4);
                assert(!memcmp(&carry,messiah_world_collision_carry(selection),sizeof carry));
                scenes[1].owner=y->scene;
                assert(!messiah_world_camera_source_collision(selection,one,&locked_controls,10,
                    scenes,2,5,&config,&sw,&ow));
                const MessiahWorldCollisionCarry *after=messiah_world_collision_carry(selection);
                assert(after->scale==100 && after->fraction==1 && !after->contacts);
                assert(after->start[1]==y->position.positions[0][1]+17);
                assert(messiah_world_player(selection)->player==one);
                assert(!memcmp(owned->update.desired_position,y->position.positions[4],12));
                /* Ordinary locked camera never needs the collision registry. */
                locked.player_header_flags=0;carry=*after;
                assert(!messiah_world_camera_source_collision(selection,one,&locked_controls,10,
                    NULL,0,0,NULL,NULL,NULL));
                assert(!memcmp(&carry,after,sizeof carry));
                x->actor.runtime_id=runtime_id;
            }
            memcpy(y->orientation,old_orientation,sizeof old_orientation);
            assert(!messiah_world_player_select(selection,one,10));
            assert(!messiah_world_camera_restore(selection,&saved_camera));
        }
        /* Holding source preserves pre-debug target values; finish still runs. */
        source_controls.hold_source=1;source_controls.debug_enabled=0;
        source=*owned;
        assert(!messiah_world_camera_source(selection,one,&source_controls,2));
        assert(!memcmp(owned,&source,sizeof source));
        MessiahWorldCameraLink camera_links[2]={{three,0},{two,one}};
        source_controls.hold_source=0;source_controls.linked_lookup=1;
        source_controls.links_known=1;source_controls.links=camera_links;source_controls.link_count=2;
        y->actor.core.type=0x48;y->orientation[9]=123;
        source=*owned;
        assert(messiah_world_camera_source(selection,one,&source_controls,3)==-2);
        assert(!memcmp(owned,&source,sizeof source));
        assert(!messiah_world_camera_source(selection,one,&source_controls,4));
        assert(owned->update.desired_position[0]==-277 && owned->update.desired_position[1]==500 && owned->update.desired_position[2]==-500);
        assert(owned->update.desired_target[1]==x->position.positions[0][1]+200);
        assert(!memcmp(owned->update.reference,source.update.reference,sizeof source.update.reference));
        assert(owned->update.properties.ground_clearance==source.update.properties.ground_clearance);
        /* First matching wrong type causes ordinary fallback, even if a later
         * matching actor has type48. Only that prefix consumes search budget. */
        camera_links[0].target=one;z->actor.core.type=0;
        assert(!messiah_world_camera_source(selection,one,&source_controls,3));
        assert(owned->update.desired_position[0]==x->position.positions[0][0]);
        assert(owned->update.reference[1]==x->position.positions[0][1]+50);
        MessiahWorldFixedCamera fixed_camera={.matrix={1,0,0,0,1,0,0,0,1,10,0,0},.offset={1,2,3},.angle=45};
        source_controls.mode=0;source_controls.fixed_source=&fixed_camera;
        source=*owned;
        assert(messiah_world_camera_source(selection,one,&source_controls,2)==-4);
        assert(!memcmp(owned,&source,sizeof source));
        source.view_known=1;source.width=640;source.height=480;
        source.view[0]=source.view[4]=source.view[8]=1;source.update.motion.position[2]=33;
        assert(!messiah_world_camera_restore(selection,&source));
        assert(!messiah_world_camera_source(selection,one,&source_controls,2));
        assert(owned->update.desired_position[0]==11 && owned->update.desired_position[2]==3);
        assert(owned->update.desired_target[2]==503 && owned->update.properties.ground_clearance==0);
        assert(owned->projection_known && owned->projection.angle_y==45);
        assert(owned->planes[4][2]==1 && owned->planes[4][3]==-33);
        assert(owned->update.motion.position[2]==33);
        source_controls.fixed_source=NULL;source_controls.detached_known=1;
        source_controls.detached_angle=45;source_controls.detached_yaw=0;
        x->attached_next=two;y->attached_next=one;y->actor.core.type=0;
        source=*owned;
        assert(messiah_world_camera_source(selection,one,&source_controls,100)==-1);
        assert(!memcmp(owned,&source,sizeof source));
        y->attached_next=0;y->actor.core.type=0x81;y->position.positions[0][1]=100;
        assert(!messiah_world_camera_source(selection,one,&source_controls,5));
        float delta=100-x->position.positions[0][1];
        assert(owned->update.properties.angle==delta);
        assert(owned->update.reference[1]==x->position.positions[4][1]);
        assert(owned->update.desired_target[1]==x->position.positions[4][1]+delta);
        assert(owned->update.desired_target[2]==x->position.positions[4][2]-100);
        assert(owned->update.properties.ground_clearance==0);
        x->attached_next=0;
        source=*owned;source.timeline_known=1;source.timeline.flags=3;source.timeline.step=12;
        assert(!messiah_world_camera_restore(selection,&source));
        const float position_bounds[2]={10,10},target_bounds[2]={12,9};
        const MessiahCameraMotion main_snapshot={{222,0,0},{0,0,444}};
        assert(!messiah_world_camera_timeline_begin(selection,position_bounds,target_bounds,&main_snapshot));
        assert(owned->timeline.active && owned->timeline.time==10 && owned->timeline.previous_time==10);
        assert(owned->timeline.end==10 && owned->timeline.step==1 && !owned->timeline.flags);
        assert(!memcmp(&owned->timeline.saved,&main_snapshot,sizeof main_snapshot));
        {
            uint8_t bytes[304]={0};bytes[28]=1;bytes[30]=2;
            memcpy(bytes+128,"intro",6);bytes[144]=2;bytes[148]=1;
            memcpy(bytes+152,position_bounds,8);memcpy(bytes+184,target_bounds,8);
            const float target[3]={20,21,22},position[3]={16,17,18};
            memcpy(bytes+196,target,12);memcpy(bytes+220,position,12);memcpy(bytes+268,position,12);bytes[256]=20;
            Messiah3dx view;assert(!messiah_3dx_open(&view,bytes,sizeof bytes,NULL,0,NULL,0));
            uint32_t old_x=x->scene,old_y=y->scene;x->scene=701;y->scene=702;
            assert(messiah_world_camera_sequences_load(selection,701,&view,3,1)==-2);
            assert(!messiah_world_camera_sequences_load(selection,701,&view,3,100000));
            assert(messiah_world_camera_sequences_load(selection,701,&view,3,100000)==-1);
            memset(bytes,0xff,sizeof bytes); /* Registry retains neither file bytes nor their pointers. */
            assert(!messiah_world_player_select(selection,two,10));
            size_t index=0;uint8_t matched=99;
            MessiahWorldCamera inactive=*owned;inactive.timeline.active=0;
            inactive.euler[0]=1;inactive.euler[1]=2;inactive.euler[2]=3;
            assert(!messiah_world_camera_restore(selection,&inactive));
            MessiahCameraModeState mode={.mode=0,.request=99,.fixed_source=77};
            MessiahCameraModeControls gates={.audio_available=1,.restore_angle=123,.restore_field1c4=456};
            uint8_t sound=99;
            {
                uint8_t script[142]={0};script[56]=1;script[75]=255;script[88]=1;
                script[104]=60;script[105]=0x88;script[116]=6;memcpy(script+136,"INTRO",6);
                uint8_t records[32];MessiahCommandLinks links;MessiahCmpCommand command;MessiahCmpSpan operation;
                MessiahCmpProgram program={records,&links,&command,&operation,1,1,0,0,{0,0}};
                assert(!messiah_cmp_load_program(script,sizeof script,0,&program));
                uint64_t token=99;
                assert(messiah_world_camera_command_token(0,104,&token)==-1 && token==99);
                assert(!messiah_world_camera_command_token(1,104,&token));
                assert(token==((UINT64_C(1)<<32)|104));
                assert(messiah_world_camera_program_load(selection,1,script,sizeof script,&program,10,1)==-2);
                assert(!messiah_world_camera_program_load(selection,1,script,sizeof script,&program,10,10000));
                assert(messiah_world_camera_program_load(selection,1,script,sizeof script,&program,10,10000)==-1);
                size_t cached=99;uint8_t pending=99;
                {
                    MessiahCmpSpan spans[2]={operation,operation};MessiahCmpProgram batch=program;
                    batch.operations=spans;batch.operation_count=batch.operation_capacity=2;
                    uint64_t rolled_back;assert(!messiah_world_camera_command_token(2,104,&rolled_back));
                    assert(messiah_world_camera_program_load(selection,2,script,sizeof script,&batch,100,10000)==-1);
                    assert(messiah_world_camera_command_state(selection,rolled_back,&cached,&pending,10)==-4);
                    assert(cached==99 && pending==99);
                    spans[1].offset=sizeof script;
                    assert(messiah_world_camera_program_load(selection,2,script,sizeof script,&batch,100,10000)==-1);
                    assert(messiah_world_camera_command_state(selection,rolled_back,&cached,&pending,10)==-4);
                    /* First operation consumes one step and existing cache scan another;
                     * remaining zero budget fails at second operation after first allocation. */
                    assert(messiah_world_camera_program_load(selection,2,script,sizeof script,&batch,2,10000)==-2);
                    assert(messiah_world_camera_command_state(selection,rolled_back,&cached,&pending,10)==-4);
                }
                assert(!messiah_world_camera_command_state(selection,token,&cached,&pending,10) && cached==0 && pending==1);
                assert(messiah_world_camera_command_run(selection,one,token,&main_snapshot,&mode,&gates,&sound,0)==-2);
                assert(!messiah_world_camera_command_state(selection,token,&cached,&pending,10) && pending==1);
                {
                    uint8_t missing[38];memcpy(missing,script+104,38);memcpy(missing+32,"WRONG",6);missing[4]=9;
                    assert(!messiah_world_camera_command_load(selection,54,missing,sizeof missing,10,10000));
                    memset(missing,0xff,sizeof missing);
                    MessiahCameraModeState before_mode=mode;uint8_t unused_sound=99;
                    assert(messiah_world_camera_command_run(selection,one,54,&main_snapshot,&mode,&gates,&unused_sound,10)==-1);
                    assert(!memcmp(&mode,&before_mode,sizeof mode) && unused_sound==99);
                    assert(!messiah_world_camera_command_state(selection,54,&cached,&pending,10) && cached==9 && pending==1);
                }
                unsigned sounds=0,overrides=0;
                MessiahWorldCameraScript camera_script={1,&main_snapshot,&mode,&gates,10,camera_sound_test,&sounds};
                MessiahScriptCalls calls={.context=&overrides,.max_call_depth=1,.camera_sequence=camera_override_test};
                MessiahScalarRun report;size_t budget=100;
                MessiahWorldCamera unchanged=*owned;
                assert(messiah_world_actor_run_script(selection,one,script,sizeof script,&program,NULL,NULL,&budget,&report)==-1);
                assert(!memcmp(owned,&unchanged,sizeof unchanged) && mode.mode==0);
                budget=100;
                assert(messiah_world_actor_run_script_camera(selection,one,script,sizeof script,&program,NULL,&calls,&camera_script,&budget,&report)==-1);
                assert(overrides==1 && sounds==0 && !memcmp(owned,&unchanged,sizeof unchanged));
                camera_script.sound6=NULL;budget=100;
                assert(messiah_world_actor_run_script_camera(selection,one,script,sizeof script,&program,NULL,NULL,&camera_script,&budget,&report)==-1);
                assert(sounds==0 && !memcmp(owned,&unchanged,sizeof unchanged));
                camera_script.sound6=camera_sound_test;camera_script.resource=2;budget=100;
                assert(messiah_world_actor_run_script_camera(selection,one,script,sizeof script,&program,NULL,NULL,&camera_script,&budget,&report)==-1);
                assert(sounds==0 && !memcmp(owned,&unchanged,sizeof unchanged));
                camera_script.resource=1;budget=100;
                assert(!messiah_world_actor_run_script_camera(selection,one,script,sizeof script,&program,NULL,NULL,&camera_script,&budget,&report));
                assert(report.operations==1 && script[105]==0x88 && !memcmp(script+136,"INTRO",6));
                assert(!messiah_world_camera_command_state(selection,token,&index,&pending,10));
                matched=!pending;sound=(uint8_t)sounds;
                {
                    uint8_t missing[38]={60,0x88};missing[12]=6;memcpy(missing+32,"WRONG",6);
                    assert(!messiah_world_camera_command_load(selection,55,missing,sizeof missing,10,10000));
                    uint8_t ignored_sound;
                    assert(!messiah_world_camera_command_run(selection,one,55,&main_snapshot,&mode,&gates,&ignored_sound,10));
                    assert(!messiah_world_camera_command_state(selection,55,&cached,&pending,10) && cached==0 && pending==1);
                }
                assert(!messiah_world_camera_command_state(selection,token,&cached,&pending,10) && cached==0 && pending==0);
                {
                    uint8_t second[288]={0};second[28]=2;memcpy(second+128,"other",6);memcpy(second+208,"intro",6);
                    Messiah3dx other_view;assert(!messiah_3dx_open(&other_view,second,sizeof second,NULL,0,NULL,0));
                    assert(!messiah_world_camera_sequences_load(selection,702,&other_view,2,100000));
                    budget=100;
                    assert(!messiah_world_actor_run_script_camera(selection,two,script,sizeof script,&program,NULL,NULL,&camera_script,&budget,&report));
                    uint32_t record_scene,player_scene;size_t bound;
                    assert(!messiah_world_camera_sequence_binding(selection,&record_scene,&player_scene,&bound));
                    assert(record_scene==702 && bound==0); /* Original shared cache uses ordinal, not a fresh INTRO lookup at1. */
                    budget=100;
                    assert(!messiah_world_actor_run_script_camera(selection,one,script,sizeof script,&program,NULL,NULL,&camera_script,&budget,&report));
                    assert(sounds==sound);
                }
                MessiahScriptCameraSequence request={.index=99};script[141]='x';
                assert(messiah_script_camera_sequence_decode(script+104,38,&request)==-1 && request.index==99);
                script[105]=8;
                assert(messiah_script_camera_sequence_decode(script+104,32,&request)==-1 && request.index==99);
                script[105]=0;script[108]=7;
                assert(!messiah_script_camera_sequence_decode(script+104,32,&request));
                assert(request.index==7 && !request.name && !request.name_size);
            }
            assert(mode.mode==-1 && mode.request==-1 && mode.fixed_source==0 && mode.field1c4==456);
            assert(owned->euler[0]==0 && owned->euler[1]==0 && owned->euler[2]==0 && owned->update.properties.angle==123);
            assert(sound==(y->actor.core.type!=8) && index==0 && matched==1);
            mode.mode=1;sound=99; /* OLD active timeline blocks transition despite stale controls.special=0. */
            assert(!messiah_world_camera_sequence_activate(selection,one,NULL,0,&index,&matched,&main_snapshot,&mode,&gates,&sound,3));
            assert(mode.mode==1 && sound==0);
            assert(matched==0); /* Cached activation does not search by name. */
            uint32_t record_scene,player_scene;size_t bound;
            assert(!messiah_world_camera_sequence_binding(selection,&record_scene,&player_scene,&bound));
            assert(record_scene==701 && player_scene==702 && bound==0);
            index=9;matched=99;MessiahWorldCamera before=*owned;
            MessiahCameraModeState old_mode=mode;sound=99;
            assert(messiah_world_camera_sequence_activate(selection,one,NULL,0,&index,&matched,&main_snapshot,&mode,&gates,&sound,3)==-1);
            assert(!memcmp(&mode,&old_mode,sizeof mode) && sound==99);
            assert(index==9 && matched==99 && !memcmp(&before,owned,sizeof before));
            x->scene=old_x;y->scene=old_y;
        }
        assert(!messiah_world_camera_timeline_control(selection,1,8,3));
        assert(!messiah_world_camera_timeline_control(selection,1,0x26,1));
        assert(owned->timeline.flags==2);
        assert(!messiah_world_camera_timeline_control(selection,1,0x24,4));
        assert(!messiah_world_camera_timeline_control(selection,1,0x23,3));
        assert(owned->timeline.flags==2);
        assert(!messiah_world_camera_timeline_control(selection,1,8,0));
        {
            uint8_t script[136]={0};script[56]=1;script[75]=255;script[88]=1;
            script[104]=4;script[108]=94;script[112]=2;script[114]=0xd0;script[115]=7;
            uint8_t records[32];MessiahCommandLinks links;MessiahCmpCommand command;MessiahCmpSpan operation;
            MessiahCmpProgram program={records,&links,&command,&operation,1,1,0,0,{0,0}};
            assert(!messiah_cmp_load_program(script,sizeof script,0,&program));
            MessiahScalarRun report;size_t budget=100;
            assert(!messiah_world_actor_run_script(selection,one,script,sizeof script,&program,NULL,NULL,&budget,&report));
            assert(report.operations==1);
        }
        assert(owned->timeline.step==2);
        MessiahCameraTracks tracks={.fixed={{16,17,18},{20,21,22}}};
        source_controls.mode=-1;source_controls.hold_source=1;source_controls.tracks=NULL;
        assert(!messiah_world_camera_source(selection,one,&source_controls,2));
        assert(owned->timeline.active && owned->timeline.time==12 && owned->timeline.previous_time==10);
        assert(owned->update.desired_position[0]==16 && owned->update.motion.position[2]==33);
        assert(!messiah_world_camera_source(selection,one,&source_controls,2));
        assert(!owned->timeline.active && owned->timeline.time==14 && owned->timeline.previous_time==12);
        assert(owned->update.motion.position[0]==222 && owned->update.motion.target[2]==444);
        source=*owned;source_controls.special_mode=1;
        assert(!messiah_world_camera_source(selection,one,&source_controls,2));
        assert(!memcmp(owned,&source,sizeof source)); /* Owned inactive beats stale caller flag. */
        source.timeline.active=1;source.timeline.flags=1;
        assert(!messiah_world_camera_restore(selection,&source));
        source_controls.tracks=&tracks;tracks.position_count=1;tracks.position_keys=NULL;
        assert(messiah_world_camera_source(selection,one,&source_controls,2)==-1);
        assert(!memcmp(owned,&source,sizeof source));
        tracks.position_count=0;
        assert(!messiah_world_camera_source(selection,one,&source_controls,2));
        assert(owned->update.motion.position[0]==16 && owned->update.motion.target[2]==22);
        /* The owned motion stage uses live selected actor flags, ignoring
         * a caller snapshot claiming no actor and flag20000. */
        memset(&source,0,sizeof source);source.script_controls.interpolate=1;source.update.properties.valid=31;source.update.property_speed=1;
        source.update.reference[0]=-100;source.update.desired_position[0]=65;source.update.desired_target[0]=65;
        assert(!messiah_world_camera_restore(selection,&source));
        x->actor.core.flags=0;
        MessiahCameraUpdateControls advance={.motion={.actor_flags=0x20000},.skip_zero_clearance=1};
        MessiahSceneMoveConfig camera_config={.iterations=1};uint32_t camera_flags;uint8_t camera_snap;
        assert(!messiah_world_camera_advance(selection,NULL,0,0,&camera_config,NULL,NULL,&advance,&camera_flags,&camera_snap));
        assert(!camera_snap && !camera_flags && messiah_world_camera(selection)->update.motion.position[0]==5);
        {
            /* Live view follows translated CURRENT motion, never desired.
             * Source-built planes/projection must not be recomputed here. */
            source=*messiah_world_camera(selection);source.update.desired_target[2]=65;
            source.update.translation_mode=1;source.update.translation[0]=2;
            for (unsigned i=0;i<5;++i) source.planes[i][3]=(float)i+17;
            source.projection_known=1;
            assert(!messiah_world_camera_restore(selection,&source));
            const float up[3]={0,1,0};float expected[12];
            assert(!messiah_world_camera_advance_view(selection,NULL,0,0,&camera_config,NULL,NULL,
                &advance,up,&camera_flags,&camera_snap));
            const MessiahWorldCamera *result=messiah_world_camera(selection);
            assert(result->view_known && !camera_snap && !camera_flags);
            assert(!messiah_camera_view(result->update.motion.position,result->update.motion.target,up,expected));
            assert(!memcmp(expected,result->view,sizeof expected));
            assert(result->update.motion.position[0]!=result->update.desired_position[0]);
            assert(!memcmp(source.planes,result->planes,sizeof source.planes));
            assert(!memcmp(&source.projection,&result->projection,sizeof source.projection));
            source=*result;MessiahWorldCollisionCarry carry=*messiah_world_collision_carry(selection);
            float invalid_up[3]={0,NAN,0};camera_flags=77;camera_snap=99;
            assert(messiah_world_camera_advance_view(selection,NULL,0,0,&camera_config,NULL,NULL,
                &advance,invalid_up,&camera_flags,&camera_snap)==-1);
            assert(!memcmp(&source,result,sizeof source));
            assert(!memcmp(&carry,messiah_world_collision_carry(selection),sizeof carry));
            assert(camera_flags==77 && camera_snap==99);
        }
        {
            /* A late view failure must undo source_finish's player/chain and
             * debug-position changes, not just the later motion stage. */
            uint16_t rollback[3];float up[3]={0,1,0};
            MessiahWorldLockedCamera locked={0};
            MessiahWorldCameraFrame frame={
                .source={.mode=-1,.fixed_smoothing=1,.debug_enabled=1,.debug_up=1,.locked_source=&locked},
                .update={.skip_zero_clearance=1},.up=up,.actor_budget=10,
                .rollback_flags=rollback,.rollback_capacity=3};
            x->attached_next=three;y->attached_next=0;z->attached_next=0;
            y->actor.header_class=0;x->actor.runtime_id=0;
            assert(!messiah_world_player_select(selection,two,10));
            x->actor.core.header_flags=0x82;y->actor.core.header_flags=0x40;z->actor.core.header_flags=0x22;
            source=*messiah_world_camera(selection);source.script_controls.interpolate=0;
            source.update.translation_mode=0;source.timeline_known=0;
            assert(!messiah_world_camera_restore(selection,&source));
            MessiahWorldPlayer before_player=*player;
            MessiahWorldCollisionCarry before_carry=*messiah_world_collision_carry(selection);
            float before_position[3];memcpy(before_position,x->position.positions[0],12);
            camera_flags=77;camera_snap=99;up[1]=NAN;
            assert(messiah_world_camera_frame(selection,one,NULL,0,0,&camera_config,NULL,NULL,
                &frame,&camera_flags,&camera_snap)==-1);
            assert(!memcmp(&source,messiah_world_camera(selection),sizeof source));
            assert(!memcmp(&before_player,player,sizeof before_player));
            assert(!memcmp(&before_carry,messiah_world_collision_carry(selection),sizeof before_carry));
            assert(!memcmp(before_position,x->position.positions[0],12));
            assert(x->actor.core.header_flags==0x82 && y->actor.core.header_flags==0x40 && z->actor.core.header_flags==0x22);
            assert(camera_flags==77 && camera_snap==99);
            up[1]=1;frame.rollback_capacity=2;
            assert(messiah_world_camera_frame(selection,one,NULL,0,0,&camera_config,NULL,NULL,
                &frame,&camera_flags,&camera_snap)==-2);
            assert(!memcmp(&source,messiah_world_camera(selection),sizeof source));
            frame.rollback_capacity=3;
            assert(!messiah_world_camera_frame(selection,one,NULL,0,0,&camera_config,NULL,NULL,
                &frame,&camera_flags,&camera_snap));
            const MessiahWorldCamera *after=messiah_world_camera(selection);
            assert(after->view_known && camera_snap && !camera_flags);
            assert(player->player==one && player->selected==one);
            assert(x->position.positions[0][1]==before_position[1]+69);
            assert(x->actor.core.header_flags==0x80 && y->actor.core.header_flags==0x42 && z->actor.core.header_flags==0x20);
            assert(after->update.desired_position[1]==before_position[1]+10);
            assert(!memcmp(after->update.motion.position,after->update.desired_position,12));
            /* A failed frame must not consume a scripted camera time step. */
            MessiahCameraTracks frame_tracks={.fixed={{1,2,3},{4,5,6}}};
            const float bounds[2]={0,10};MessiahCameraMotion main_camera=after->update.motion;
            assert(!messiah_world_camera_timeline_begin(selection,bounds,bounds,&main_camera));
            frame.source.fixed_smoothing=0;frame.source.debug_enabled=0;
            frame.source.tracks=&frame_tracks;
            source=*messiah_world_camera(selection);up[1]=NAN;
            assert(messiah_world_camera_frame(selection,one,NULL,0,0,&camera_config,NULL,NULL,
                &frame,&camera_flags,&camera_snap)==-1);
            assert(!memcmp(&source,messiah_world_camera(selection),sizeof source));
            up[1]=1;
            assert(!messiah_world_camera_frame(selection,one,NULL,0,0,&camera_config,NULL,NULL,
                &frame,&camera_flags,&camera_snap));
            after=messiah_world_camera(selection);
            assert(after->timeline.time==1 && after->timeline.previous_time==0);
            assert(!memcmp(&after->update.motion,&frame_tracks.fixed,sizeof frame_tracks.fixed));
        }
        assert(!messiah_world_actor_remove(selection,one));
        assert(!player->player && !player->selected);
        assert(messiah_world_player_select(selection,one,100)==-1);
        messiah_world_actors_destroy(selection);
    }
    {
        MessiahWorldActors *family=NULL;uint64_t parent,source,child=999;
        assert(!messiah_world_actors_create(3,100000,&family));
        assert(!messiah_world_actor_spawn(family,data,sizeof data,7,model,0,1,1,point,100000,&parent));
        assert(!messiah_world_actor_spawn(family,data,sizeof data,7,model,0,1,2,point,100000,&source));
        MessiahWorldActor *p=messiah_world_actor_get(family,parent);
        MessiahWorldActor *root=messiah_world_actor_get(family,source);
        p->animation_source=source;
        float matrix[12],angles[3]={12,-3,7};
        for (unsigned i=0;i<12;++i) {matrix[i]=(float)i+0.25f;p->orientation[i]=-(float)i;}
        for (unsigned mode=0;mode<6;++mode) {
            data[h+8]=(mode==1 || mode==4)?8:0;
            root->actor.core.type=mode>=4?0x20:0;
            uint64_t owner=mode==3?0:parent;
            const float *input=(mode==2 || mode==3)?NULL:matrix;
            assert(!messiah_world_actor_spawn_parented(family,data,sizeof data,7,model,0,1,3,
                point,owner,input,angles,100000,&child));
            MessiahWorldActor *c=messiah_world_actor_get(family,child);
            assert(c->animation_source==(mode>=3?0:(mode==1?source:parent)));
            for (unsigned i=0;i<12;++i) {
                float expected=mode>=3?((i==0 || i==4 || i==8)?1:0):
                    (mode==2?p->orientation[i]:matrix[i]);
                assert(c->orientation[i]==expected && c->rotation_alternate[i]==expected);
                assert(c->previous_orientation[i]==0);
            }
            assert(!memcmp(c->rotation_delta,angles,sizeof angles));
            assert(!messiah_world_actor_remove(family,child));
        }
        data[h+8]=0;child=999;
        size_t count=messiah_world_actor_count(family);
        assert(messiah_world_actor_spawn_parented(family,data,sizeof data,7,model,0,1,3,
            point,UINT64_MAX,matrix,angles,100000,&child)==-1);
        p->animation_source=UINT64_MAX;
        assert(messiah_world_actor_spawn_parented(family,data,sizeof data,7,model,0,1,3,
            point,parent,matrix,angles,100000,&child)==-1);
        p->animation_source=source;root->actor.core.type=0;
        float invalid[3]={0};uint32_t nan=0x7fc00000;memcpy(invalid,&nan,4);
        assert(messiah_world_actor_spawn_parented(family,data,sizeof data,7,model,0,1,3,
            point,parent,matrix,invalid,100000,&child)==-1);
        assert(messiah_world_actor_spawn_parented(family,data,sizeof data,7,model,0,1,3,
            point,parent,matrix,angles,0,&child)==-2);
        assert(child==999 && messiah_world_actor_count(family)==count);
        messiah_world_actors_destroy(family);
    }
    {
        MessiahWorldActor *b=messiah_world_actor_get(world,second);
        uint8_t ta=a->actor.core.type,tb=b->actor.core.type;
        uint16_t flags=b->actor.core.header_flags;int32_t value=99;
        a->actor.core.type=1;b->actor.core.type=8;a->animation_source=second;
        b->actor.core.header_flags=0;
        assert(!messiah_world_actor_view_query(world,first,3,&value) && value==4);
        assert(!messiah_world_actor_view_query(world,first,INT32_MAX,&value) && value==INT32_MIN);
        assert(!messiah_world_actor_view_query(world,first,-1,&value) && !value);
        b->actor.core.header_flags=2;b->animation_source=UINT64_MAX;
        assert(!messiah_world_actor_view_query(world,first,3,&value) && !value);
        b->actor.core.type=1;value=99;
        assert(messiah_world_actor_view_query(world,first,3,&value)==-1 && value==99);
        b->animation_source=first;
        assert(messiah_world_actor_view_query(world,first,3,&value)==-1 && value==99);
        a->animation_source=b->animation_source=0;a->actor.core.type=ta;b->actor.core.type=tb;
        b->actor.core.header_flags=flags;
    }
    uint8_t anim[44]={0};anim[0]=2;anim[2]=2;anim[6]=128;anim[7]=63;anim[8]=1;
    anim[20]=anim[32]=36;anim[43]=64;
    uint8_t idx[128]={0},action_bytes[82]={0};idx[0]='A';idx[124]=44;
    action_bytes[32]=1;action_bytes[52]=2;action_bytes[56]=255;action_bytes[58]=100;
    memset(action_bytes+64,255,12);action_bytes[80]='A';
    MessiahAnimationArchive archive;MessiahCmpAction action={0};
    assert(!messiah_animation_archive_open(&archive,idx,sizeof idx,anim,sizeof anim));
    MessiahAnimationRandom random={{1,2,3}},saved=random;
    {
        /* Constructor 445708 stores the null result from 440910 for an
         * action with no groups, without consuming RNG or changing ordinal. */
        uint8_t empty[52]={0};MessiahCmpAction empty_action={0};
        MessiahWorldActor *b=messiah_world_actor_get(world,second), before=*b;
        assert(messiah_world_actor_prepare_animation(world,second,empty,sizeof empty,
            &empty_action,&archive,&random,0,0)==-2);
        assert(!memcmp(b,&before,sizeof before) && !memcmp(&random,&saved,sizeof random));
        assert(!messiah_world_actor_prepare_animation(world,second,empty,sizeof empty,
            &empty_action,&archive,&random,0,10000));
        assert(b->animation_ready && b->playback.action==b->action_record);
        assert(!b->playback.group && b->selected_group==SIZE_MAX);
        assert(!b->animations.group_count && !b->animations.part_count);
        assert(!memcmp(&random,&saved,sizeof random));
        before=*b;
        /* Empty action initialization does not implement the rigid actor tick. */
        assert(messiah_world_actor_update_pose(world,second,10000)==-1);
        assert(!memcmp(b,&before,sizeof before));
    }

    assert(messiah_world_actor_prepare_animation(world,first,action_bytes,sizeof action_bytes,&action,&archive,&random,0,0)==-2);
    assert(!a->animation_ready && !memcmp(&random,&saved,sizeof random));
    action_bytes[80]='B';
    assert(messiah_world_actor_prepare_animation(world,first,action_bytes,sizeof action_bytes,&action,&archive,&random,0,10000)==-1);
    assert(!a->animation_ready && !memcmp(&random,&saved,sizeof random));action_bytes[80]='A';
    action_bytes[64]=1;action_bytes[65]=action_bytes[66]=action_bytes[67]=0;
    assert(messiah_world_actor_prepare_animation(world,first,action_bytes,sizeof action_bytes,&action,&archive,&random,0,10000)==-1);
    assert(!a->animation_ready && !memcmp(&random,&saved,sizeof random));
    memset(action_bytes+64,255,4);anim[6]=anim[7]=0;
    assert(messiah_world_actor_prepare_animation(world,first,action_bytes,sizeof action_bytes,&action,&archive,&random,0,10000)==-1);
    assert(!a->animation_ready && !memcmp(&random,&saved,sizeof random));anim[6]=128;anim[7]=63;
    assert(!messiah_world_actor_prepare_animation(world,first,action_bytes,sizeof action_bytes,&action,&archive,&random,0,10000));
    assert(a->animation_ready && a->selected_group==0 && a->animations.part_count==1);
    assert(a->animations.groups[0].sequence.parts==a->animations.parts);
    {
        assert(!messiah_world_collision_carry(NULL));
        const MessiahWorldCollisionCarry *shared=messiah_world_collision_carry(world);
        assert(shared && shared->fraction==0);
        MessiahWorldCollisionCarry original=*shared;
        float saved_gravity=a->actor.core.gravity;uint16_t saved_radius=a->actor.core.feet_radius;
        a->actor.core.gravity=NAN;a->actor.core.feet_radius=2;
        MessiahWorldActor snapshot=*a;
        MessiahSceneMoveConfig config={0,0,0,1,1,1,1,1};
        MessiahCollisionWorkspace sw={0},ow={0};float offset[3]={0};
        /* Primary query succeeds with fraction1, response then fails: shared
         * state must stay at its prior fraction0 together with the actor. */
        assert(messiah_world_actor_apply_ground_motion(world,first,offset,NULL,0,SIZE_MAX,
            0,&config,&sw,&ow)==-1);
        assert(!memcmp(a,&snapshot,sizeof snapshot));
        assert(!memcmp(shared,&original,sizeof original));
        a->actor.core.gravity=saved_gravity;a->actor.core.feet_radius=saved_radius;
    }
    MessiahWorldActor before_pose=*a;
    assert(messiah_world_actor_update_pose(world,first,0)==-2);
    assert(!memcmp(a,&before_pose,sizeof *a));
    assert(!messiah_world_actor_update_pose(world,first,10000));
    assert(a->pose_updates==1 && a->pose_count==1 && a->poses && a->playback.phase==65536);
    int32_t current_frame=-1;assert(!messiah_world_actor_frame_query(world,first,&current_frame) && current_frame==1);
    float previous_pose[12];memcpy(previous_pose,a->poses,sizeof previous_pose);
    a->actor.state|=0x10000; /*194 must not suppress the188 clock. */
    a->actor.actor_flags|=0x200;before_pose=*a;
    assert(messiah_world_actor_update_pose(world,first,10000)==-4);
    assert(!memcmp(a,&before_pose,sizeof *a) && !memcmp(a->poses,previous_pose,sizeof previous_pose));
    a->actor.actor_flags&=~0x200u;a->pose.flags|=0x10000;before_pose=*a;
    assert(messiah_world_actor_update_pose(world,first,10000)==-1);
    assert(!memcmp(a,&before_pose,sizeof *a) && !memcmp(a->poses,previous_pose,sizeof previous_pose));
    a->pose.flags&=~0x10000u;
    uint16_t header_before_clock=a->actor.core.header_flags;
    assert(!messiah_world_actor_update_pose(world,first,10000));
    assert(a->pose_updates==2 && a->animation_events==(header_before_clock|8) && a->actor.active_time==0 && (a->actor.state&0x10000));
    int32_t ended=-1;
    assert(!messiah_actor_query(&a->actor,1,-1,&ended) && ended==8);
    /* Script consumes +180 bit8 before next eligible clock. A stale diagnostic
     * mirror must not resurrect it or overwrite another +180 flag. */
    a->actor.core.header_flags=(a->actor.core.header_flags & (uint16_t)~8u) | 0x100;
    uint16_t consumed_flags=a->actor.core.header_flags;
    a->playback.phase=0;
    assert(!messiah_world_actor_update_pose(world,first,10000));
    assert(!messiah_actor_query(&a->actor,1,-1,&ended) && ended==0);
    assert(a->actor.core.header_flags==consumed_flags && a->animation_events==consumed_flags);
    assert(!memcmp(a->requested_position,a->position.positions[0],3*sizeof(float)));
    {
        MessiahWorldActor *parent=messiah_world_actor_get(world,second);
        MessiahWorldActor saved_child=*a,saved_parent=*parent;
        float saved_pose[12];memcpy(saved_pose,a->poses,sizeof saved_pose);
        a->attached_next=parent->attached_next=0;
        a->actor.core.type=parent->actor.core.type=0;
        uint64_t order[]={first,second};
        MessiahWorldActiveList active[2]={{order,2},{NULL,0}};
        assert(!messiah_world_actor_attach(world,second,first,-1,-1,active,2));
        float matrix[12]={0,0,-1,0,1,0,1,0,0,100,200,300};
        memcpy(parent->orientation,matrix,sizeof matrix);
        /* A binding is directly to parent78, not parent's effective matrix,
         * parent position18, child position, or a recursively bound ancestor. */
        parent->model_orientation_source=first;
        parent->effective_orientation[9]=-500;
        a->action_record[6]=1;a->action_rotation[0]=123;
        a->rotation_delta[0]=99;
        a->playback.previous_group=a->playback.group;
        a->playback.previous_frame=1;a->playback.blend_left=2;a->playback.blend_total=4;
        MessiahWorldActor before=*a,parent_before=*parent;
        assert(messiah_world_actor_update_pose(world,first,10000)==-4);
        assert(messiah_world_actor_evaluate_bound_pose(world,first,0)==-2);
        assert(!memcmp(a,&before,sizeof before) && !memcmp(parent,&parent_before,sizeof parent_before));
        assert(!memcmp(a->poses,saved_pose,sizeof saved_pose));
        a->model_orientation_source=UINT64_MAX;
        MessiahWorldActor missing=*a;
        assert(messiah_world_actor_evaluate_bound_pose(world,first,10000)==-1);
        assert(!memcmp(a,&missing,sizeof missing));
        a->model_orientation_source=second;
        parent->orientation[0]=NAN;before=*a;parent_before=*parent;
        assert(messiah_world_actor_evaluate_bound_pose(world,first,10000)==-1);
        assert(!memcmp(a,&before,sizeof before) && !memcmp(parent,&parent_before,sizeof parent_before));
        parent->orientation[0]=0;
        assert(!messiah_world_actor_evaluate_bound_pose(world,first,10000));
        assert(!memcmp(a->poses,matrix,sizeof matrix));
        assert(a->playback.phase==saved_child.playback.phase);
        assert(a->playback.blend_left==2 && a->pose.blend==0.5f);
        assert(!memcmp(a->requested_position,saved_child.requested_position,12));
        assert(!memcmp(a->position.positions,saved_child.position.positions,sizeof a->position.positions));
        assert(a->rotation_delta[0]==99 && a->orientation[9]==saved_child.orientation[9]);
        MessiahDcrVertex vertex={.node=0,.position={1,2,3},.weight=1};
        uint8_t record[10]={0};MessiahSkinPoint point1,point2;
        assert(!messiah_skin_record(record,sizeof record,&vertex,1,a->poses,a->pose_count,0,&point1));
        assert(point1.position[0]==103 && point1.position[1]==202 && point1.position[2]==299);
        parent->orientation[9]+=10;parent->orientation[11]-=20;
        assert(!messiah_world_actor_evaluate_bound_pose(world,first,10000));
        assert(!messiah_skin_record(record,sizeof record,&vertex,1,a->poses,a->pose_count,0,&point2));
        assert(point2.position[0]==113 && point2.position[1]==202 && point2.position[2]==279);
        assert(a->playback.phase==saved_child.playback.phase);
        assert(a->playback.blend_left==2 && a->pose.blend==0.5f);
        float *owned=a->poses;*a=saved_child;a->poses=owned;
        memcpy(a->poses,saved_pose,sizeof saved_pose);*parent=saved_parent;
    }
    {
        uint8_t bytes[136]={0},records[32];bytes[56]=1;bytes[75]=255;bytes[88]=1;bytes[104]=6;
        float x=5;memcpy(bytes+108,&x,4);
        MessiahCommandLinks link;MessiahCmpCommand command;MessiahCmpSpan operation;
        MessiahCmpProgram program={records,&link,&command,&operation,1,1,0,0,{0,0}};
        assert(!messiah_cmp_load_program(bytes,sizeof bytes,0,&program));
        size_t budget=100;MessiahScalarRun report;
        assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,NULL,NULL,&budget,&report));
        assert(report.operations==1 && a->animation_velocity[0]==5);
        bytes[104]=4;memset(bytes+108,0,28);bytes[108]=1;bytes[105]=255;bytes[113]=255;
        for (unsigned mode=0;mode<256;++mode) {
            bytes[112]=(uint8_t)mode;budget=100;MessiahWorldActor before=*a;
            assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,NULL,NULL,&budget,&report));
            assert(report.operations==1 && !memcmp(&before,a,sizeof before));
        }
        a->attached_next=first;budget=100;MessiahWorldActor linked=*a;
        assert(messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,NULL,NULL,&budget,&report)==-1);
        assert(!memcmp(&linked,a,sizeof linked));a->attached_next=0;
        bytes[108]=126;budget=100;MessiahWorldActor offset_before=*a;
        assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,NULL,NULL,&budget,&report));
        assert(!memcmp(&offset_before,a,sizeof offset_before));
        a->feet_offset_xz[1]=3;budget=100;MessiahWorldActor shifted=*a;
        assert(messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,NULL,NULL,&budget,&report)==-1);
        assert(!memcmp(&shifted,a,sizeof shifted));
        unsigned offset_calls=0;
        assert(!messiah_world_actor_reset_offset(world,first,offset_miss,&offset_calls));
        assert(offset_calls==1 && a->feet_offset_xz[1]==0);
        assert(!memcmp(&a->position,&shifted.position,sizeof a->position));
        float limits[]={0,-0.0f,0.0001f,-0.0001f,NAN};
        for (unsigned i=0;i<sizeof limits/sizeof *limits;++i) {
            a->feet_offset_xz[1]=limits[i];shifted=*a;
            assert(!messiah_world_actor_reset_offset(world,first,NULL,NULL));
            assert(!memcmp(&shifted,a,sizeof shifted));
        }
        a->feet_offset_xz[1]=nextafterf(0.0001f,INFINITY);
        assert(messiah_world_actor_reset_offset(world,first,NULL,NULL)==-4);
        *a=offset_before;
        memset(bytes+105,0,31);

        bytes[104]=12;int32_t angle=90;memcpy(bytes+108,&angle,4);budget=100;
        assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,NULL,NULL,&budget,&report));
        assert(a->rotation_delta[0]==90 && a->animation_velocity[0]==5);
        MessiahWorldActor pending=*a;
        assert(messiah_world_actor_update_pose(world,first,10000)==-4 && !memcmp(&pending,a,sizeof pending));
        float camera[3]={100,200,300};
        assert(messiah_world_actor_apply_rotation(world,first,1,NULL)==-1 && !memcmp(&pending,a,sizeof pending));
        float *saved_poses=malloc(a->pose_count*12*sizeof(float));assert(saved_poses);
        memcpy(saved_poses,a->poses,a->pose_count*12*sizeof(float));
        assert(!messiah_world_actor_apply_rotation(world,first,1,camera));
        assert(camera[0]==10 && camera[1]==200 && camera[2]==300 && a->rotation_delta[0]==0);
        assert(memcmp(a->orientation,pending.orientation,9*sizeof(float)));
        a->animation_velocity[1]=5;
        assert(!messiah_world_actor_update_pose(world,first,10000));
        assert(a->requested_position[1]!=pending.position.positions[0][1]+5);
        /* Restore fixture after validating script -> rotation/camera -> pose movement. */
        free(a->poses);*a=pending;a->poses=saved_poses;
        memset(a->rotation_delta,0,sizeof a->rotation_delta);
    }
    assert(!messiah_world_actor_update_pose(world,first,10000));
    assert(a->requested_position[0]==6 && a->position.positions[0][0]==1);
    /* Header-derived180 and runtime186 are different original fields. */
    assert(a->runtime_flags186==0);
    uint16_t saved_header=a->actor.core.header_flags;
    a->actor.core.header_flags|=0x4000;
    assert(!messiah_world_actor_update_pose(world,first,10000));
    assert(a->requested_position[0]==6 && a->position.positions[0][0]==1);
    a->actor.core.header_flags=saved_header;a->runtime_flags186=0x4000;
    assert(!messiah_world_actor_update_pose(world,first,10000));
    assert(!memcmp(a->requested_position,a->position.positions[0],3*sizeof(float)));
    a->runtime_flags186=0;
    a->animation_velocity[0]=NAN;before_pose=*a;memcpy(previous_pose,a->poses,sizeof previous_pose);
    assert(messiah_world_actor_update_pose(world,first,10000)==-1);
    assert(!memcmp(a,&before_pose,sizeof *a) && !memcmp(a->poses,previous_pose,sizeof previous_pose));
    a->animation_velocity[0]=5;a->action_record[6]=1;
    a->action_rotation[2]=-1;a->action_rotation[4]=1;a->action_rotation[6]=1;
    assert(!messiah_world_actor_update_pose(world,first,10000));
    assert(a->requested_position[0]==1 && a->requested_position[2]==-2);
    assert(a->effective_orientation[2]==-1 && a->orientation[0]==1);
    a->action_record[6]=0;a->animation_velocity[0]=0;
    {
        MessiahSceneMoveConfig config={0,0,0,1,5,1,1,1};
        MessiahCollisionWorkspace sw={0},ow={0};
        float previous_orientation[12]={1,0,0,0,1,0,0,0,1,0,0,0};
        float offset[3]={0,10,0};
        a->actor.core.feet_radius=2;
        memcpy(a->previous_orientation,previous_orientation,sizeof previous_orientation);
        a->animation_velocity[0]=5;
        assert(!messiah_world_actor_update_pose(world,first,10000));
        assert(a->requested_position[0]==6 && a->position.positions[0][0]==1);
        before_pose=*a;memcpy(previous_pose,a->poses,sizeof previous_pose);
        MessiahCollisionScene invalid={NULL,77,0,1,1};
        assert(messiah_world_actor_collide_sphere(world,first,offset,
            &invalid,1,2,&config,&sw,&ow)==-1);
        assert(!memcmp(a,&before_pose,sizeof *a) && !memcmp(a->poses,previous_pose,sizeof previous_pose));
        config.iterations=1;
        assert(messiah_world_actor_collide_sphere(world,first,offset,
            NULL,0,0,&config,&sw,&ow)==-1);
        assert(!memcmp(a,&before_pose,sizeof *a));config.iterations=5;
        assert(!messiah_world_actor_collide_sphere(world,first,offset,
            NULL,0,0,&config,&sw,&ow));
        assert(a->position.positions[0][0]==6 && a->position.positions[2][0]==1);
        assert(a->movement.position[1]==12 && a->position.positions[0][1]==2);
        assert(a->movement.queries==1 && !a->movement.contacts);
        assert(a->movement.sweep.radius==2 && a->actor.core.flags==before_pose.actor.core.flags);
        assert(a->poses==before_pose.poses && !memcmp(a->poses,previous_pose,sizeof previous_pose));
        /* Advance only after response. The next pose must not reapply the
         * temporary+5 velocity, and collision must start at the new position. */
        a->actor.core.header_flags=0x8425;
        a->runtime_flags186=0x1234;a->previous_core_flags=0xdeadbeef;
        a->orientation[9]=19;a->orientation[10]=-20;a->orientation[11]=21;
        uint32_t active_time=a->actor.active_time;
        uint16_t counter=a->actor.field214;
        MessiahCollisionMove saved_movement=a->movement;
        assert(!messiah_world_actor_finish_motion(world,first));
        assert(a->actor.core.header_flags==0x8421 && a->runtime_flags186==0x1234);
        assert(a->previous_core_flags==a->actor.core.flags);
        assert(!memcmp(a->previous_orientation,a->orientation,sizeof a->orientation));
        assert(a->position.positions[3][0]==1 && a->position.positions[2][0]==6);
        assert(a->animation_velocity[0]==0 && a->animation_velocity[1]==0 && a->animation_velocity[2]==0);
        assert(a->actor.active_time==active_time && a->actor.field214==counter);
        assert(!memcmp(&a->movement,&saved_movement,sizeof saved_movement));
        assert(!messiah_world_actor_update_pose(world,first,10000));
        assert(a->requested_position[0]==6);
        assert(!messiah_world_actor_collide_sphere(world,first,offset,
            NULL,0,0,&config,&sw,&ow));
        assert(a->movement.queries==0 && a->position.positions[0][0]==6);
        before_pose=*a;
        assert(messiah_world_actor_finish_motion(world,0)==-1);
        assert(!memcmp(a,&before_pose,sizeof *a));
        /* Failed coordinate preparation must also preserve the last result. */
        offset[1]=NAN;before_pose=*a;
        assert(messiah_world_actor_collide_sphere(world,first,offset,
            NULL,0,0,&config,&sw,&ow)==-1);
        assert(!memcmp(a,&before_pose,sizeof *a));
    }
    {
        a->actor.core.type=0;before_pose=*a;
        assert(messiah_world_actor_apply_type20_motion(world,first)==-4);
        assert(!memcmp(a,&before_pose,sizeof *a));
        a->actor.core.type=0x20;a->actor.core.gravity=3;a->actor.core.terminal_velocity=0;
        a->physical_velocity[1]=1;a->actor.core.flags|=0x180000;
        assert(!messiah_world_actor_apply_type20_motion(world,first));
        assert(a->physical_velocity[1]==-9 && a->requested_position[1]==-7);
        assert(a->position.positions[0][1]==2 && !(a->actor.core.flags&0x180000));
        MessiahSceneMoveConfig config={0,0,0,1,5,1,1,1};
        MessiahCollisionWorkspace sw={0},ow={0};float offset[3]={0,10,0};
        assert(!messiah_world_actor_collide_sphere(world,first,offset,NULL,0,0,&config,&sw,&ow));
        assert(a->position.positions[0][1]==-7);
        assert(!messiah_world_actor_finish_motion(world,first));
        assert(a->physical_velocity[1]==-9);
        assert(!messiah_world_actor_update_pose(world,first,10000));
        assert(!messiah_world_actor_apply_type20_motion(world,first));
        assert(a->physical_velocity[1]==-9 && a->requested_position[1]==-16);
        a->action_record[3]=0x20;a->actor.core.flags|=0x180000;
        assert(!messiah_world_actor_apply_type20_motion(world,first));
        assert(a->requested_position[1]==-16 && a->physical_velocity[1]==-9);
        assert(!(a->actor.core.flags&0x180000));
        a->action_record[3]=0;a->actor.core.gravity=NAN;before_pose=*a;
        assert(messiah_world_actor_apply_type20_motion(world,first)==-1);
        assert(!memcmp(a,&before_pose,sizeof *a));
    }
    {
        a->actor.core.type=0;a->actor.core.gravity=-2;a->actor.core.terminal_velocity=-20;
        a->physical_velocity[0]=10;a->physical_velocity[1]=-3;a->physical_velocity[2]=20;
        float origin[3]={1,50,3},offset[3]={0,10,0};
        memcpy(a->requested_position,origin,sizeof origin);
        memcpy(a->position.positions[2],origin,sizeof origin);
        a->actor.core.flags|=0x180000;
        MessiahSceneMoveConfig config={0,0,0,1,1,1,1,1};
        MessiahCollisionWorkspace sw={0},ow={0};
        before_pose=*a;memcpy(previous_pose,a->poses,sizeof previous_pose);
        MessiahCollisionScene invalid={NULL,77,0,1,1};
        assert(messiah_world_actor_apply_ground_motion(world,first,offset,&invalid,1,
            0,2,&config,&sw,&ow)==-1);
        assert(!memcmp(a,&before_pose,sizeof *a) && !memcmp(a->poses,previous_pose,sizeof previous_pose));
        a->action_record[3]=0x10;before_pose=*a;
        assert(messiah_world_actor_apply_ground_motion(world,first,offset,NULL,0,
            SIZE_MAX,0,&config,&sw,&ow)==-4);
        assert(!memcmp(a,&before_pose,sizeof *a));a->action_record[3]=0;
        before_pose=*a;
        assert(!messiah_world_actor_apply_ground_motion(world,first,offset,NULL,0,
            SIZE_MAX,0,&config,&sw,&ow));
        assert(a->physical_velocity[0]==7 && a->physical_velocity[1]==-5 && a->physical_velocity[2]==14);
        assert(a->requested_position[0]==8 && a->requested_position[1]==45 && a->requested_position[2]==17);
        assert(!(a->actor.core.flags&0x180000));
        assert(a->ground_ray_used && a->ground_movement.queries==1 && a->ground_ray.queries==1);
        assert(a->ground_movement.sweep.start[1]==60 && a->ground_ray.position[1]==-940);
        assert(a->ground_distance==990 && a->ground_plane[3]==938);
        int32_t ground_value=-1;
        assert(!messiah_world_actor_collision_query(world,first,23,0,&ground_value) && ground_value==990);
        assert(!memcmp(a->position.positions[0],before_pose.position.positions[0],3*sizeof(float)));
        assert(!memcmp(a->poses,previous_pose,sizeof previous_pose));
    }
    {
        /* Last successful actor ground query is shared with the next actor. */
        const MessiahWorldCollisionCarry *shared=messiah_world_collision_carry(world);
        assert(shared->fraction==1 && shared->scale==a->ground_ray.sweep.scale && shared->scale>10);
        MessiahWorldCamera follow={0};follow.script_controls.interpolate=1;follow.update.properties.valid=31;follow.update.property_speed=1;
        follow.update.reference[0]=-10;follow.update.desired_position[0]=65;follow.update.desired_target[0]=65;
        assert(!messiah_world_camera_restore(world,&follow));
        MessiahCameraUpdateControls control={.motion={.interpolate=1},.skip_zero_clearance=1};
        MessiahSceneMoveConfig camera_config={.iterations=1};uint32_t bits;uint8_t snap;
        MessiahWorldCollisionCarry before_camera=*shared;
        assert(!messiah_world_camera_advance(world,NULL,0,0,&camera_config,NULL,NULL,&control,&bits,&snap));
        assert(!bits && !snap && messiah_world_camera(world)->update.motion.position[0]==5);
        assert(!memcmp(shared,&before_camera,sizeof before_camera));
        MessiahWorldActor *b=messiah_world_actor_get(world,second);
        b->actor.core.feet_radius=2;
        memcpy(b->requested_position,b->position.positions[2],sizeof b->requested_position);
        MessiahSceneMoveConfig config={0,0,0,1,5,1,1,1};
        MessiahCollisionWorkspace sw={0},ow={0};float offset[3]={0};
        assert(!messiah_world_actor_collide_sphere(world,second,offset,NULL,0,0,&config,&sw,&ow));
        assert(b->movement.queries==0 && b->movement.sweep.upper==1);
        assert(!memcmp(b->movement.sweep.normal,shared->normal,sizeof shared->normal));
        MessiahWorldCollisionCarry prior=*shared;before_pose=*b;offset[0]=NAN;
        assert(messiah_world_actor_collide_sphere(world,second,offset,NULL,0,0,&config,&sw,&ow)==-1);
        assert(!memcmp(b,&before_pose,sizeof *b) && !memcmp(shared,&prior,sizeof prior));
    }
    {
        int32_t value=123;
        assert(messiah_world_actor_collision_query(world,first,18,-1,&value)==-1 && value==123);
        assert(!messiah_world_actor_collision_query(world,first,26,-1,&value) && value==0);
        a->actor.core.flags|=0x4080000;
        uint32_t script_state=a->actor.state;
        assert(!messiah_world_actor_publish_contact(world,first));
        const MessiahWorldCollisionCarry *shared=messiah_world_collision_carry(world);
        assert(a->actor.state==script_state);
        assert(a->contact_flags==a->actor.core.flags && a->contact_fraction==shared->fraction);
        assert(a->contact_count==(uint8_t)shared->contacts && (a->actor.actor_flags&0x20));
        assert(!memcmp(a->contact.previous_start,shared->start,sizeof shared->start));
        assert(!messiah_world_actor_collision_query(world,first,18,-1,&value));
        assert(value==a->contact.queries.angle);
        assert(!messiah_world_actor_collision_query(world,first,44,-1,&value));
        assert(value==a->contact.queries.face_angle);
        a->orientation[2]=NAN;before_pose=*a;
        assert(messiah_world_actor_publish_contact(world,first)==-1);
        assert(!memcmp(a,&before_pose,sizeof *a));a->orientation[2]=0;
        MessiahActorContactState old=a->contact;a->actor.core.flags&=~0x180000u;
        assert(!messiah_world_actor_publish_contact(world,first));
        assert(a->contact.queries.angle==old.queries.angle && a->contact.queries.face_angle==old.queries.face_angle);
        assert(!memcmp(a->contact.normal,old.normal,sizeof old.normal));
        value=123;assert(messiah_world_actor_collision_query(world,first,999,-1,&value)==-1 && value==123);
    }
    {
        before_pose=*a;
        a->actor.core.body_radius=1;a->actor.core.body_offset=10;
        a->body_offset_xz[0]=20;a->body_offset_xz[1]=30;
        a->orientation[1]=-1;a->orientation[4]=a->orientation[7]=9;
        a->orientation[2]=1;a->orientation[5]=a->orientation[8]=0;
        a->actor.actor_flags=0x2006;a->actor.state=0x12345678;
        MessiahTriggerNode nodes[2]={{SIZE_MAX,0,0x810,0,0},{SIZE_MAX,0,0x2001,0,0}};
        MessiahTriggerContact contacts[2]={0};
        for (unsigned j=0;j<3;++j) contacts[0].position[j]=a->position.positions[0][j];
        contacts[0].position[0]+=20;contacts[0].position[1]+=10;contacts[0].position[2]+=30;
        contacts[0].direction[0]=1;contacts[0].radius=1;contacts[1]=contacts[0];
        MessiahTriggerAnimationLink links[2]={{SIZE_MAX,0},{SIZE_MAX,0}};
        MessiahTriggerScene scene={0};scene.count=1;scene.nodes=nodes;scene.contacts=contacts;scene.links=links;
        TriggerWorldTest c={.world=world,.actor=first,.player=first,.token=a->scene,.scene=&scene,
            .pass={0,0,SIZE_MAX,0,0}};
        uint8_t bytes[136]={0},records[32];bytes[56]=1;bytes[75]=255;bytes[88]=1;
        bytes[104]=4;bytes[108]=35;bytes[106]=255;bytes[112]=255; /* ignored operands */
        MessiahCommandLinks link;MessiahCmpCommand command;MessiahCmpSpan operation;
        MessiahCmpProgram program={records,&link,&command,&operation,1,1,0,0,{0,0}};
        assert(!messiah_cmp_load_program(bytes,sizeof bytes,0,&program));
        MessiahScriptCalls calls={.context=&c,.max_call_depth=1,.check_triggers=world_script_triggers};
        MessiahScalarRun report;size_t budget=100;
        assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,NULL,&calls,&budget,&report));
        assert(report.operations==1 && c.report.hits==1 && (nodes[0].state&0x8000));
        assert(a->actor.actor_flags==2 && a->actor.state==0x12345678 && (a->actor.core.flags&0x2000000));
        assert(c.pass.header_flags==a->actor.core.header_flags);
        /* Original matrix begins78:80/8c/98 are indices2/5/8. Test each
         * component with distracting values in the previously wrong column. */
        for (unsigned axis=0;axis<3;++axis) {
            for (unsigned j=0;j<3;++j) {a->orientation[2+j*3]=0;contacts[0].direction[j]=0;}
            a->orientation[2+axis*3]=axis==2?-1:1;contacts[0].direction[axis]=1;
            assert(!world_script_triggers(&c) && (nodes[0].state&0x8000));
            a->orientation[2+axis*3]=axis==2?1:-1;
            assert(!world_script_triggers(&c) && !(nodes[0].state&0x8000));
        }
        a->orientation[2]=1;a->orientation[5]=a->orientation[8]=0;
        contacts[0].direction[0]=1;contacts[0].direction[1]=contacts[0].direction[2]=0;
        assert(!memcmp(a->contact.normal,before_pose.contact.normal,sizeof a->contact.normal));
        /* Wrong scene fails before any mutation; missing script service is explicit. */
        MessiahWorldActor saved=*a;c.token++;
        assert(world_script_triggers(&c)==-1 && !memcmp(a,&saved,sizeof saved));c.token--;
        budget=100;assert(messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,NULL,NULL,&budget,&report)==-1);
        assert(!report.operations);
        /* A reached later unsupported branch retains the earlier real effect. */
        scene.count=2;nodes[0].next=1;a->actor.actor_flags=0;
        assert(world_script_triggers(&c)==-3 && c.report.visited==2 && c.report.stopped_index==1);
        assert(a->actor.actor_flags==2 && (nodes[0].state&0x8000) && !(nodes[1].state&0x8000));
        /* Plane crossing uses previous3c, and writes6c independently of contact1f4. */
        scene.count=1;nodes[0].next=SIZE_MAX;nodes[0].flags=0x20;contacts[0].has_planes=1;
        memset(contacts[0].planes,0,sizeof contacts[0].planes);
        contacts[0].planes[0][0]=1;contacts[0].planes[0][3]=-a->position.positions[0][0];
        for (unsigned j=1;j<5;++j) contacts[0].planes[j][3]=-1;
        a->position.positions[3][0]=a->position.positions[0][0]+1;
        a->position.positions[2][0]=a->position.positions[0][0]-1;
        assert(!world_script_triggers(&c) && c.report.hits==1 && a->trigger_normal[0]==1);
        assert(!memcmp(a->contact.normal,saved.contact.normal,sizeof a->contact.normal));
        *a=before_pose;
    }
    {
        uint8_t bytes[136]={0},records[32],global_data[8]={0};
        bytes[56]=1;bytes[75]=255;bytes[88]=1;
        bytes[104]=17;bytes[105]=0x10;bytes[114]=9;
        float query_id=18;memcpy(bytes+108,&query_id,4);global_data[2]=1;
        MessiahActorVariables globals={global_data,8,1,8};
        MessiahCommandLinks link;MessiahCmpCommand command;MessiahCmpSpan operation;
        MessiahCmpProgram program={records,&link,&command,&operation,1,1,0,0,{0,0}};
        assert(!messiah_cmp_load_program(bytes,sizeof bytes,0,&program));
        ScriptExternal context={0};MessiahScriptCalls calls={.context=&context,.max_call_depth=4,
            .query=world_script_query,.camera_ground_clearance=world_script_clearance};
        MessiahScalarRun report;size_t budget=100;float result;
        assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report));
        memcpy(&result,global_data+4,4);
        assert(result==(float)a->contact.queries.angle && report.operations==1 && !context.queries);
        {
            uint8_t saved_op[32];memcpy(saved_op,bytes+104,32);memset(bytes+104,0,32);
            unsigned sound_count=0;uint32_t flags=a->actor.core.flags;
            MessiahScriptCalls audio={.context=&context,.sound_context=&sound_count,.max_call_depth=1,.sound_available=1,
                .sound=world_sound_capture,.sound_playing=world_sound_playing};
            bytes[104]=5;bytes[108]=6;bytes[112]=bytes[113]=255;bytes[114]=100;budget=100;
            assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&audio,&budget,&report));
            assert(sound_count==1);
            bytes[104]=77;budget=100;a->actor.core.flags&=~UINT32_C(0x4000000);
            assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&audio,&budget,&report));
            assert(sound_count==2 && (a->actor.core.flags&0x4000000));
            audio.sound_available=2;budget=100;
            assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&audio,&budget,&report));
            assert(sound_count==2 && !(a->actor.core.flags&0x4000000));
            a->actor.core.flags=flags;
            uint8_t local_vector[20]={0},global_vector[20]={0};
            local_vector[2]=global_vector[2]=2;local_vector[4]=global_vector[4]=8;
            float local_point[3]={1,2,3},global_point[3]={4,5,6};
            memcpy(local_vector+8,local_point,12);memcpy(global_vector+8,global_point,12);
            MessiahActorVariables previous=a->actor.variables;
            a->actor.variables=(MessiahActorVariables){local_vector,20,1,20};
            MessiahActorVariables vector_globals={global_vector,20,1,20};
            SoundPositionTest positional={first,{1,2,3},0,MESSIAH_VARIABLE_LOCAL};
            audio.sound=world_sound_position;audio.sound_context=&positional;audio.sound_available=1;
            bytes[104]=5;bytes[105]=0;bytes[112]=bytes[113]=0;budget=100;
            assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&vector_globals,&audio,&budget,&report));
            assert(positional.calls==1);
            positional.space=MESSIAH_VARIABLE_GLOBAL;memcpy(positional.point,global_point,12);bytes[105]=0x10;budget=100;
            assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&vector_globals,&audio,&budget,&report));
            assert(positional.calls==2);
            a->actor.variables=previous;memcpy(bytes+104,saved_op,32);
        }
        {
            uint8_t saved_op[32],vector_data[20]={0};memcpy(saved_op,bytes+104,32);
            vector_data[2]=2;vector_data[4]=8;
            MessiahActorVariables vectors={vector_data,20,1,20};
            memset(bytes+104,0,32);bytes[104]=18;bytes[105]=0x11;bytes[114]=15;
            budget=100;
            assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&vectors,NULL,&budget,&report));
            assert(report.operations==1 && !memcmp(vector_data+8,a->position.positions[0],12));
            uint8_t saved_data[20];memcpy(saved_data,vector_data,20);
            unsigned overridden=0;MessiahScriptCalls override={.context=&overridden,.max_call_depth=1,.vector_operation=vector_override};
            budget=100;
            assert(messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&vectors,&override,&budget,&report)==-1);
            assert(overridden==1 && !memcmp(saved_data,vector_data,20));
            uint8_t valid=a->position.valid;a->position.valid=0;budget=100;
            assert(messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&vectors,NULL,&budget,&report)==-1);
            assert(!memcmp(saved_data,vector_data,20));a->position.valid=valid;
            memcpy(bytes+104,saved_op,32);
        }
        query_id=28;memcpy(bytes+108,&query_id,4);budget=100;
        assert(messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report)==-1);
        assert(!context.queries && !messiah_world_game(world)->valid);
        assert(messiah_world_counter_advance(world)==-1);
        assert(!messiah_world_counter_set(world,UINT32_MAX));budget=100;
        assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report));
        memcpy(&result,global_data+4,4);assert(result==-1 && !context.queries);
        assert(messiah_world_game(world)->counter==UINT32_MAX);budget=100;
        assert(!messiah_world_actor_run_script(world,second,bytes,sizeof bytes,&program,&globals,NULL,&budget,&report));
        memcpy(&result,global_data+4,4);assert(result==-1);
        assert(messiah_world_game(world)->counter==UINT32_MAX);
        assert(!messiah_world_counter_advance(world));budget=100;
        assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report));
        memcpy(&result,global_data+4,4);assert(result==0 && !context.queries);
        assert(messiah_world_counter_set(NULL,0)==-1 && messiah_world_counter_advance(NULL)==-1 && !messiah_world_game(NULL));
        query_id=5;memcpy(bytes+108,&query_id,4);budget=100;
        assert(messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report)==-1 && !context.queries);
        const uint32_t cheats[3]={9,17,33};
        assert(!messiah_world_cheats_set(world,cheats));budget=100;
        assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report));
        memcpy(&result,global_data+4,4);assert(result==9 && !messiah_world_game(world)->cheat_codes[0]);
        budget=100;
        assert(!messiah_world_actor_run_script(world,second,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report));
        memcpy(&result,global_data+4,4);assert(result==0 && messiah_world_game(world)->cheat_codes[1]==17 && messiah_world_game(world)->cheat_codes[2]==33);
        query_id=77;memcpy(bytes+108,&query_id,4);budget=100;
        assert(messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report)==-1 && !context.queries);
        assert(!messiah_world_cheat_keys_set(world,UINT32_MAX));budget=100;
        assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report));
        memcpy(&result,global_data+4,4);assert(result==-1 && !context.queries);
        budget=100;
        assert(!messiah_world_actor_run_script(world,second,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report));
        memcpy(&result,global_data+4,4);assert(result==-1 && messiah_world_game(world)->cheat_keys==UINT32_MAX);
        query_id=27;memcpy(bytes+108,&query_id,4);budget=100;
        assert(messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report)==-1 && !context.queries);
        assert(!messiah_world_level_index_set(world,0x80000001u));budget=100;
        assert(!messiah_world_actor_run_script(world,second,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report));
        memcpy(&result,global_data+4,4);assert(result==(-2147483647) && !context.queries);
        query_id=95;memcpy(bytes+108,&query_id,4);budget=100;
        float saved_aim=a->aim.angle;a->aim.angle=-123.75f;
        assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report));
        memcpy(&result,global_data+4,4);assert(result==-123 && !context.queries);a->aim.angle=saved_aim;
        query_id=23;memcpy(bytes+108,&query_id,4);budget=100;
        int16_t saved_distance=a->ground_distance;a->ground_distance=-32768;
        assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report));
        memcpy(&result,global_data+4,4);assert(result==-32768 && !context.queries);
        for (int32_t distance=-32768;distance<=32767;++distance) {
            a->ground_distance=(int16_t)distance;int32_t output=123;
            assert(!messiah_world_actor_collision_query(world,first,23,distance^0x5555,&output) && output==distance);
        }
        a->ground_distance=saved_distance;
        query_id=47;memcpy(bytes+108,&query_id,4);budget=100;
        MessiahActorCore saved_core=a->actor.core;a->actor.core.feet_radius=10;a->actor.core.feet_offset=7.75f;
        assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report));
        memcpy(&result,global_data+4,4);assert(result==-2 && !context.queries);
        a->actor.core.feet_radius=0;a->actor.core.body_radius=65535;budget=100;
        assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report));
        memcpy(&result,global_data+4,4);assert(result==-65535 && !context.queries);a->actor.core=saved_core;
        query_id=42;memcpy(bytes+108,&query_id,4);budget=100;
        uint32_t saved_previous=a->previous_core_flags;a->previous_core_flags=0x80008000u;
        assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report));
        memcpy(&result,global_data+4,4);assert(result==(float)(-2147450880) && !context.queries);
        a->previous_core_flags=saved_previous;
        query_id=17;memcpy(bytes+108,&query_id,4);budget=100;
        uint32_t saved_phase=a->playback.phase;a->playback.phase=0xffffabcd;
        uint64_t saved_source=a->animation_source;a->animation_source=UINT64_MAX;
        assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report));
        memcpy(&result,global_data+4,4);assert(result==-1 && !context.queries);
        a->playback.phase=saved_phase;a->animation_source=saved_source;
        {
            uint8_t empty_geometry[200];memcpy(empty_geometry,geometry,sizeof geometry);empty_geometry[28]=0;
            MessiahModel *empty_model=NULL;MessiahModelInstance *empty_instance=NULL;
            assert(!messiah_model_create_cached(empty_geometry,sizeof empty_geometry,cache,2,out.resource_scale,8,0,out.material_flags,1000,&empty_model));
            assert(!messiah_model_instance_create(empty_model,0x20,0,10000,&empty_instance));
            MessiahModelInstance *saved_instance=a->model_instance;a->model_instance=empty_instance;
            a->animation_source=0;int32_t frame=99;
            assert(messiah_world_actor_frame_query(world,first,&frame)==-1 && frame==99);
            MessiahWorldActor *source=messiah_world_actor_get(world,second);uint32_t source_phase=source->playback.phase;
            source->playback.phase=0x80001234;a->animation_source=second;
            assert(!messiah_world_actor_frame_query(world,first,&frame) && frame==-32768);
            budget=100;assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report));
            memcpy(&result,global_data+4,4);assert(result==-32768 && !context.queries);
            source->playback.phase=source_phase;a->model_instance=saved_instance;a->animation_source=saved_source;
            messiah_model_instance_destroy(empty_instance);messiah_model_destroy(empty_model);
        }
        query_id=103;memcpy(bytes+108,&query_id,4);budget=100;
        assert(messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report)==-1 && !context.queries);
        assert(!messiah_world_script_flags_set(world,2));budget=100;
        assert(!messiah_world_actor_run_script(world,second,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report));
        memcpy(&result,global_data+4,4);assert(result==2 && !context.queries);
        {
            MessiahWorldActor saved=*a;
            a->actor.has_ai=1;a->ai.valid=1;a->ai_contact_count=2;
            a->ai_contacts[0]=(MessiahWorldAIContact){0,0};
            a->ai_contacts[1]=(MessiahWorldAIContact){second,0};
            MessiahWorldActor *b=messiah_world_actor_get(world,second);
            MessiahWorldActor saved_b=*b;b->position.valid=1;b->actor.core.type=2;
            b->position.positions[0][0]=100;b->position.positions[0][1]=200;b->position.positions[0][2]=300;
            a->position.valid=1;memset(a->orientation,0,sizeof a->orientation);a->orientation[8]=1;
            assert(!messiah_world_actor_aim(world,first,0,2,20));
            assert(a->aim.position[0]==100 && a->aim.position[1]==200);
            float angle=123;memcpy(a->ai.record+0x38,&angle,4);
            assert(!messiah_world_actor_aim(world,first,second,0,0) && a->aim.angle==123);
            MessiahAIAim before=a->aim;
            assert(messiah_world_actor_aim(world,first,UINT64_MAX,0,20)==-1);
            assert(!memcmp(&before,&a->aim,sizeof before));
            *a=saved;*b=saved_b;
            uint8_t operation[32];memcpy(operation,bytes+104,32);memset(bytes+104,0,32);
            bytes[104]=4;bytes[108]=9;bytes[112]=152;bytes[114]=0x10;bytes[115]=0x27;
            int calls_count=0;MessiahScriptCalls capture={.context=&calls_count,.max_call_depth=4,.aim=world_script_aim_capture};
            budget=100;assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&capture,&budget,&report));
            assert(calls_count==1);
            bytes[105]=2; /* Missing local10000 must fail, even though second argument is unused by helper. */
            budget=100;assert(messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&capture,&budget,&report)==-1);
            assert(calls_count==1);memcpy(bytes+104,operation,32);
        }
        {
            uint8_t saved[32];memcpy(saved,bytes+104,32);memset(bytes+104,0,32);
            bytes[104]=22;bytes[105]=255;
            budget=100;assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,NULL,&budget,&report));
            MessiahModelInstanceView *view=messiah_model_instance_get(a->model_instance);
            assert(!view->rotations.entries && !view->rotations.count);
            view->rotations.entries=calloc(1,sizeof *view->rotations.entries);assert(view->rotations.entries);
            view->rotations.count=view->rotations.capacity=1;view->rotations.entries[0].node=22;
            view->rotations.entries[0].angles[0]=10;
            bytes[105]=0;bytes[106]=22;float factor=0.5f;memcpy(bytes+108,&factor,4);
            budget=100;assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,NULL,&budget,&report));
            assert(view->rotations.entries[0].angles[0]==5);
            free(view->rotations.entries);view->rotations=(MessiahModelRotations){0};
            memcpy(bytes+104,saved,32);
        }
        uint8_t saved_op[32];memcpy(saved_op,bytes+104,32);memset(bytes+104,0,32);
        bytes[104]=4;bytes[105]=0x11;bytes[108]=135;bytes[112]=36;bytes[114]=255;bytes[115]=255;
        budget=100;assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,NULL,&budget,&report));
        assert(messiah_world_game(world)->script_flags==0x80000002u && messiah_world_game(world)->last_script_flag==-1);
        bytes[112]=38;budget=100;
        assert(!messiah_world_actor_run_script(world,second,bytes,sizeof bytes,&program,&globals,NULL,&budget,&report));
        assert(messiah_world_game(world)->script_flags==2 && messiah_world_game(world)->last_script_flag==-1);
        memcpy(bytes+104,saved_op,32);
        query_id=21;memcpy(bytes+108,&query_id,4);budget=100;
        assert(messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report)==-1 && !context.queries);
        uint8_t keys[256]={0},modes[256]={0};modes[9]=1;keys[9]=128;
        assert(!messiah_world_keyboard_prepare(world,modes,-1));
        assert(!messiah_world_keyboard_step(world,keys));budget=100;
        /* Assignment syntax queries mask=-1; VKey needs a bounded index. */
        assert(messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report)==-1 && !context.queries);
        int32_t key_value=99;
        assert(!messiah_world_key_query(world,9,&key_value) && key_value==9);
        assert(!messiah_world_key_query(world,9,&key_value) && key_value==9);
        assert(!messiah_world_keyboard_step(world,keys));
        assert(!messiah_world_key_query(world,9,&key_value) && key_value==0);
        keys[9]=0;assert(!messiah_world_keyboard_step(world,keys));
        keys[9]=128;assert(!messiah_world_keyboard_step(world,keys));
        assert(!messiah_world_key_query(world,9,&key_value) && key_value==9);
        assert(messiah_world_key_query(world,-1,&key_value)==-1 && key_value==9);
        query_id=999;memcpy(bytes+108,&query_id,4);budget=100;
        assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report));
        memcpy(&result,global_data+4,4);assert(result==77 && context.queries==1);
        query_id=18;memcpy(bytes+108,&query_id,4);a->contact.queries.valid=0;budget=100;
        assert(messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report)==-1);
        assert(context.queries==1);memcpy(&result,global_data+4,4);assert(result==77);
        memset(bytes+104,0,32);bytes[104]=50;bytes[106]=36;bytes[109]=0x80;budget=100;
        assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,NULL,&budget,&report));
        assert(a->actor.actor_flags&0x8000);
        memset(bytes+104,0,32);bytes[104]=38;bytes[108]=9;budget=100;
        assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,&calls,&budget,&report));
        assert(context.clearance==9);
        assert(messiah_world_camera(world)->update.properties.ground_clearance==0);
        budget=100;assert(!messiah_world_actor_run_script(world,first,bytes,sizeof bytes,&program,&globals,NULL,&budget,&report));
        assert(report.operations==1 && messiah_world_camera(world)->update.properties.ground_clearance==9);
        uint8_t nested_data[168]={0};memcpy(nested_data,bytes,sizeof bytes);
        memset(nested_data+104,0,32);nested_data[104]=32;nested_data[108]=7;
        nested_data[136]=50;nested_data[138]=36;nested_data[141]=0x40;
        MessiahCmpSpan sub_operation={136,32};MessiahCmpProgram subprogram=program;
        subprogram.operations=&sub_operation;context.callee=&subprogram;calls.lookup=world_script_lookup;
        budget=100;
        assert(!messiah_world_actor_run_script(world,first,nested_data,sizeof nested_data,&program,&globals,&calls,&budget,&report));
        assert(context.lookups==1 && report.operations==2 && (a->actor.actor_flags&0x4000));
    }
    action_bytes[3]=99;assert(a->action_record[3]==0);
    saved=random;
    assert(messiah_world_actor_prepare_animation(world,first,action_bytes,sizeof action_bytes,&action,&archive,&random,0,10000)==-1);
    assert(!memcmp(&random,&saved,sizeof random));

    {
        action_bytes[0]=1;action_bytes[2]=2;action_bytes[3]=0;action.id=1;
        before_pose=*a;saved=random;
        assert(messiah_world_actor_spawn_action(world,first,action_bytes,sizeof action_bytes,1,&action,&archive,&random,0,0)==-2);
        assert(!memcmp(a,&before_pose,sizeof *a) && !memcmp(&random,&saved,sizeof random));
        const MessiahActionAnimationGroup *original=a->playback.group;
        assert(!messiah_world_actor_spawn_action(world,first,action_bytes,sizeof action_bytes,1,&action,&archive,&random,0,10000));
        assert(a->actor.current_action==1 && a->previous_action==0 && a->playback.previous_group==original);
        assert(a->playback.blend_left==2 && a->playback.action==a->action_record);
        const MessiahActionAnimationGroup *one=a->playback.group;
        action_bytes[0]=2;action.id=2;
        assert(!messiah_world_actor_spawn_action(world,first,action_bytes,sizeof action_bytes,2,&action,&archive,&random,0,10000));
        assert(a->previous_action==1 && a->playback.previous_group==original && a->playback.blend_left==2);
        size_t used=a->action_resource_bytes;action_bytes[0]=1;action.id=1;
        assert(!messiah_world_actor_spawn_action(world,first,action_bytes,sizeof action_bytes,1,&action,&archive,&random,0,10000));
        assert(a->playback.group==one && a->action_resource_bytes==used && a->previous_action==2);
        a->actor.actor_flags&=~0x200u;
        assert(a->pose.flags&1);
        assert(!messiah_world_actor_update_pose(world,first,10000));
        assert(!a->pose.delta[0] && !a->pose.delta[1] && !a->pose.delta[2] && !(a->pose.flags&1));
        for (unsigned i=0;i<2;++i) assert(!messiah_world_actor_update_pose(world,first,10000));
        assert(!a->playback.previous_group && !a->playback.blend_left);
        saved=random;
        assert(!messiah_world_actor_spawn_action(world,first,NULL,0,1,NULL,NULL,&random,0,0));
        assert(a->previous_action==1 && !memcmp(&random,&saved,sizeof random));
    }

    {
        MessiahWorldActor *b=messiah_world_actor_get(world,second);
        MessiahWorldActor original_a=*a,original_b=*b;
        memcpy(a->position.positions[0],point,3*sizeof(float));
        memcpy(b->position.positions[0],point,3*sizeof(float));
        uint8_t header[542]={0};header[8]=8;
        assert(!messiah_ai_init(header,sizeof header,23,&a->ai));
        assert(!messiah_ai_init(header,sizeof header,24,&b->ai));
        {
            MessiahWorldActor save_a=*a,save_b=*b;
            a->actor.has_ai=b->actor.has_ai=1;a->scene=b->scene=77;
            memset(a->position.positions[0],0,3*sizeof(float));memset(a->orientation,0,sizeof a->orientation);
            memset(b->position.positions[0],0,3*sizeof(float));b->position.positions[0][0]=1;
            b->actor.core.type=128;
            MessiahCollisionScene entry={NULL,77,0,1,0}; /* explicit unloaded scene, no invented geometry */
            MessiahCollisionWorkspace sw={0},ow={0};
            MessiahWorldAISight sight={&entry,1,2,{0,0,0,0,1,1,1,1},&sw,&ow};
            uint64_t ordered[2]={first,second};MessiahInteractionProbe result={0};
            assert(!messiah_world_actor_interaction_probe(world,first,first,ordered,2,128,&sight,100,10000,&result));
            assert(result.selection.selected==1 && result.ready && !result.collision_flags);
            /* Selected ray must use actual geometry: loaded but missing view fails atomically. */
            MessiahInteractionProbe prior=result;MessiahWorldCollisionCarry carry=*messiah_world_collision_carry(world);
            entry.loaded=1;
            assert(messiah_world_actor_interaction_probe(world,first,first,ordered,2,128,&sight,100,10000,&result)==-1);
            assert(!memcmp(&prior,&result,sizeof result) && !memcmp(&carry,messiah_world_collision_carry(world),sizeof carry));
            entry.enabled=0;
            assert(!messiah_world_actor_interaction_probe(world,first,first,ordered,2,128,&sight,100,10000,&result));
            assert(result.selection.selected==SIZE_MAX && !result.ready);
            entry.enabled=1;entry.loaded=0;ordered[1]=first;prior=result;
            assert(messiah_world_actor_interaction_probe(world,first,first,ordered,2,128,&sight,100,10000,&result)==-1);
            assert(!memcmp(&prior,&result,sizeof result));
            ordered[1]=second;
            assert(messiah_world_actor_interaction_probe(world,first,first,ordered,2,128,&sight,0,10000,&result)==-2);
            *a=save_a;*b=save_b;
        }
        a->header_health=b->header_health=100;a->actor.core.health=75;
        b->ai.record[0x14]=99;b->position.positions[0][0]=4;
        MessiahWorldAILink links[2]={{first,SIZE_MAX,SIZE_MAX},{second,SIZE_MAX,SIZE_MAX}};
        MessiahWorldActor before_a=*a,before_b=*b;
        assert(messiah_world_actor_update_ai(world,first,links,2,1,1,100,0)==-2);
        assert(!memcmp(a,&before_a,sizeof *a) && !memcmp(b,&before_b,sizeof *b));
        links[1].handle=first;
        assert(messiah_world_actor_update_ai(world,first,links,2,1,1,100,10000)==-1);
        links[1].handle=UINT64_MAX;
        assert(messiah_world_actor_update_ai(world,first,links,2,1,1,100,10000)==-1);
        links[1].handle=second;links[0].group_next=2;
        assert(messiah_world_actor_update_ai(world,first,links,2,1,1,100,10000)==-1);
        links[0].group_next=SIZE_MAX;
        assert(messiah_world_actor_update_ai(world,first,links,2,1,1,1,10000)==-2);
        assert(!memcmp(a,&before_a,sizeof *a) && !memcmp(b,&before_b,sizeof *b));
        links[0].group_next=0;
        assert(messiah_world_actor_update_ai(world,first,links,2,1,1,100,10000)==-2);
        links[0].group_next=SIZE_MAX;
        b->position.positions[0][0]=NAN;
        assert(messiah_world_actor_update_ai(world,first,links,2,1,1,100,10000)==-1);
        assert(!memcmp(&a->ai,&before_a.ai,sizeof a->ai) && !memcmp(&b->ai,&before_b.ai,sizeof b->ai));
        b->position.positions[0][0]=4;
        assert(!messiah_world_actor_update_ai(world,first,links,2,1,1,100,10000));
        assert(a->ai.record[0xa8]==75 && a->ai.record[0xc]==1 && a->ai.record[0x14]==1);
        assert(b->ai.record[0x14]==0);
        float distance;memcpy(&distance,a->ai.group+0x18,4);assert(distance==3);
        assert(!messiah_world_actor_update_ai(world,first,links,2,0,SIZE_MAX,100,10000));
        assert(a->ai.record[0xc]==2 && a->ai.record[0x14]==1);
        before_a=*a;before_b=*b;a->header_health=0;
        MessiahAIState ai_before=a->ai;
        assert(messiah_world_actor_update_ai(world,first,links,2,1,1,100,10000)==-1);
        assert(!memcmp(&a->ai,&ai_before,sizeof ai_before) && !memcmp(b,&before_b,sizeof *b));
        a->header_health=100;
        {
            uint64_t nearby_list[2]={second,first};MessiahScriptNearby request={1,10,1};
            a->actor.actor_flags|=0x100;b->actor.actor_flags|=0x100;
            a->actor.state&=~0x100u;b->actor.state&=~0x100u;
            assert(!messiah_world_actor_nearby(world,first,nearby_list,2,&request,100,10000));
            assert(!a->nearby_selected); /*188 bit100 is not eligibility. */
            a->actor.state|=0x100;b->actor.state|=0x100;
            MessiahWorldNearby before=*messiah_world_nearby(world);
            assert(messiah_world_actor_nearby(world,first,nearby_list,2,&request,100,10000)==-1);
            assert(!memcmp(&before,messiah_world_nearby(world),sizeof before) && !a->nearby_selected);
            float offset[3]={0};assert(!messiah_world_actor_set_nearby_offset(world,first,offset));
            assert(!messiah_world_actor_set_nearby_offset(world,second,offset));
            assert(!messiah_world_actor_nearby(world,first,nearby_list,2,&request,100,10000));
            assert(a->nearby_selected==second && messiah_world_nearby(world)->header_class==b->actor.header_class);
            request.radius=0;request.set_target=0;
            assert(!messiah_world_actor_nearby(world,first,nearby_list,2,&request,100,10000));
            assert(a->nearby_selected==second);
            request.set_target=1;
            assert(!messiah_world_actor_nearby(world,first,nearby_list,2,&request,100,10000) && !a->nearby_selected);
            offset[0]=NAN;assert(messiah_world_actor_set_nearby_offset(world,first,offset)==-1 && a->nearby_offset[0]==0);
            request.enabled=0;
            assert(!messiah_world_actor_nearby(world,first,NULL,0,&request,0,0));
            assert(!messiah_world_nearby(world)->header_class);
        }
        a->actor.state&=~0x100u;b->actor.state&=~0x100u;
        a->ai.record[0xac]=255;a->ai.record[0xad]=127;a->ai.record[0xb4]=100;
        uint64_t handles[2]={first,second};size_t order[2]={0,1};
        MessiahCollisionWorkspace scene_scratch={0},object_scratch={0};
        MessiahWorldAISight sight={.config={0,0,0,0,1,0,0,0},
            .scene_workspace=&scene_scratch,.object_workspace=&object_scratch};
        assert(!messiah_world_actor_search(world,first,handles,2,order,2,NULL,0,
            SIZE_MAX,SIZE_MAX,10,&sight,100,10000));
        assert(a->ai_contact_count==1 && a->ai_contacts[0].handle==second && a->ai_contacts[0].kind==1);
        assert(a->ai.record[0xb2]==2 && a->ai.record[0xb3]==2 && a->ai.record[0x18]==0 && b->ai.record[0x18f]==1);
        assert(a->ai.record[0xb8]==1 && a->ai.record[0xbc]==0 && a->ai.record[0xc0]==1);
        uint32_t old_core=a->actor.core.flags,old_flags=a->actor.actor_flags;
        b->position.positions[0][0]=501;a->actor.actor_flags&=~0x10004000u;
        a->actor.core.flags|=0x10000000;
        assert(!messiah_world_actor_search(world,first,handles,2,order,2,NULL,0,
            SIZE_MAX,SIZE_MAX,10,&sight,100,10000) && !a->ai_contact_count);
        a->actor.core.flags&=~0x10000000u;a->actor.actor_flags|=0x10000000;
        assert(!messiah_world_actor_search(world,first,handles,2,order,2,NULL,0,
            SIZE_MAX,SIZE_MAX,10,&sight,100,10000) && a->ai_contact_count==1);
        a->actor.core.flags=old_core;a->actor.actor_flags=old_flags;b->position.positions[0][0]=4;
        assert(!messiah_world_actor_search(world,first,handles,2,order,2,NULL,0,
            SIZE_MAX,SIZE_MAX,10,&sight,100,10000));
        before_a=*a;before_b=*b;MessiahWorldCollisionCarry saved_carry=*messiah_world_collision_carry(world);
        MessiahCollisionScene invalid_scene={0};sight.scenes=&invalid_scene;sight.scene_count=1;sight.scene_budget=2;
        assert(messiah_world_actor_search(world,first,handles,2,order,2,NULL,0,
            SIZE_MAX,SIZE_MAX,10,&sight,100,10000)==-1);
        assert(!memcmp(a,&before_a,sizeof *a) && !memcmp(b,&before_b,sizeof *b));
        assert(!memcmp(messiah_world_collision_carry(world),&saved_carry,sizeof saved_carry));
        sight.scenes=NULL;sight.scene_count=0;
        handles[1]=first;
        assert(messiah_world_actor_search(world,first,handles,2,order,2,NULL,0,
            SIZE_MAX,SIZE_MAX,10,&sight,100,10000)==-1);
        handles[1]=second;
        assert(messiah_world_actor_search(world,first,handles,2,order,2,NULL,0,
            SIZE_MAX,SIZE_MAX,10,&sight,100,0)==-2);
        assert(!memcmp(a,&before_a,sizeof *a) && !memcmp(b,&before_b,sizeof *b));
        assert(messiah_world_ai_prepare(world,1,123,0)==-2);
        assert(!messiah_world_ai(world)->ready);
        assert(!messiah_world_ai_prepare(world,1,123,1000));
        assert(messiah_world_ai_prepare(world,1,456,1000)==-1);
        assert(messiah_world_actor_reserve_ai_timers(world,first,2,0)==-2);
        assert(!messiah_world_actor_reserve_ai_timers(world,first,2,1000));
        uint8_t valid=b->ai.valid;
        b->ai.valid=0;
        assert(!messiah_world_actor_reserve_ai_timers(world,second,2,1000));
        b->ai.valid=valid;
        MessiahScriptTargetCheck request={7,10,0};MessiahAITargetSchedule scheduled={0};
        a->actor.active_time=0;
        assert(!messiah_world_actor_check_target(world,first,&request,NULL,NULL,&scheduled));
        assert(scheduled.due && !scheduled.immediate && messiah_world_ai(world)->queue.count==1);
        assert(a->actor.active_time==0 && a->ai_timers.count==1);
        int32_t deadline=a->ai_timers.entries[0].deadline;
        assert(!messiah_world_actor_reserve_ai_timers(world,first,4,1000));
        assert(a->ai_timers.count==1 && a->ai_timers.entries[0].deadline==deadline);
        uint32_t seed=messiah_world_ai(world)->random_state;
        assert(messiah_world_actor_check_target(world,second,&request,NULL,NULL,&scheduled)==-2);
        assert(!b->ai_timers.count && messiah_world_ai(world)->random_state==seed);
        MessiahAIWork seen={0};uint64_t live[2]={second,first};
        assert(messiah_world_ai_work_step(world,live,2,1,world_ai_search,&seen)==-2 && !seen.actor);
        assert(messiah_world_ai_work_step(world,live,2,2,world_ai_search_fail,&seen)==-1);
        assert(messiah_world_ai(world)->queue.count==1);
        assert(!messiah_world_ai_work_step(world,live,2,2,world_ai_search,&seen));
        assert(seen.actor==first && seen.argument==10 && !messiah_world_ai(world)->queue.count);
        request.force=1;seed=messiah_world_ai(world)->random_state;
        assert(messiah_world_actor_check_target(world,first,&request,world_ai_search_fail,&seen,&scheduled)==-1);
        assert(messiah_world_ai(world)->random_state==seed && a->ai_timers.entries[0].deadline==deadline);
        assert(!messiah_world_actor_check_target(world,first,&request,world_ai_search,&seen,&scheduled));
        assert(scheduled.immediate && !messiah_world_ai(world)->queue.count);
        request.force=0;request.key=8;
        assert(!messiah_world_actor_check_target(world,first,&request,NULL,NULL,&scheduled));
        assert(!messiah_world_ai_work_step(world,&second,1,1,NULL,NULL)); /* Not in live AI list. */
        request.key=9;
        assert(!messiah_world_actor_check_target(world,first,&request,NULL,NULL,&scheduled));
        /* Keep owned tables when restoring the unrelated fixture fields. */
        original_a.ai_timers=a->ai_timers;original_b.ai_timers=b->ai_timers;
        *a=original_a;*b=original_b;
    }
    assert(messiah_world_actor_count(world)==2);
    assert(messiah_world_actor_spawn(world,data,sizeof data,7,model,0,1,25,point,100000,&third)==-2 && third==999);
    assert(!messiah_world_actor_remove(world,first));
    assert(messiah_world_ai(world)->queue.count==1);
    assert(!messiah_world_ai_work_step(world,&second,1,1,NULL,NULL));
    assert(messiah_world_ai_work_step(world,NULL,0,0,NULL,NULL)==1);
    assert(!messiah_world_actor_get(world,first) && messiah_world_actor_remove(world,first)==-1);
    point[0]=NAN;
    assert(messiah_world_actor_spawn(world,data,sizeof data,7,model,0,1,25,point,100000,&third)==-1 && third==999);
    assert(messiah_world_actor_count(world)==1);point[0]=1;
    assert(!messiah_world_actor_spawn(world,data,sizeof data,7,model,2,1,25,point,100000,&third));
    assert(third!=first && third!=second && !messiah_world_actor_get(world,first));
    assert(messiah_world_actor_get(world,second)->scene==2);
    RemovedAudioOwners removed={0},other={0};
    assert(!messiah_world_audio_sink(world,&removed,world_audio_owner_removed));
    assert(messiah_world_audio_sink(world,&other,world_audio_owner_removed)==-1);
    assert(!messiah_world_actor_remove(world,third));
    assert(removed.count==1 && removed.handles[0]==third);
    assert(messiah_world_actor_remove(world,third)==-1 && removed.count==1);
    size_t remaining=messiah_world_actor_count(world);
    messiah_world_actors_destroy(world);messiah_world_actors_destroy(NULL);
    assert(removed.count==remaining+2 && removed.handles[removed.count-1]==0);
    messiah_model_destroy(model);
    MessiahActorModelSpec before=out;
    for (size_t n=0;n<sizeof data;++n) {
        assert(messiah_actor_model_spec(data,n,7,&out)==-1);
        assert(!memcmp(&out,&before,sizeof out));
    }
    assert(messiah_actor_model_spec(data,sizeof data,8,&out)==-1);
    data[program-1]='x';assert(messiah_actor_model_spec(data,sizeof data,7,&out)==-1);data[program-1]=0;
    data[h+542]=0;assert(messiah_actor_model_spec(data,sizeof data,7,&out)==-1);data[h+542]='P';
    data[h+0x32]=0xc0;data[h+0x33]=0x7f;
    assert(messiah_actor_model_spec(data,sizeof data,7,&out)==-1);
    assert(!memcmp(&out,&before,sizeof out));
    assert(messiah_actor_model_spec((const uint8_t *)&out,sizeof out,7,&out)==-1);
    assert(!memcmp(&out,&before,sizeof out));
}
static void nearby_actor(void) {
    MessiahNearbyActor actors[3]={0};float observer[3]={0};
    actors[0].position[0]=9;actors[1].position[0]=1;
    for (unsigned i=0;i<3;++i) {actors[i].actor_flags=0x100;actors[i].header_class=10+i;actors[i].type=8+i;actors[i].rank=20+i;}
    MessiahNearbyState state={77,88,99,2};
    assert(!messiah_actor_nearby(actors,3,observer,1,10,1,3,&state));
    assert(state.selected==0 && state.header_class==10 && state.rank==20); /* First, not nearest. */
    assert(!messiah_actor_nearby(actors,3,observer,1,1,0,3,&state));
    assert(state.selected==0 && state.header_class==12); /* Boundary excluded; self allowed. */
    MessiahNearbyState saved=state;
    assert(messiah_actor_nearby(actors,3,observer,1,1,1,2,&state)==-2 && !memcmp(&state,&saved,sizeof state));
    actors[2].position[0]=1;
    assert(!messiah_actor_nearby(actors,3,observer,1,-1,1,3,&state));
    assert(state.selected==SIZE_MAX && state.header_class==12); /* Miss retains globals. */
    actors[0].offset[0]=-9;
    assert(!messiah_actor_nearby(actors,3,observer,1,1,1,3,&state) && state.selected==0);
    saved=state;actors[0].offset[0]=NAN;
    assert(messiah_actor_nearby(actors,3,observer,1,1,1,3,&state)==-1 && !memcmp(&state,&saved,sizeof state));
    assert(!messiah_actor_nearby(NULL,100,NULL,0,NAN,0,0,&state));
    assert(!state.header_class && !state.type && !state.rank && state.selected==0);
    assert(!messiah_actor_nearby(NULL,0,NULL,0,0,1,0,&state) && state.selected==SIZE_MAX);
}
static void ground_response(void) {
    MessiahActorGroundMotion state={0},saved;
    state.velocity[0]=3;state.velocity[1]=-5;state.velocity[2]=4;
    state.position[0]=10;state.position[1]=20;state.position[2]=30;
    MessiahActorGroundContact hit={0,1,{0,10,0},1};
    assert(!messiah_actor_ground_response(0,-2,-10,2,1,&hit,NULL,&state));
    assert(state.flags==0x80000 && state.velocity[1]==0 && state.distance==1);
    assert(state.position[0]==13 && state.position[1]==20 && state.position[2]==34);
    assert(state.plane[0]==0 && state.plane[1]==1 && state.plane[2]==0 && state.plane[3]==-10);
    state.velocity[1]=-5;hit.fraction=1;hit.normal_y=0;hit.flags=0;saved=state;
    assert(messiah_actor_ground_response(0,-2,-10,2,1,&hit,NULL,&state)==-4);
    assert(!memcmp(&state,&saved,sizeof state));
    MessiahActorGroundRay ray={{0,-100,0},0x4000000};
    assert(!messiah_actor_ground_response(0,-2,-10,2,1,&hit,&ray,&state));
    assert(state.velocity[1]==-7 && state.position[1]==13 && state.distance==120);
    assert(state.plane[3]==98 && (state.state&0x20));
    hit.flags=0x4000000;
    assert(!messiah_actor_ground_response(0x20,-2,-10,2,1,&hit,NULL,&state));
    assert(state.velocity[1]==0 && (state.state&0x20));
    saved=state;hit.fraction=NAN;
    assert(messiah_actor_ground_response(0,-2,-10,2,1,&hit,&ray,&state)==-1);
    assert(!memcmp(&state,&saved,sizeof state));
}
typedef struct { unsigned calls;int fail; } ParticleLoaderTest;
static int particle_image_test_load(void *context,const uint8_t *cmp,size_t size,
    const MessiahParticleImageSpec *spec,MessiahPikImage **out) {
    ParticleLoaderTest *state=context;++state->calls;
    assert(spec->image_path.offset+spec->image_path.length<size);
    assert(cmp[spec->image_path.offset]=='a');
    uint8_t data[20]={1,0,0,0,1,0,0,0,1,0,0,0,18,0,0,0,0,0,1,1};
    uint8_t palette[512]={0};palette[2]=31;
    assert(!messiah_pik_image_create(data,sizeof data,palette,512,4096,out));
    return state->fail;
}
typedef struct {
    MessiahPikImage *image;MessiahParticleScriptCache *scripts;
    unsigned events[8],count;uint8_t loaded;int8_t visible;
} ParticleSpawnTest;
static int spawn_image(void *context,size_t index,const uint8_t *record,uint32_t *cached,
    MessiahParticleImageBinding *binding,MessiahPikImage **image) {
    ParticleSpawnTest *c=context;c->events[c->count++]=1;assert(index==41);
    *cached=record[0x1f4]?222:0;*binding=(MessiahParticleImageBinding){111,222,0x42,9};*image=c->image;return 0;
}
static int spawn_scene(void *context,uint32_t owner,uint16_t group,MessiahParticleSpawnScene *scene) {
    ParticleSpawnTest *c=context;c->events[c->count++]=2;assert(owner==5 && group==7);
    *scene=(MessiahParticleSpawnScene){.token=99,.present=1,.enabled=1,.loaded=c->loaded,.transform_visibility=1,
        .visibility_matrix={1,0,0,0,1,0,0,0,1,10,0,0}};return 0;
}
static int spawn_visible(void *context,uint32_t scene,const float *point,float radius,int8_t *visible) {
    ParticleSpawnTest *c=context;c->events[c->count++]=3;
    assert(scene==99 && point[0]==11 && point[1]==2 && point[2]==3 && radius==9);
    *visible=c->visible;return 0;
}
static int spawn_script(void *context,int32_t id,MessiahParticleScriptBinding *binding,MessiahParticleScriptResource **script) {
    ParticleSpawnTest *c=context;c->events[c->count++]=4;
    *binding=(MessiahParticleScriptBinding){333,0,0};return messiah_particle_script_cache_get(c->scripts,id,script);
}
static void particle_spawn_pipeline(void) {
    ParticleLoaderTest loader={0};MessiahParticleImageSpec image_spec={0};image_spec.image_path.length=1;
    ParticleSpawnTest c={0};assert(!particle_image_test_load(&loader,(const uint8_t *)"a",2,&image_spec,&c.image));
    uint8_t cmp[100]={0};cmp[20]=1;cmp[50]=7;
    assert(!messiah_particle_script_cache_create(cmp,sizeof cmp,1,4096,&c.scripts));
    MessiahParticleList *list=NULL;assert(!messiah_particle_list_create(2,&list));
    MessiahParticleSpawn request={.template_index=41,.identity={.owner=5,.group=7,.override_value=-1},
        .position={1,2,3},.direction={0,1,0}};
    MessiahParticleSpawnServices services={&c,spawn_image,spawn_scene,spawn_visible,spawn_script};
    uint8_t record[516]={0};record[0xd0]=26;
    MessiahAnimationRandom rng={{1,2,3}},before=rng;uint32_t rejected=0;const MessiahParticle *out=NULL;
    request.value4f7124=2;
    assert(messiah_particle_spawn(list,record,516,&request,&services,&rng,&rejected,&out)==2);
    assert(rejected==1 && !out && !c.count && !memcmp(&rng,&before,sizeof rng));
    request.value4f7124=0;c.loaded=0;
    assert(messiah_particle_spawn(list,record,516,&request,&services,&rng,&rejected,&out)==2);
    assert(rejected==2 && c.count==2 && c.events[0]==1 && c.events[1]==2 && record[0xd4]==0x42);
    c.count=0;c.loaded=1;c.visible=0;
    assert(messiah_particle_spawn(list,record,516,&request,&services,&rng,&rejected,&out)==2);
    assert(rejected==3 && c.count==3 && c.events[2]==3 && !out && !memcmp(&rng,&before,sizeof rng));
    c.count=0;services.visible=NULL;
    assert(messiah_particle_spawn(list,record,516,&request,&services,&rng,&rejected,&out)==-1);
    assert(rejected==3 && !out && !memcmp(&rng,&before,sizeof rng));
    c.count=0;services.visible=spawn_visible;c.visible=-1;
    assert(!messiah_particle_spawn(list,record,516,&request,&services,&rng,&rejected,&out));
    assert(out && c.count==3 && !messiah_particle_script(out) && memcmp(&rng,&before,sizeof rng));
    const uint8_t *bytes=messiah_particle_record(out);float position[3];memcpy(position,bytes+0x54,12);
    assert(position[0]==1 && position[1]==2 && position[2]==3 && bytes[0]==99);
    c.count=0;request.identity.mode=1;request.identity.override_value=7;request.identity.script_variables=1234;
    services.visible=NULL;
    assert(!messiah_particle_spawn(list,record,516,&request,&services,&rng,&rejected,&out));
    assert(c.count==3 && c.events[2]==4 && messiah_particle_script(out));
    before=rng;const MessiahParticle *saved=out;c.count=0;
    assert(messiah_particle_spawn(list,record,516,&request,&services,&rng,&rejected,&out)==-3);
    assert(out==saved && c.count==2 && !memcmp(&rng,&before,sizeof rng));
    messiah_particle_script_cache_destroy(c.scripts);messiah_pik_image_release(c.image);
    MessiahPikFrameView frame;assert(!messiah_particle_frame(out,0,&frame));
    messiah_particle_list_destroy(list);
}
static void particle_script_cache_identity(void) {
    uint8_t cmp[72+2*48]={0};cmp[20]=2;
    for (unsigned i=0;i<2;++i) {
        size_t d=44+i*48;cmp[d+6]=(uint8_t)(7+i);cmp[d+14]=1;
        cmp[d+28+2]=2;cmp[d+36]=(uint8_t)(70+i);
    }
    MessiahParticleScriptCache *cache=NULL,*small=NULL;
    assert(!messiah_particle_script_cache_create(cmp,sizeof cmp,2,4096,&cache));
    assert(!messiah_particle_script_cache_create(cmp,sizeof cmp,1,4096,&small));
    MessiahParticleScriptResource *r=NULL,*again=NULL,*second=NULL;
    assert(!messiah_particle_script_cache_get(cache,7,&r));
    MessiahParticleScriptState *a=NULL,*b=NULL,*other=NULL;
    assert(!messiah_particle_script_state_create(r,&a));
    uint8_t *v,*shared,*separate;
    assert(!messiah_particle_script_vector(a,0,&v));v[0]=99;
    assert(!messiah_particle_script_cache_get(cache,8,&second) && second!=r);
    assert(!messiah_particle_script_cache_get(cache,7,&again) && again==r);
    assert(!messiah_particle_script_state_create(again,&b));
    assert(!messiah_particle_script_state_create(second,&other));
    assert(!messiah_particle_script_vector(b,0,&shared) && shared==v && shared[0]==99);
    assert(!messiah_particle_script_vector(other,0,&separate) && separate!=v && separate[0]==71);
    again=r;
    assert(messiah_particle_script_cache_get(cache,-1,&again)==1 && again==r);
    assert(messiah_particle_script_cache_get(cache,65543,&again)==-1 && again==r);
    assert(!messiah_particle_script_cache_get(small,7,&again));
    MessiahParticleScriptResource *saved=again;
    assert(messiah_particle_script_cache_get(small,8,&again)==-2 && again==saved);
    messiah_particle_script_cache_destroy(small);
    messiah_particle_script_cache_destroy(cache);memset(cmp,0,sizeof cmp);
    messiah_particle_script_state_destroy(a);
    assert(!messiah_particle_script_vector(b,0,&shared) && shared[0]==99);
    assert(!messiah_particle_script_vector(other,0,&separate) && separate[0]==71);
    messiah_particle_script_state_destroy(b);messiah_particle_script_state_destroy(other);
}
static void particle_vector_vm(void) {
    uint8_t cmp[72+28+24+24]={0};cmp[20]=1;cmp[50]=7;cmp[58]=3;
    cmp[74]=1;cmp[82]=2;cmp[90]=5;
    MessiahParticleScriptResource *resource=NULL;MessiahParticleScriptState *a=NULL,*b=NULL;
    assert(!messiah_particle_script_resource_create(cmp,sizeof cmp,7,4096,&resource));
    assert(!messiah_particle_script_state_create(resource,&a));
    assert(!messiah_particle_script_state_create(resource,&b));
    messiah_particle_script_resource_release(resource);
    uint8_t *table,*other,*v1,*v2;size_t count,ordinal;
    assert(!messiah_particle_script_table(a,&table,&count,&ordinal));
    assert(!messiah_particle_script_table(b,&other,&count,&ordinal));
    assert(!messiah_particle_script_vector(a,1,&v1));
    assert(!messiah_particle_script_vector(a,2,&v2));
    float x[3]={1,2,3},y[3]={4,5,6};memcpy(v1,x,12);memcpy(v2,y,12);
    uint8_t data[136]={0};data[56]=1;data[75]=255;data[88]=1;
    data[104]=18;data[105]=3;data[106]=2;data[112]=1;data[114]=10;
    uint8_t records[32];MessiahCommandLinks links;MessiahCmpCommand command;MessiahCmpSpan operation;
    MessiahCmpProgram program={records,&links,&command,&operation,1,1,0,0,{0,0}};
    assert(!messiah_cmp_load_program(data,sizeof data,0,&program));
    MessiahParticleVectorContext context={a,NULL,NULL};
    MessiahMutableScalarScope scope={table,NULL,NULL,3,0,0};
    MessiahScriptCalls calls={.context=&context,.max_call_depth=1,.vector_operation=messiah_particle_vector_operation};
    MessiahScalarRun report;size_t budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    assert(report.operations==1 && !report.failure);
    assert(!messiah_particle_script_vector(b,1,&v1));memcpy(x,v1,12);
    assert(x[0]==5 && x[1]==7 && x[2]==9);
    data[114]=25;data[108]=0;budget=100;
    assert(!messiah_run_script_calls(data,sizeof data,&program,&scope,NULL,&calls,&budget,&report));
    float scalar;memcpy(&scalar,table+4,4);assert(scalar==5);
    memcpy(&scalar,other+4,4);assert(scalar==0);
    /* Parameter remap to global vector, then copy into local shared vector. */
    uint8_t globals[20]={0,0,2,0,8},params[12]={1,0,0,0,128,63,32,0,0,0,0,0};
    memcpy(globals+8,y,12);MessiahActorVariables global={globals,20,1,20};
    context.globals=&global;scope.globals=globals;scope.global_count=1;
    scope.parameters=params;scope.parameter_count=2;
    data[105]=3;data[106]=1;data[112]=0;data[114]=32;
    assert(!messiah_particle_vector_operation(&context,data+104,32,&scope));
    assert(!memcmp(v1,y,12));
    scope.locals=other;uint8_t saved[12];memcpy(saved,v1,12);
    assert(messiah_particle_vector_operation(&context,data+104,32,&scope)==-1);
    assert(!memcmp(saved,v1,12));
    messiah_particle_script_state_destroy(a);messiah_particle_script_state_destroy(b);
}
static void particle_script_sharing(void) {
    uint8_t cmp[72+28+3*8+24]={0};cmp[20]=1;cmp[44+6]=7;cmp[44+14]=3;
    size_t locals=72;cmp[locals+2]=1;cmp[locals+4]=23;
    cmp[locals+8+2]=2;cmp[locals+16+2]=5;cmp[locals+24]=77;
    MessiahParticleScriptResource *resource=NULL;
    assert(messiah_particle_script_resource_create(cmp,sizeof cmp,7,1,&resource)==-2 && !resource);
    assert(!messiah_particle_script_resource_create(cmp,sizeof cmp,7,4096,&resource));
    memset(cmp,0,sizeof cmp); /* Resource owns both descriptors and vectors. */
    MessiahParticleScriptState *a=NULL,*b=NULL;
    assert(!messiah_particle_script_state_create(resource,&a));
    assert(!messiah_particle_script_state_create(resource,&b));
    ParticleLoaderTest loader={0};MessiahPikImage *image=NULL;
    MessiahParticleImageSpec image_spec={0};image_spec.image_path.offset=0;image_spec.image_path.length=1;
    assert(!particle_image_test_load(&loader,(const uint8_t *)"a",2,&image_spec,&image));
    MessiahParticleList *list=NULL;const MessiahParticle *particle=NULL;
    uint8_t prepared[516]={0};MessiahAnimationRandom rng={{1,2,3}};
    assert(!messiah_particle_list_create(1,&list));
    assert(!messiah_particle_list_insert_script(list,prepared,516,image,resource,&rng,&particle));
    messiah_pik_image_release(image);
    messiah_particle_script_resource_release(resource);
    uint8_t *ta,*tb,*va,*vb;size_t count,ordinal;
    assert(!messiah_particle_script_table(a,&ta,&count,&ordinal) && count==3 && ordinal==0);
    assert(!messiah_particle_script_table(b,&tb,&count,&ordinal));
    ta[4]=99;assert(tb[4]==23); /* Scalars are independent. */
    assert(!messiah_particle_script_vector(a,1,&va));
    assert(!messiah_particle_script_vector(b,1,&vb) && va==vb && va[0]==77);
    va[0]=91;assert(vb[0]==91);
    assert(!messiah_particle_script_vector(a,2,&va) && va!=vb);
    uint8_t *saved=va;
    assert(messiah_particle_script_vector(a,0,&va)==-1 && va==saved);
    assert(messiah_particle_script_vector(a,3,&va)==-1 && va==saved);
    memset(ta+8+4,255,4);
    assert(messiah_particle_script_vector(a,1,&va)==-1 && va==saved);
    assert(!messiah_particle_script_vector(b,1,&vb) && vb[0]==91);
    messiah_particle_script_state_destroy(a);
    assert(!messiah_particle_script_vector(b,1,&vb) && vb[0]==91);
    messiah_particle_script_state_destroy(b);
    assert(!messiah_particle_script_vector(messiah_particle_script(particle),1,&vb) && vb[0]==91);
    messiah_particle_list_destroy(list);
}
static void particle_cache_lifetime(void) {
    uint8_t cmp[72+3*516+2*548]={0};cmp[4]=3;cmp[12]=2;
    for (unsigned i=0;i<3;++i) cmp[44+i*516+0xd0]=(uint8_t)(i==2?27:26);
    for (unsigned i=0;i<2;++i) {
        size_t h=44+3*516+i*548;cmp[h]=6;cmp[h+4]=(uint8_t)(26+i);
        memcpy(cmp+h+542,"a.pik",6);
    }
    ParticleLoaderTest loader={0,1};MessiahParticleImageCache *cache=NULL;
    assert(!messiah_particle_image_cache_create(cmp,sizeof cmp,1,particle_image_test_load,&loader,&cache));
    MessiahParticleImageSpec spec={0},before=spec;MessiahPikImage *image=NULL,*shared=NULL;
    assert(messiah_particle_image_cache_get(cache,0,&spec,&image)==-4);
    assert(!image && !memcmp(&spec,&before,sizeof spec) && loader.calls==1);
    loader.fail=0;
    assert(!messiah_particle_image_cache_get(cache,0,&spec,&image) && loader.calls==2);
    assert(!messiah_particle_image_cache_get(cache,1,&spec,&shared));
    assert(image==shared && loader.calls==2 && spec.template_record.offset==44+516);
    before=spec;
    assert(messiah_particle_image_cache_get(cache,2,&spec,&shared)==-3);
    assert(image==shared && !memcmp(&spec,&before,sizeof spec) && loader.calls==2);
    assert(messiah_particle_image_cache_get(cache,3,&spec,&shared)==-1 && loader.calls==2);
    MessiahParticleList *list=NULL;const MessiahParticle *particle=NULL;
    uint8_t prepared[516]={0};MessiahAnimationRandom random={{1,2,3}};
    assert(!messiah_particle_list_create(1,&list));
    assert(!messiah_particle_list_insert(list,prepared,516,image,&random,&particle));
    messiah_particle_image_cache_destroy(cache); /* Particle keeps image alive. */
    memset(cmp,0,sizeof cmp);
    MessiahPikFrameView view;
    assert(!messiah_particle_frame(particle,0,&view) && view.rgb[2]==248);
    messiah_particle_list_destroy(list);
}
int main(int argc,char **argv) {
    {
        uint8_t op[56]={18,16},storage[32]={0},before[32];
        storage[2]=2;storage[4]=8;op[10]=8;
        /* Inline vector contains arbitrary bits, including a NaN and -0.
         * Legacy pointer bytes must never be dereferenced. */
        memset(op+12,0xff,4);
        const uint32_t payload[3]={0,0x7fc01234,0x80000000};
        memcpy(op+32,payload,12);memset(op+44,0xa5,12);
        MessiahActorVariables globals={storage,sizeof storage,1,sizeof storage};
        assert(!messiah_vector_operation(op,sizeof op,NULL,&globals,NULL,0,NULL));
        assert(!memcmp(storage+8,payload,12));
        memcpy(before,storage,sizeof before);
        assert(messiah_vector_operation(op,44,NULL,&globals,NULL,0,NULL)==-1);
        assert(!memcmp(storage,before,sizeof before));
        op[8]=1;
        assert(messiah_vector_operation(op,sizeof op,NULL,&globals,NULL,0,NULL)==-1);
        assert(!memcmp(storage,before,sizeof before));
    }
    particle_spawn_pipeline();
    particle_script_cache_identity();
    particle_vector_vm();
    particle_script_sharing();
    particle_cache_lifetime();
    model_dependency_chain();
    ground_response();
    nearby_actor();
    actor_model_spec_boundaries();
    search_boundaries();
    visibility_boundaries();
    {
        float a[3]={0},b[3]={0,0,1},rotation[12]={0};int32_t angle=99;
        rotation[8]=1;
        assert(!messiah_ai_sight_angle(a,b,rotation,&angle) && angle==2048);
        b[2]=-1;
        assert(!messiah_ai_sight_angle(a,b,rotation,&angle) && angle==0);
        b[2]=0;
        assert(!messiah_ai_sight_angle(a,b,rotation,&angle) && angle==1024);
        assert(messiah_ai_sight_angle(NULL,b,rotation,&angle)==-1 && angle==1024);
    }
    {
        MessiahAITimer entries[2]={{0}};MessiahAITimers timers={entries,0,2};
        MessiahAIWork jobs[1]={{0}},seen={0};MessiahAIWorkQueue queue={jobs,0,1};
        uint32_t rng=1;MessiahAITargetSchedule result={0},expected;
        assert(!messiah_ai_target_schedule_prepare(&timers,7,0,10,0,rng,&expected));
        assert(!messiah_ai_target_schedule_dispatch(&timers,&queue,&rng,42,201,7,0,10,0,NULL,NULL,&result));
        assert(result.due && !result.immediate && rng==expected.random_state && entries[0].deadline==expected.deadline);
        assert(queue.count==1 && jobs[0].actor==42 && jobs[0].argument==10 && jobs[0].kind==201);
        uint32_t saved_rng=rng;MessiahAITimer saved_entries[2];memcpy(saved_entries,entries,sizeof entries);
        MessiahAITargetSchedule saved_result=result;
        assert(messiah_ai_target_schedule_dispatch(&timers,&queue,&rng,43,201,8,0,20,0,NULL,NULL,&result)==-2);
        assert(timers.count==1 && rng==saved_rng && !memcmp(entries,saved_entries,sizeof entries) && !memcmp(&result,&saved_result,sizeof result));
        /* Duplicate queued actor retains its original argument/kind at capacity. */
        assert(!messiah_ai_target_schedule_dispatch(&timers,&queue,&rng,42,202,8,0,20,0,NULL,NULL,&result));
        assert(timers.count==2 && queue.count==1 && jobs[0].argument==10 && jobs[0].kind==201);
        saved_rng=rng;memcpy(saved_entries,entries,sizeof entries);saved_result=result;
        assert(messiah_ai_target_schedule_dispatch(&timers,NULL,&rng,42,201,7,0,30,1,ai_work_fail,&seen,&result)==-1);
        assert(rng==saved_rng && !memcmp(entries,saved_entries,sizeof entries) && !memcmp(&result,&saved_result,sizeof result));
        assert(messiah_ai_target_schedule_dispatch(&timers,NULL,&rng,42,201,9,0,30,1,ai_work_run,&seen,&result)==-2 && !seen.actor);
        assert(!messiah_ai_target_schedule_dispatch(&timers,NULL,&rng,42,201,7,0,30,1,ai_work_run,&seen,&result));
        assert(result.immediate && seen.actor==42 && seen.argument==30 && queue.count==1);
        assert(!messiah_ai_timer_set(&timers,7,100));saved_rng=rng;
        assert(!messiah_ai_target_schedule_dispatch(&timers,NULL,&rng,42,201,7,100,10,0,NULL,NULL,&result));
        assert(!result.due && rng==saved_rng && queue.count==1);
    }
    {
        MessiahAITimer entry={7,10};MessiahAITimers timers={&entry,1,1};
        MessiahAITargetSchedule out,before;
        assert(!messiah_ai_target_schedule_prepare(&timers,7,10,10,0,1,&out));
        assert(!out.due && !out.immediate && out.random_state==1 && out.deadline==10);
        assert(!messiah_ai_target_schedule_prepare(&timers,8,0,10,0,1,&out));
        assert(out.due && !out.immediate && out.random_state==2745024 && out.deadline==8);
        assert(!messiah_ai_target_schedule_prepare(&timers,7,0,10,255,1,&out));
        assert(out.due && out.immediate && out.deadline==8);
        assert(timers.count==1 && entry.key==7 && entry.deadline==10);
        before=out;timers.count=2;
        assert(messiah_ai_target_schedule_prepare(&timers,7,0,10,0,1,&out)==-1 && !memcmp(&out,&before,sizeof out));
    }

    {
        MessiahAIWork entries[2]={{0}},first={1,10,201},second={2,20,202},duplicate={1,999,203},seen={0};
        MessiahAIWorkQueue q={entries,0,2};size_t live[2]={2,1};
        assert(!messiah_ai_work_push(&q,&first) && !messiah_ai_work_push(&q,&second));
        assert(!messiah_ai_work_push(&q,&duplicate) && q.count==2);
        assert(entries[1].argument==10 && entries[1].kind==201);
        duplicate.actor=3;assert(messiah_ai_work_push(&q,&duplicate)==-2 && q.count==2);
        assert(messiah_ai_work_step(&q,live,2,1,ai_work_run,&seen)==-2 && q.count==2);
        assert(messiah_ai_work_step(&q,live,2,2,ai_work_fail,&seen)==-1 && q.count==2);
        assert(!messiah_ai_work_step(&q,live,2,2,ai_work_run,&seen) && q.count==1 && seen.actor==1 && seen.argument==10);
        assert(!messiah_ai_work_step(&q,NULL,0,0,NULL,NULL) && q.count==0);
        assert(messiah_ai_work_step(&q,NULL,0,0,NULL,NULL)==1);
    }

    {
        MessiahAITimer entries[2]={{0}};MessiahAITimers timers={entries,0,2};
        int32_t deadline;int due;
        assert(!messiah_ai_timer_get(&timers,0xffffffff,&deadline) && deadline==-1);
        assert(!messiah_ai_target_check_due(&timers,7,0,0,&due) && due);
        assert(!messiah_ai_target_check_due(&timers,7,0xffffffff,0,&due) && !due);
        assert(!messiah_ai_timer_set(&timers,7,10));
        assert(!messiah_ai_target_check_due(&timers,7,10,0,&due) && !due);
        assert(!messiah_ai_target_check_due(&timers,7,11,0,&due) && due);
        assert(!messiah_ai_target_check_due(&timers,7,10,255,&due) && due);
        assert(!messiah_ai_timer_set(&timers,8,20) && entries[0].key==8 && entries[1].key==7);
        assert(!messiah_ai_timer_set(&timers,7,-20) && entries[1].deadline==-20);
        MessiahAITimer saved[2];memcpy(saved,entries,sizeof saved);
        assert(messiah_ai_timer_set(&timers,9,30)==-2 && timers.count==2 && !memcmp(saved,entries,sizeof saved));
        timers.count=3;deadline=123;due=77;
        assert(messiah_ai_timer_get(&timers,7,&deadline)==-1 && deadline==123);
        assert(messiah_ai_target_check_due(&timers,7,1,0,&due)==-1 && due==77);
    }

    {
        uint8_t h[542]={0};h[8]=8;h[0x104]=1;
        MessiahAIState ai;assert(!messiah_ai_init(h,sizeof h,0,&ai));
        MessiahAIWorldActor world={&ai,0x100,8,SIZE_MAX,SIZE_MAX},scratch;
        MessiahAIUpdate out,before;
        assert(!messiah_ai_update(&world,1,0,50,100,SIZE_MAX,SIZE_MAX,NULL,&scratch,1,100,&out));
        assert(out.state.record[0xa8]==50 && out.state.record[0xc]==1 && out.state.record[0x14]==1);
        assert(out.state.group[0x34]==50 && out.reset_target==SIZE_MAX);
        assert(ai.record[0xa8]==0 && scratch.ai==&ai);
        float positions[1][3]={{1,2,3}};
        assert(!messiah_ai_update(&world,1,0,50,100,0,0,positions,&scratch,1,100,&out));
        assert(out.reset_target==0 && out.state.record[0x14]==1);
        before=out;
        assert(messiah_ai_update(&world,1,0,50,0,0,0,positions,&scratch,1,100,&out)==-1);
        assert(!memcmp(&out,&before,sizeof out));
        assert(messiah_ai_update(&world,1,0,50,100,2,0,positions,&scratch,1,100,&out)==-1);
        assert(!memcmp(&out,&before,sizeof out) && scratch.ai==&ai);
        assert(messiah_ai_update(&world,1,0,50,100,0,0,positions,&scratch,0,100,&out)==-2);
        assert(!memcmp(&out,&before,sizeof out));
    }

    {
        MessiahAIState ai[2]={0};ai[0].valid=ai[1].valid=1;
        ai[0].record[0xa8]=100;ai[1].record[0xa8]=60;
        ai[0].record[0x98]=10;ai[1].record[0x98]=20;
        ai[0].record[0x160]=1;ai[1].record[0x160]=2;
        ai[1].record[0xa0]=100;
        ai[0].group[0]=1;ai[0].group[0x1a]=0x48;ai[0].group[0x1b]=0x42; /* float50 */
        MessiahAIWorldActor world[2]={{&ai[0],0x100,8,1,1},{&ai[1],0x100,8,SIZE_MAX,SIZE_MAX}};
        MessiahAIGroupStats stats,before;
        assert(!messiah_ai_group_statistics(world,2,0,100,&stats));
        assert(stats.health==80 && stats.strength==17 && stats.balance==100);
        ai[1].record[0x98]=0;world[1].type=16;
        assert(!messiah_ai_group_statistics(world,2,0,100,&stats));
        assert(stats.strength==0 && stats.balance==10000);
        before=stats;world[1].attached_next=0;
        assert(messiah_ai_group_statistics(world,2,0,20,&stats)==-2 && !memcmp(&stats,&before,sizeof stats));
        world[1].attached_next=SIZE_MAX;world[0].group_next=2;
        assert(messiah_ai_group_statistics(world,2,0,100,&stats)==-1 && !memcmp(&stats,&before,sizeof stats));
        world[0].group_next=1;memset(ai[0].group,255,4);
        assert(messiah_ai_group_statistics(world,2,0,100,&stats)==-1 && !memcmp(&stats,&before,sizeof stats));
    }

    {
        uint8_t h[542]={0};MessiahAIState ai,before;
        memset(&ai,0xa5,sizeof ai);before=ai;
        assert(messiah_ai_init(h,sizeof h,7,&ai)==1 && !memcmp(&ai,&before,sizeof ai));
        h[8]=8;h[0xff]=255;h[0x1a]=255;h[0x100]=0x34;h[0x101]=0x12;
        assert(!messiah_ai_init(h,sizeof h,7,&ai));
        assert(ai.valid==1 && ai.record[0]==7 && ai.record[4]==14 && ai.record[8]==14);
        assert(ai.record[0x98]==255 && ai.record[0x9b]==255 && ai.record[0x178]==1);
        assert(ai.record[0xb4]==0x34 && ai.record[0xb5]==0x12);
        for (unsigned i=0;i<64;++i) assert(!ai.group[i]);
        before=ai;
        assert(messiah_ai_init(h,541,8,&ai)==-1 && !memcmp(&ai,&before,sizeof ai));
    }

    test_global_variables();
    test_position();
    {
        MessiahActorInstance actor={0};int32_t value=-1;
        assert(!messiah_actor_query(&actor,16,123,&value) && value==0);
        assert(!messiah_actor_advance_counters(&actor));
        assert(actor.active_time==1 && actor.field214==1);
        assert(!messiah_actor_query(&actor,16,0,&value) && value==1);
        actor.active_time=UINT32_MAX;actor.field214=UINT16_MAX;
        assert(!messiah_actor_query(&actor,16,0,&value) && value==-1);
        assert(!messiah_actor_query(&actor,52,-1,&value) && value==65535);
        assert(!messiah_actor_advance_counters(&actor) && !actor.active_time && !actor.field214);
        assert(messiah_actor_advance_counters(NULL)==-1);
        actor.header_class=0x80000010;actor.ai_class=0x20;
        assert(!messiah_actor_query(&actor,66,0x30,&value) && value==0x10);
        assert(!messiah_actor_query(&actor,66,-1,&value) && value==INT32_MIN+16);
    }
    {
        uint8_t bytes[]={7,0,255,255,9,0,255,255};
        MessiahCmpAction actions[]={{0,0,2,0,10,255},{0,4,2,16,7,5}};
        MessiahActorInstance actor={0};actor.current_action=9;actor.initial_action=123;
        actor.has_ai=1;actor.ai_class=16;int32_t value=-9;
        assert(!messiah_actor_action_query(&actor,bytes,sizeof bytes,actions,2,10,&value) && value==10);
        actor.current_action=8;
        assert(!messiah_actor_action_query(&actor,bytes,sizeof bytes,actions,2,10,&value) && value==0);
        actor.current_action=9;actor.ai_class=32;
        assert(!messiah_actor_action_query(&actor,bytes,sizeof bytes,actions,2,10,&value) && value==0);
        actor.has_ai=0;value=-9;
        assert(messiah_actor_action_query(&actor,bytes,sizeof bytes,actions,2,10,&value)==-1 && value==-9);
        assert(!messiah_actor_action_query(&actor,bytes,sizeof bytes,actions,2,0,&value) && value==0);
        actor.has_ai=1;value=-9;
        assert(messiah_actor_action_query(&actor,bytes,sizeof bytes,actions,2,65536,&value)==-1 && value==-9);
        assert(messiah_actor_action_query(&actor,bytes,sizeof bytes,actions,2,-1,&value)==-1 && value==-9);
        actor.ai_class=16;
        assert(messiah_actor_action_query(&actor,bytes,7,actions,2,10,&value)==-1 && value==-9);
    }
    {
        /* One action, optional record, child payload, terminated member list. */
        uint8_t fixture[198]={0};fixture[16]=1;fixture[44]=7;fixture[46]=5;
        fixture[52]=16;fixture[76]=1;fixture[84]=3;fixture[88]=1;
        fixture[132]=4;fixture[164]=9;fixture[166]=255;fixture[167]=255;
        MessiahCmpAction actions[2]={{0}};size_t count=99;
        assert(messiah_cmp_actions(fixture,sizeof fixture,actions,0,&count)==-2 && count==1);
        assert(!messiah_cmp_actions(fixture,sizeof fixture,actions,2,&count) && count==1);
        assert(actions[0].record_offset==44 && actions[0].members_offset==164);
        assert(actions[0].member_count==3 && actions[0].class_mask==16 && actions[0].id==7 && actions[0].type==5);
        MessiahCmpAction saved=actions[0];
        for (size_t n=0;n<sizeof fixture;++n) {
            count=99;
            assert(messiah_cmp_actions(fixture,n,actions,2,&count)==-1);
            assert(count==99 && !memcmp(actions,&saved,sizeof saved));
        }
        int32_t value=-8;
        assert(!messiah_cmp_action_match(fixture,sizeof fixture,actions,1,7,9,0,&value) && value==7);
        assert(!messiah_cmp_action_match(fixture,sizeof fixture,actions,1,7,0,0,&value) && value==0);
        value=-8;
        assert(messiah_cmp_action_match(fixture,sizeof fixture,actions,1,8,9,0,&value)==-1 && value==-8);
        actions[0].member_count=1;
        assert(messiah_cmp_action_match(fixture,sizeof fixture,actions,1,7,9,0,&value)==-1 && value==-8);
        actions[0].members_offset=SIZE_MAX;
        assert(messiah_cmp_action_match(fixture,sizeof fixture,actions,1,7,9,0,&value)==-1 && value==-8);
    }
    {
        /* Outer lists filter by actor class; direct actions do not. */
        uint8_t data[]={7,0,255,255,9,0,0,128,255,255};
        MessiahCmpAction a[]={{0,0,2,0,10,255},{0,4,3,16,7,5}};
        int32_t value=-8;
        assert(!messiah_cmp_action_match(data,sizeof data,a,2,10,9,16,&value) && value==10);
        assert(!messiah_cmp_action_match(data,sizeof data,a,2,10,9,0,&value) && value==0);
        assert(!messiah_cmp_action_match(data,sizeof data,a,2,7,9,0,&value) && value==7);
        assert(!messiah_cmp_action_match(data,sizeof data,a,2,7,32768,16,&value) && value==0);
        a[1].class_mask=0;
        assert(!messiah_cmp_action_match(data,sizeof data,a,2,10,9,0,&value) && value==10);
        a[0].member_count=0;value=-8;
        assert(messiah_cmp_action_match(data,sizeof data,a,2,10,9,0,&value)==-1 && value==-8);
        a[0].member_count=2;data[0]=8;
        assert(messiah_cmp_action_match(data,sizeof data,a,2,10,9,0,&value)==-1 && value==-8);
        assert(!messiah_cmp_action_match(data,sizeof data,a,2,0,9,0,&value) && value==0);
        /* Only the first outer ID is sign-extended in the original loop. */
        uint8_t high[]={7,0,0,128,255,255,9,0,255,255};
        MessiahCmpAction list[]={{0,0,3,0,10,255},{0,6,0,0,7,5},{0,6,2,0,32768,255}};
        assert(!messiah_cmp_action_match(high,sizeof high,list,3,10,9,0,&value) && value==10);
        list[0].members_offset=2;list[0].member_count=2;value=-8;
        assert(messiah_cmp_action_match(high,sizeof high,list,3,10,9,0,&value)==-1 && value==-8);
    }
    {
        uint8_t fixture[148]={0},first[48],second[48],saved[148];
        fixture[20]=1;fixture[58]=3;
        fixture[74]=1;fixture[82]=2;fixture[90]=5;
        float initial=4;memcpy(fixture+76,&initial,4);
        for (unsigned i=96;i<120;++i) fixture[i]=(uint8_t)i;
        memcpy(saved,fixture,sizeof saved);
        MessiahActorVariables a={0},b={second,sizeof second,0,0};
        assert(messiah_actor_variables_from_cmp(fixture,sizeof fixture,0,&a)==-2 && a.count==3 && a.size==48);
        a.data=first;a.capacity=sizeof first;
        assert(!messiah_actor_variables_from_cmp(fixture,sizeof fixture,0,&a));
        assert(!messiah_actor_variables_from_cmp(fixture,sizeof fixture,0,&b));
        assert(!memcmp(first,second,sizeof first));
        uint8_t *av=0,*bv=0;
        assert(!messiah_actor_variable_vector(&a,1,&av) && av==first+24);
        assert(!messiah_actor_variable_vector(&b,1,&bv) && bv==second+24);
        av[0]=3;assert(bv[0]==96 && fixture[96]==96);
        assert(!messiah_actor_variable_vector(&a,2,&av) && av==first+36);
        assert(messiah_actor_variable_vector(&a,0,&av)==-1 && av==first+36);
        uint8_t operation[32]={17,1};operation[10]=10;
        float add=2;memcpy(operation+4,&add,4);
        MessiahMutableScalarScope scope={first,0,0,3,0,0};
        assert(!messiah_scalar_operation(operation,sizeof operation,&scope));
        float result;memcpy(&result,first+4,4);assert(result==6);
        memcpy(&result,second+4,4);assert(result==4);
        assert(!memcmp(fixture,saved,sizeof saved));
        memset(first,0xa5,sizeof first);a.capacity=47;
        assert(messiah_actor_variables_from_cmp(fixture,sizeof fixture,0,&a)==-2 && first[0]==0xa5);
        a.capacity=sizeof first;
        for (size_t n=0;n<sizeof fixture;++n)
            assert(messiah_actor_variables_from_cmp(fixture,n,0,&a)==-1 && first[0]==0xa5);
        assert(messiah_actor_variables_from_cmp(fixture,sizeof fixture,1,&a)==-1);
        a.data=fixture;a.capacity=sizeof fixture;
        assert(messiah_actor_variables_from_cmp(fixture,sizeof fixture,0,&a)==-1);
        assert(!memcmp(fixture,saved,sizeof saved));
    }
    {
        uint8_t header[542]={0};
        MessiahActorCore core={.flags=7},saved;
        header[6]=0x70;header[8]=8;header[9]=255;
        header[32]=40;header[34]=255;header[35]=255;
        header[28]=0x70;header[29]=0x17;
        assert(!messiah_actor_core_from_header(header,sizeof header,&core));
        assert(core.flags==0x107 && core.class_bits==0x70 && core.body_radius==40 && core.feet_radius==40);
        assert(core.body_offset==-1 && core.health==6000 && core.health_limit==6000);
        assert(core.scale>.989f && core.scale<.991f && core.field1c0==255);
        header[8]=0x20;header[36]=30;
        assert(!messiah_actor_core_from_header(header,sizeof header,&core));
        assert(core.scale>2.549f && core.scale<2.551f && core.feet_radius==30);
        saved=core;
        assert(messiah_actor_core_from_header(header,541,&core)==-1);
        assert(!memcmp(&core,&saved,sizeof core));
        header[42]=128;header[43]=127; /* Infinity, not a finite gravity value. */
        assert(messiah_actor_core_from_header(header,sizeof header,&core)==-1);
        assert(!memcmp(&core,&saved,sizeof core));
        MessiahCmpActor definition={0},original=definition;
        assert(messiah_actor_core_from_cmp(header,sizeof header,1439,&definition,&core)==-1);
        assert(!memcmp(&core,&saved,sizeof core) && !memcmp(&definition,&original,sizeof definition));
    }
    {
        uint8_t fixture[44+542+56+28]={0};
        MessiahCmpActor actor={0},saved;
        fixture[12]=1;fixture[20]=2; /* One header, two empty actor programs. */
        fixture[48]=255;fixture[49]=255; /* Header ID 65535. */
        size_t first=44+542;
        fixture[first+4]=255;fixture[first+5]=255;
        fixture[first+6]=255;fixture[first+7]=255; /* Signed actor ID -1. */
        fixture[first+8]=7;fixture[first+10]=9;
        memcpy(fixture+first+28,fixture+first,28);fixture[first+28+8]=12;
        assert(!messiah_cmp_find_actor(fixture,sizeof fixture,-1,&actor));
        assert(actor.descriptor_offset==first && actor.program_ordinal==0 && actor.header_offset==44);
        assert(actor.header_id==65535 && actor.actor_id==-1 && actor.field8==7 && actor.field10==9);
        {
            MessiahActorInstance instance={0};
            instance.core.flags=99;instance.state=99;instance.active_time=99;instance.field214=99;
            assert(!messiah_actor_instance_init(fixture,sizeof fixture,-1,&instance));
            assert(instance.definition.actor_id==-1 && instance.state==7 && instance.initial_action==9);
            assert(!instance.active_time && !instance.field214);
            assert(instance.current_action==9 && !instance.has_ai && instance.ai_class==0);
            assert(instance.core.flags==0x100 && (instance.core.header_flags&4));
            assert(instance.model.ambient[0]==1 && instance.model.ambient[1]==1 && instance.model.ambient[2]==1);
            int32_t answer=123;
            assert(instance.actor_flags==0x2000000);
            assert(!messiah_actor_query(&instance,4,0x100,&answer) && answer==0x100);
            assert(!messiah_actor_query(&instance,67,0x20,&answer) && answer==0);
            assert(!messiah_actor_query(&instance,7,3,&answer) && answer==3);
            assert(!messiah_actor_query(&instance,45,-1,&answer) && answer==-1);
            instance.runtime_id=123;
            assert(!messiah_actor_query(&instance,45,-1,&answer) && answer==123 && instance.definition.actor_id==-1);
            instance.actor_flags=UINT32_C(0x80000020);
            assert(!messiah_actor_query(&instance,67,-1,&answer) && answer==INT32_MIN+32);
            answer=123;
            assert(messiah_actor_query(&instance,59,-1,&answer)==-1 && answer==123);
            MessiahActorInstance previous=instance;
            assert(messiah_actor_instance_init(fixture,sizeof fixture,65535,&instance)==-1);
            assert(!memcmp(&instance,&previous,sizeof instance));
        }
        saved=actor;
        assert(messiah_cmp_find_actor(fixture,sizeof fixture,65535,&actor)==-1);
        assert(!memcmp(&actor,&saved,sizeof actor));
        for (size_t n=0;n<sizeof fixture;++n) {
            assert(messiah_cmp_find_actor(fixture,n,-1,&actor)==-1);
            assert(!memcmp(&actor,&saved,sizeof actor));
        }
        fixture[48]=0;
        assert(messiah_cmp_find_actor(fixture,sizeof fixture,-1,&actor)==-1);
        assert(!memcmp(&actor,&saved,sizeof actor));
    }
    {
        uint8_t fixture[650]={0},storage[8];
        fixture[12]=1;fixture[20]=1;fixture[48]=1;
        fixture[590]=1;fixture[592]=7;fixture[600]=1;fixture[616]=1;
        MessiahParticleScriptSpec script={0};
        assert(!messiah_particle_script_spec(fixture,sizeof fixture,7,&script));
        assert(script.actor_id==7 && script.variable_count==1 && script.vector_count==0);
        assert(script.program_ordinal==0 && script.descriptors.offset==614 && script.descriptors.length==8);
        fixture[590]=255; /* Script override needs no model header. */
        assert(!messiah_particle_script_spec(fixture,sizeof fixture,7,&script));
        fixture[590]=1;
        MessiahParticleScriptSpec old=script;
        assert(messiah_particle_script_spec(fixture,sizeof fixture,-1,&script)==1);
        assert(messiah_particle_script_spec(fixture,sizeof fixture,65543,&script)==-1);
        assert(messiah_particle_script_spec(fixture,sizeof fixture,8,&script)==-1);
        assert(!memcmp(&script,&old,sizeof old));
        memset(storage,0xa5,sizeof storage);
        MessiahActorInstance instance={0};instance.state=99;
        instance.variables.data=storage;instance.variables.capacity=7;
        assert(messiah_actor_instance_init(fixture,sizeof fixture,7,&instance)==-2);
        assert(instance.state==99 && instance.variables.count==1 && instance.variables.size==8 && storage[0]==0xa5);
        instance.variables.capacity=8;
        assert(!messiah_actor_instance_init(fixture,sizeof fixture,7,&instance));
        assert(instance.variables.data==storage && instance.variables.count==1 && instance.state==0 && storage[2]==1);
    }
    uint8_t data[137]={0}; MessiahCmpStats stats;
    {
        uint8_t fixture[72+264+516+206]={0};fixture[0]=1;fixture[4]=1;fixture[8]=2;
        size_t offset=44+264+516;fixture[offset+4]=19;fixture[offset+103+4]=7;
        MessiahCmpSpan table={0};size_t count=0;
        assert(!messiah_cmp_lights(fixture,sizeof fixture,&table,&count));
        assert(table.offset==offset && table.length==206 && count==2);
        assert(fixture[table.offset+4]==19 && fixture[table.offset+107]==7);
        MessiahCmpSpan saved=table;
        assert(messiah_cmp_lights(fixture,sizeof fixture-1,&table,&count)==-1);
        assert(!memcmp(&table,&saved,sizeof table) && count==2);
        fixture[8]=255;
        assert(messiah_cmp_lights(fixture,sizeof fixture,&table,&count)==-1);
        assert(!memcmp(&table,&saved,sizeof table) && count==2);
        assert(!messiah_cmp_lights(data,72,&table,&count));
        assert(table.offset==44 && table.length==0 && count==0);
    }
    {
        uint8_t fixture[72+264+1032+103]={0};fixture[0]=1;fixture[4]=2;fixture[8]=1;
        size_t offset=44+264;fixture[offset]=71;fixture[offset+516]=19;
        MessiahCmpSpan table={0};size_t count=0;
        assert(!messiah_cmp_particles(fixture,sizeof fixture,&table,&count));
        assert(table.offset==offset && table.length==1032 && count==2);
        assert(fixture[table.offset]==71 && fixture[table.offset+516]==19);
        MessiahCmpSpan saved=table;
        assert(messiah_cmp_particles(fixture,sizeof fixture-1,&table,&count)==-1);
        assert(!memcmp(&table,&saved,sizeof table) && count==2);
        fixture[4]=255;
        assert(messiah_cmp_particles(fixture,sizeof fixture,&table,&count)==-1);
        assert(!memcmp(&table,&saved,sizeof table) && count==2);
        assert(!messiah_cmp_particles(data,72,&table,&count));
        assert(table.offset==44 && table.length==0 && count==0);
    }
    {
        uint8_t fixture[72+516+542+6]={0};fixture[4]=1;fixture[12]=1;
        size_t h=44+516;fixture[h]=6;fixture[h+4]=26;fixture[h+6]=0x42;
        fixture[h+0x20]=123;memcpy(fixture+h+542,"a.pik",6);
        fixture[44+0xd0]=26;
        MessiahParticleImageSpec spec={0};
        assert(!messiah_particle_image_spec(fixture,sizeof fixture,0,&spec));
        assert(spec.header_id==26 && spec.header_flags==0x42 && spec.radius==123);
        assert(spec.template_record.offset==44 && spec.template_record.length==516);
        assert(spec.image_path.offset==h+542 && spec.image_path.length==5);
        MessiahParticleImageSpec saved=spec;
        fixture[h+6]=0x72;
        assert(messiah_particle_image_spec(fixture,sizeof fixture,0,&spec)==1);
        assert(!memcmp(&spec,&saved,sizeof spec));fixture[h+6]=0x42;
        fixture[44+0xce]=1;
        assert(messiah_particle_image_spec(fixture,sizeof fixture,0,&spec)==-2);
        fixture[44+0xd2]=1;
        assert(!messiah_particle_image_spec(fixture,sizeof fixture,0,&spec));
        fixture[h+547]='x';
        assert(messiah_particle_image_spec(fixture,sizeof fixture,0,&spec)==-1);
        assert(!memcmp(&spec,&saved,sizeof spec));fixture[h+547]=0;
        fixture[44+0xd0]=25;
        assert(messiah_particle_image_spec(fixture,sizeof fixture,0,&spec)==-1);
        fixture[44+0xd0]=0;
        assert(messiah_particle_image_spec(fixture,sizeof fixture,0,&spec)==-2);
        assert(messiah_particle_image_spec(fixture,sizeof fixture,1,&spec)==-1);
        assert(messiah_particle_image_spec(fixture,sizeof fixture-1,0,&spec)==-1);
        assert(!memcmp(&spec,&saved,sizeof spec));
    }
    MessiahCmpProgramInfo info={0};
    assert(messiah_cmp_program_info(data,72,0,&info)==0);
    assert(info.owner_kind==0 && info.owner_offset==44 && info.variable_offset==72 && info.variable_count==0);
    assert(messiah_cmp_program_info(data,72,1,&info)==-1);
    assert(messiah_cmp_program_info(data,71,0,&info)==-1 && info.owner_offset==44);
    uint8_t owned[108]={0}; owned[20]=1; owned[44+14]=1; owned[72+2]=1;
    assert(messiah_cmp_program_info(owned,sizeof(owned),0,&info)==0);
    assert(info.owner_kind==5 && info.owner_index==0 && info.owner_offset==44 && info.variable_offset==72 && info.variable_count==1);
    assert(messiah_cmp_program_info(owned,sizeof(owned),1,&info)==0);
    assert(info.owner_kind==0 && info.owner_offset==80 && info.variable_offset==108);
    uint8_t inherited[128]={0}; inherited[24]=2; inherited[72]=1;
    assert(messiah_cmp_program_info(inherited,sizeof(inherited),0,&info)==0);
    assert(info.owner_kind==6 && info.owner_index==1 && info.owner_offset==72 && !info.variable_count);
    assert(messiah_cmp_scan(data,72,&stats,NULL,NULL)==0);
    assert(stats.programs==1 && stats.commands==0 && stats.operations==0);
    data[56]=1; data[88]=1; /* one global command, one operation */
    size_t seen=0;
    assert(messiah_cmp_scan(data,136,&stats,events,&seen)==0 && seen==3);
    assert(stats.commands==1 && stats.operations==1);
    load(data,136,0);
    MessiahCmpProgram empty={0};
    assert(messiah_cmp_load_program(data,136,1,&empty)==-1);
    assert(messiah_cmp_load_program(data,135,0,&empty)==-1);
    assert(messiah_cmp_scan(data,136,&stats,abort_event,NULL)==-1);
    for (size_t n=0;n<136;++n) assert(messiah_cmp_scan(data,n,&stats,NULL,NULL)==-1);
    assert(messiah_cmp_scan(data,137,&stats,NULL,NULL)==-1);
    assert(messiah_cmp_scan(NULL,136,&stats,NULL,NULL)==-1);
    assert(messiah_cmp_scan(data,136,NULL,NULL,NULL)==-1);
    /* Mutated counts, flags and kinds may be valid; must never escape bounds. */
    for (size_t i=0;i<136;++i) for (unsigned bit=0;bit<8;++bit) {
        data[i]^=(uint8_t)(1u<<bit);
        (void)messiah_cmp_scan(data,136,&stats,NULL,NULL);
        data[i]^=(uint8_t)(1u<<bit);
    }
    if (argc==2) {
        FILE *f=fopen(argv[1],"rb"); assert(f);
        assert(fseek(f,0,SEEK_END)==0); long n=ftell(f); assert(n>=0);
        rewind(f); uint8_t *bytes=malloc((size_t)n); assert(bytes);
        assert(fread(bytes,1,(size_t)n,f)==(size_t)n); fclose(f);
        assert(messiah_cmp_scan(bytes,(size_t)n,&stats,NULL,NULL)==0);
        printf("programs=%zu commands=%zu operations=%zu\n",stats.programs,stats.commands,stats.operations);
        for (size_t i=0;i<stats.programs;++i) {
            assert(messiah_cmp_program_info(bytes,(size_t)n,i,&info)==0);
            assert(info.variable_offset<=(size_t)n && info.variable_count<=((size_t)n-info.variable_offset)/8);
            load(bytes,(size_t)n,i);
        }
        free(bytes);
    }
    return 0;
}
