#include "play_model.h"
#include "play_landing.h"
#include "play_motion.h"
#include "play_render.h"
#include "play_camera.h"
#include <stdlib.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
static int capture_action(void *context, uint32_t id) {
  unsigned *calls = context; assert(id == 588); ++*calls; return 0;
}
static int capture_fall(void *context,uint32_t id) {
  unsigned *calls=context;assert(id==580);++*calls;return 0;
}
int main(int argc, char **argv) {
  float spawn[3] = {10, 20, 30}, invalid[3] = {0, NAN, 0};
  assert(!play_model_create(NULL, spawn));
  assert(!play_model_create("unused", invalid));
  assert(!play_model_create("unused", NULL));
  assert(!play_model_player(NULL));
  play_model_destroy(NULL);
  if (argc == 1) return 0;
  assert(argc == 2);
  PlayModel *a = play_model_create(argv[1], spawn);
  assert(a);
  const MessiahWorldActor *p = play_model_player(a);
  assert(p && p->actor.runtime_id == 1439 && p->scene == 1);
  assert(!(p->actor.core.header_flags & 2));
  assert(p->actor.variables.count && p->actor.variables.data);
  assert(p->model_instance && p->position.valid);
  assert(p->animation_ready && p->actor.initial_action == 534);
  assert(p->playback.current_action == p->actor.initial_action);
  assert(p->playback.action == p->action_record && p->action_resources);
  assert(p->animations.group_count == 3 && p->selected_group == 0);
  assert(p->playback.group == p->animations.groups + p->selected_group);
  assert(p->playback.group->sequence.field0 == 51 && p->playback.group->speed == 52428);
  float y = spawn[1];
  if (p->actor.core.type & 8) y += p->header_radius - p->header_offset + 5;
  for (unsigned i = 0; i < 5; ++i) {
    assert(p->position.positions[i][0] == spawn[0]);
    assert(p->position.positions[i][1] == y);
    assert(p->position.positions[i][2] == spawn[2]);
  }
  assert(p->rotation_delta[0] == 0 && p->rotation_delta[1] == 10103 &&
         p->rotation_delta[2] == 0);
  assert(play_model_start_yaw(a) == 167.958984375f);
  PlayModel *b = play_model_create(argv[1], spawn);
  assert(b);
  const MessiahWorldActor *q = play_model_player(b);
  assert(q && p != q && p->actor.variables.data != q->actor.variables.data);
  assert(p->model_instance != q->model_instance);
  assert(p->animations.groups != q->animations.groups);
  assert(q->playback.group && q->playback.group->sequence.field0 == 51);
  assert(messiah_model_instance_get(p->model_instance)->model !=
         messiah_model_instance_get(q->model_instance)->model);
  play_model_destroy(a);
  /* Destroying one world must not invalidate another selected player. */
  assert(play_model_player(b) == q && q->actor.runtime_id == 1439);
  MessiahModelMesh *mesh = NULL;
  assert(!play_model_sync(b, spawn, play_model_start_yaw(b), 0));
  assert(!play_model_mesh(b, &mesh));
  assert(mesh && mesh->point_count && mesh->triangle_count);
  messiah_model_mesh_destroy(mesh);
  assert(q->poses && q->pose_count);
  assert(!play_model_sync(b, spawn, 0, 0));
  assert(!play_model_mesh(b, &mesh));
  float first[3]; memcpy(first, mesh->points[0].position, sizeof first);
  messiah_model_mesh_destroy(mesh);
  float moved[3] = {spawn[0] + 75, spawn[1] + 40, spawn[2] - 12};
  assert(!play_model_sync(b, moved, 0, 0));
  assert(!memcmp(q->position.positions[0], moved, 12));
  assert(!memcmp(q->position.positions[3], spawn, 12));
  assert(!play_model_sync(b, moved, 0, 0)); /* Render sync is idempotent. */
  assert(!memcmp(q->position.positions[3], spawn, 12));
  assert(!play_model_mesh(b, &mesh));
  for (unsigned k = 0; k < 3; ++k)
    assert(fabsf(mesh->points[0].position[k] - first[k] - (moved[k] - spawn[k])) < .001f);
  messiah_model_mesh_destroy(mesh);
  MessiahWorldActor snapshot = *q;
  assert(play_model_sync(b, invalid, 0, 0));
  assert(play_model_sync(b, moved, NAN, 0));
  assert(!memcmp(q, &snapshot, sizeof snapshot));
  assert(!play_model_tick(b, 0, 0, 100));
  assert(!play_model_mesh(b, &mesh));
  messiah_model_mesh_destroy(mesh);
  assert(q->pose.packed_frame == 0); /* Transition suppresses first clock increment. */
  assert(!play_model_mesh(b, &mesh));
  messiah_model_mesh_destroy(mesh);
  assert(q->pose.packed_frame == 0);
  assert(!play_model_sync(b, spawn, 90, 1)); /* Reset while paused. */
  for (unsigned k = 0; k < 5; ++k)
    assert(!memcmp(q->position.positions[k], spawn, 12));
  assert(fabsf(q->orientation[6] - 1) < .00001f);
  assert(!play_model_mesh(b, &mesh));
  messiah_model_mesh_destroy(mesh);
  assert(q->pose.packed_frame == 0 && q->pose.blend == 0);
  assert(!play_model_tick(b, 3, 1, 0));
  assert(q->actor.current_action == 553 && q->previous_action == 534);
  assert(q->playback.phase == 0 && q->playback.group->speed == 98304);
  assert(!play_model_tick(b, 3, 1, 0));
  assert(q->playback.phase == 98304);
  assert(!play_model_mesh(b, &mesh));
  messiah_model_mesh_destroy(mesh);
  uint32_t frame = q->pose.packed_frame;
  assert(!play_model_mesh(b, &mesh));
  messiah_model_mesh_destroy(mesh);
  assert(q->pose.packed_frame == frame && frame == 98304);
  assert(!play_model_tick(b, 0, 0, 100));
  assert(q->actor.current_action == 572);
  assert(!play_model_tick(b, 0, 0, -100));
  assert(q->actor.current_action == 580 && q->previous_action == 572);
  for (unsigned i = 0; i < 1000; ++i) assert(!play_model_tick(b, 0, 0, -100));
  assert(q->playback.phase < (uint32_t)q->playback.group->sequence.field0 * 65536);
  assert(!play_model_mesh(b, &mesh));
  messiah_model_mesh_destroy(mesh);
  assert(!play_model_tick(b, 0, 1, 0));
  assert(q->actor.current_action == 588 && q->previous_action == 580);
  assert((q->actor.state & 17) == 17);
  assert(play_model_movement_locked(b));
  unsigned landing_ticks = 0;
  while (play_model_movement_locked(b) && landing_ticks++ < 100)
    assert(!play_model_tick(b, 3, 1, 0));
  assert(landing_ticks == 29 && !play_model_movement_locked(b));
  int32_t ended=-1;
  assert(!messiah_actor_query(&q->actor,1,-1,&ended) && ended==8);
  assert(!play_model_tick(b, 3, 1, 0));
  assert(!messiah_actor_query(&q->actor,1,-1,&ended) && ended==0);
  assert(q->actor.current_action == 553 && q->previous_action == 588);
  /* Air input must require a fresh press, retain compiled phase changes,
   * switch to the original glide action after holding, and land normally. */
  float lift=123;
  assert(!play_model_air_step(b,1,0,0,1,1,&lift) && lift==123);
  assert(!play_model_air_step(b,0,-60,0,1,1,&lift));
  assert(play_model_air_step(b,0,-60,1,1,1,&lift)==1);
  assert(fabsf(lift-9.8f)<.0001f && q->actor.current_action==579);
  assert(q->playback.phase==3*65536);
  assert(!play_model_tick(b,0,0,lift*60));
  for (unsigned i=0;i<16;++i) {
    assert(play_model_air_step(b,0,lift*60,0,1,1,&lift)==1);
    assert(!play_model_tick(b,0,0,lift*60));
    assert(!play_model_mesh(b,&mesh));messiah_model_mesh_destroy(mesh);
  }
  assert(q->actor.current_action==578);
  assert(play_model_air_step(b,0,lift*60,0,0,1,&lift)==1);
  assert(!play_model_tick(b,0,0,lift*60));
  assert(q->actor.current_action==580);
  assert(!play_model_tick(b,0,1,0));
  assert(q->actor.current_action==588 && play_model_movement_locked(b));
  assert(!play_model_sync(b,spawn,0,2));
  assert(!play_model_air_step(b,0,0,0,1,1,&lift));
  assert(play_model_air_step(b,0,-60,1,0,1,&lift)==1);
  assert(!play_model_tick(b,0,0,lift*60));
  for (unsigned i=1;i<10;++i) {
    assert(play_model_air_step(b,0,lift*60,0,0,1,&lift)==1);
    assert(!play_model_tick(b,0,0,lift*60));
  }
  assert(q->actor.current_action==580);
  assert(!play_model_air_step(b,0,lift*60,0,0,1,&lift));
  assert(!play_model_sync(b,spawn,0,3));
  /* Execute actual compiled routine with ground/ceiling observations. */
  char cmp_path[4096];snprintf(cmp_path, sizeof cmp_path, "%s/Messiah.cmp", argv[1]);
  FILE *file=fopen(cmp_path,"rb");assert(file);
  assert(!fseek(file,0,SEEK_END));long bytes=ftell(file);assert(bytes>0);rewind(file);
  uint8_t *cmp=malloc((size_t)bytes);assert(cmp);
  assert(fread(cmp,1,(size_t)bytes,file)==(size_t)bytes);fclose(file);
  PlayLanding *script=play_landing_create(cmp,(size_t)bytes);assert(script);
  MessiahActorInstance probe=q->actor, before=probe;
  unsigned requests=0;
  assert(!play_landing_run(script,&probe,0,capture_action,&requests));
  assert(!requests && !memcmp(&probe,&before,sizeof probe));
  probe.actor_flags|=0x8000000;before=probe;
  assert(!play_landing_run(script,&probe,1,capture_action,&requests));
  assert(!requests && !memcmp(&probe,&before,sizeof probe));
  probe.actor_flags&=~UINT32_C(0x8000000);probe.state=2|4|8|32;
  assert(!play_landing_run(script,&probe,1,capture_action,&requests));
  assert(requests==1 && (probe.state&17)==17 && !(probe.state&(2|4|8|32)));
  const MessiahCameraState *camera=play_landing_camera(script);
  assert(camera->ground_clearance==100 && (camera->valid & MESSIAH_CAMERA_PAIR));
  /* Actual Sub_Jump must observe the clock's +180 end flag. It remains in
   * jump without that event, changes to flying when held at completion, and
   * executes nested InitFall on release after minimum hold. */
  for (unsigned i=0;i<15;++i) assert(!play_model_tick(b,0,0,100));
  assert(q->actor.current_action==572);
  assert(!messiah_actor_query(&q->actor,1,-1,&ended) && ended==8);
  probe=q->actor;probe.state=32;probe.core.flags=0x800;
  probe.core.header_flags&=(uint16_t)~8u;
  float jump_count=4,pull=15,jump_delta[3]={0};unsigned fall_requests=0;
  assert(!play_jump_run(script,&probe,3*65536,&jump_count,&pull,jump_delta,capture_fall,&fall_requests));
  assert(probe.state==32 && jump_count==5 && pull==14 && jump_delta[1]==14 && !fall_requests);
  probe.core.header_flags=q->actor.core.header_flags;jump_delta[1]=0;
  assert(!play_jump_run(script,&probe,3*65536,&jump_count,&pull,jump_delta,capture_fall,&fall_requests));
  assert(probe.state==4 && jump_count==0 && pull==13 && jump_delta[1]==13 && !fall_requests);
  probe.state=32;probe.core.flags=1;probe.core.header_flags&=(uint16_t)~8u;
  jump_count=3;jump_delta[1]=0;
  assert(!play_jump_run(script,&probe,3*65536,&jump_count,&pull,jump_delta,capture_fall,&fall_requests));
  assert(probe.state==2 && jump_count==0 && pull==0 && jump_delta[1]==0 && fall_requests==1);
  probe.state=32;jump_count=0;pull=15;jump_delta[1]=0;
  assert(!play_jump_run(script,&probe,0,&jump_count,&pull,jump_delta,capture_fall,&fall_requests));
  assert(probe.state==32 && jump_count==1 && fabsf(pull-13.6f)<.00001f &&
         fabsf(jump_delta[1]-20.6f)<.00001f && fall_requests==1);
  assert(!play_model_sync(b,spawn,0,4));
  assert(!messiah_actor_query(&q->actor,1,-1,&ended) && ended==0);
  puts("PASS compiled jump: real clock event -> flying, consumed/reset event, minimum hold and nested InitFall");
  /* Live controller now consumes Sub_Jump's Move output, not the old260u/s
   * impulse: quick release retains minimum hold, sustained hold reaches flight. */
  assert(play_model_air_step(b,1,0,1,1,1,&lift)==1 && lift==14);
  assert(!play_model_tick(b,0,0,lift*60));
  assert(q->actor.current_action==572 && (q->actor.state&32));
  for (unsigned i=0;i<2;++i) {
    assert(play_model_air_step(b,0,lift*60,0,0,1,&lift)==1 && lift==13-(float)i);
    assert(!play_model_tick(b,0,0,lift*60));
  }
  assert(play_model_air_step(b,0,lift*60,0,0,1,&lift)==1 && lift==0);
  assert(!play_model_tick(b,0,0,0) && q->actor.current_action==580 && (q->actor.state&2));
  assert(!play_model_sync(b,spawn,0,5));
  lift=0;
  for (unsigned i=0;i<16;++i) {
    assert(play_model_air_step(b,i==0,lift*60,i==0,1,1,&lift)==1);
    assert(lift==14-(float)i);
    assert(!play_model_tick(b,0,0,lift*60));
  }
  assert(q->actor.state&4);
  assert(play_model_air_step(b,0,lift*60,0,1,1,&lift)==1 && fabsf(lift+1.2f)<.00001f);
  assert(!play_model_tick(b,0,0,lift*60) && q->actor.current_action==579);
  assert(!play_model_sync(b,spawn,0,6));
  assert(play_model_air_step(b,1,0,1,1,0,&lift)==1 && fabsf(lift-20.6f)<.00001f);
  assert(!play_model_tick(b,0,0,lift*60));
  /* Collision stopped ascent: do not keep pushing upward through the ceiling. */
  assert(play_model_air_step(b,0,0,0,1,1,&lift)==1 && lift==-1);
  assert(!play_model_sync(b,spawn,0,7));
  puts("PASS live jump movement: minimum hold, stationary lift, held jump -> flap, ceiling feedback and reset");
  /* Compiled Sub_BobFlapControl: cover every strength band, frame jump,
   * fractional phase preservation and by-reference strength clamp. */
  const float strengths[]={-1,0,.999f,1,1.999f,2,2.999f,3,3.999f,4,4.999f,5,6};
  unsigned flap_cases=0;
  for (unsigned band=0;band<sizeof strengths/sizeof *strengths;++band)
    for (unsigned frame=0;frame<15;++frame) {
      float strength=strengths[band],delta[3]={2,-3,4};
      uint32_t phase=frame*65536+12345,expected=phase;
      if (strength>=0 && strength<5) {
        unsigned lower=strength<3?3:strength<4?2:1;
        unsigned cut=strength<1?4:strength<2?5:strength<3?6:strength<4?8:10;
        unsigned resume=strength<1?11:strength<2?10:strength<3?9:strength<4?11:12;
        if (frame<lower) expected=lower*65536;
        else if (frame==cut) expected=resume*65536;
      }
      assert(!play_flap_run(script,&phase,&strength,delta));
      assert(phase==expected && strength==fminf(strengths[band],5));
      assert(delta[0]==2 && delta[2]==4);
      assert(delta[1]==(strengths[band]>=0 && frame<=6?8:-3));
      ++flap_cases;
    }
  uint32_t phase=123;float strength=NAN,delta[3]={1,2,3};
  assert(play_flap_run(script,&phase,&strength,delta));
  assert(phase==123 && isnan(strength) && delta[1]==2);
  printf("PASS compiled flap script: %u frame/strength cases\n",flap_cases);
  play_landing_destroy(script);free(cmp);
  /* Large script movement must still sweep against the real ceiling/floor.
   * Zero displacement overrides gravity; invalid input leaves motion intact. */
  snprintf(cmp_path,sizeof cmp_path,"%s/pc/3dxprj/S1R4.3dx",argv[1]);
  file=fopen(cmp_path,"rb");assert(file);
  assert(!fseek(file,0,SEEK_END));bytes=ftell(file);assert(bytes>128);rewind(file);
  uint8_t *scene_data=malloc((size_t)bytes);assert(scene_data);
  assert(fread(scene_data,1,(size_t)bytes,file)==(size_t)bytes);fclose(file);
  unsigned nm=scene_data[2]|(unsigned)scene_data[3]<<8,nt=scene_data[16]|(unsigned)scene_data[17]<<8;
  MessiahMesh *meshes=calloc(nm,sizeof *meshes);MessiahTexture *textures=calloc(nt,sizeof *textures);
  Messiah3dx scene={0};assert(meshes && textures);
  assert(!messiah_3dx_open(&scene,scene_data,(size_t)bytes,meshes,nm,textures,nt));
  /* S1R4 EXIT signs face into the scene from the -X wall. Their stored U
   * increases along +Z, which must project to screen right when looking -X. */
  double screen_right[3],screen_up[3],screen_back[3];
  play_camera_axes(90,0,screen_right,screen_up,screen_back);
  unsigned sign_edges=0;
  for (unsigned m=0;m<nm;++m) for (unsigned face=0;face<meshes[m].quads;++face) {
    uint16_t ids[4];float uv[8];int32_t material;
    assert(!messiah_3dx_polygon(&scene,m,1,face,ids,uv,&material));
    if (material!=4) continue;
    for (unsigned i=0;i<4;++i) for (unsigned j=i+1;j<4;++j) {
      if (uv[i*2]==uv[j*2] || uv[i*2+1]!=uv[j*2+1]) continue;
      float local[3];double a_point[3],b_point[3],dx=0;
      assert(!messiah_3dx_vertex(&scene,m,ids[i],local,a_point));
      assert(!messiah_3dx_vertex(&scene,m,ids[j],local,b_point));
      for (unsigned k=0;k<3;++k) dx+=(b_point[k]-a_point[k])*screen_right[k];
      assert(dx*(uv[j*2]-uv[i*2])>0);++sign_edges;
    }
  }
  assert(sign_edges>=2);
  printf("PASS EXIT sign orientation: %u edges read left-to-right\n",sign_edges);
  CollisionProbe collision={0};PlayMotion motion={0};
  assert(!probe_workspace(&collision,&scene));
  assert(!messiah_3dx_spawn_point(scene_data,(size_t)bytes,collision.spawn));
  memcpy(collision.position,collision.spawn,12);collision.position[1]=31;
  float vertical=0;
  assert(!play_step_air(&collision,&scene,&motion,0,0,0,0,&vertical));
  assert(collision.position[1]==31 && motion.velocity==0);
  vertical=5000;
  assert(!play_step_air(&collision,&scene,&motion,0,0,0,0,&vertical));
  printf("flight ceiling: y=%g contacts=%u velocity=%g\n",collision.position[1],collision.contacts,motion.velocity);
  assert(collision.contacts && collision.position[1]>31 && collision.position[1]<5031 && motion.velocity==0);
  vertical=-5000;
  assert(!play_step_air(&collision,&scene,&motion,0,0,0,0,&vertical));
  assert(fabsf(collision.position[1]-31)<.001f && motion.grounded && motion.velocity==0);
  PlayMotion motion_before=motion;float position_before[3];memcpy(position_before,collision.position,12);
  vertical=NAN;assert(play_step_air(&collision,&scene,&motion,0,0,0,0,&vertical));
  assert(!memcmp(&motion,&motion_before,sizeof motion) && !memcmp(collision.position,position_before,12));
  vertical=0;
  assert(!play_step_air(&collision,&scene,&motion,180,0,.1f,0,&vertical));
  assert(collision.position[0]>position_before[0]+.2f);
  memcpy(position_before,collision.position,12);
  assert(!play_step_air(&collision,&scene,&motion,90,0,.1f,0,&vertical));
  assert(collision.position[2]>position_before[2]+.2f);
  float peaks[3]={0};unsigned touchdown[3]={0};
  for (unsigned scenario=0;scenario<3;++scenario) {
    memcpy(collision.position,collision.spawn,12);collision.position[1]=31;
    motion=(PlayMotion){.grounded=1};
    assert(!play_model_sync(b,collision.position,0,8+scenario));
    for (unsigned tick=0;tick<120;++tick) {
      float old[3];memcpy(old,collision.position,12);
      int held=scenario?tick<50:tick==0;
      int moving=scenario!=2 && !play_model_movement_locked(b);
      int active=play_model_air_step(b,motion.grounded,motion.velocity,tick==0,held,moving,&vertical);
      assert(active>=0);
      assert(!play_step_air(&collision,&scene,&motion,180,(float)moving,0,tick==0,active?&vertical:NULL));
      assert(!play_model_sync(b,collision.position,motion.yaw,8+scenario));
      assert(!play_model_tick(b,hypotf(collision.position[0]-old[0],collision.position[2]-old[2]),motion.grounded,motion.velocity));
      peaks[scenario]=fmaxf(peaks[scenario],collision.position[1]);
      if (tick && motion.grounded && !touchdown[scenario]) touchdown[scenario]=tick;
    }
    assert(motion.jumps==1 && motion.landings==1 && !motion.resets && motion.grounded);
  }
  assert(fabsf(peaks[0]-70)<.001f && peaks[1]>peaks[0] && peaks[2]>peaks[1]);
  assert(touchdown[1]>touchdown[0]);
  printf("PASS scene jump trajectories: tap/held/stationary peaks=%g,%g,%g touchdown=%u,%u,%u\n",
    peaks[0],peaks[1],peaks[2],touchdown[0],touchdown[1],touchdown[2]);
  probe_free(&collision);free(textures);free(meshes);free(scene_data);
  snapshot = *q;
  assert(play_model_tick(b, NAN, 1, 0));
  assert(play_model_tick(b, 0, 0, INFINITY));
  assert(!memcmp(q, &snapshot, sizeof snapshot));
  /* Render samples interpolate world-space mesh points without advancing the
   * original actor/animation or overwriting collision position. */
  PlayRender render={0};const MessiahModelMesh *draw=NULL;
  assert(!play_model_sync(b,spawn,0,20));
  for (unsigned repeat=0;repeat<20;++repeat) {
    assert(!play_model_tick(b,3,0,-10) && q->actor.current_action==553);
    assert(!play_model_tick(b,3,1,0) && q->actor.current_action==553);
    assert(!play_model_movement_locked(b));
  }
  for (unsigned tick=1;tick<=4;++tick) assert(!play_model_tick(b,3,0,-10*(float)tick));
  assert(q->actor.current_action==580);
  assert(!play_model_tick(b,0,1,0) && q->actor.current_action==588);
  assert(play_model_movement_locked(b));
  assert(!play_model_sync(b,spawn,0,22));
  assert(!play_render_capture(&render,b,22));
  assert(!play_render_sample(&render,1,&draw));
  float original_x=draw->points[0].position[0];
  float next_position[3]={spawn[0]+12,spawn[1],spawn[2]};
  assert(!play_model_sync(b,next_position,0,22));
  assert(!play_render_capture(&render,b,22));
  snapshot=*q;
  for (unsigned sample=0;sample<145;++sample) {
    double alpha=sample/144.0;
    assert(!play_render_sample(&render,alpha,&draw));
    assert(fabsf(draw->points[0].position[0]-original_x-(float)(alpha*12))<.001f);
    assert(!memcmp(q,&snapshot,sizeof snapshot));
  }
  assert(!play_model_sync(b,next_position,0,23));
  assert(!play_render_capture(&render,b,23) && !render.previous);
  assert(!play_render_sample(&render,0,&draw));
  assert(fabsf(draw->points[0].position[0]-original_x-12)<.001f);
  const MessiahModelMesh *unchanged=draw;
  assert(play_render_sample(&render,NAN,&draw) && draw==unchanged);
  play_render_destroy(&render);
  puts("PASS render interpolation: 145 intermediate samples, unchanged simulation, reset snap");
  play_model_destroy(b);
  puts("PASS playable world: owned locals/model instance, player selection, original spawn adjustment, independent destruction, live placement/mesh, pose timing, paused reset and atomic invalid sync");
  return 0;
}
