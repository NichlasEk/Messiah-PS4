/* Host startup resource preflight. Geometry readiness is not scene activation. */
#include "messiah_scn.h"
#include "messiah_3dx.h"
#include "messiah_collision.h"
#include "messiah_world_actor.h"
#include "messiah_pose.h"
#include "messiah_model_mesh.h"
#include <inttypes.h>
#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

typedef struct {
    char *path;
    uint8_t *bytes;
    MessiahMesh *meshes;
    MessiahTexture *textures;
    Messiah3dx model;
    size_t tree_nodes;
} Scene;

static uint8_t *read_blob(const char *path,size_t *size) {
    FILE *f=fopen(path,"rb");
    if (!f) return NULL;
    if (fseek(f,0,SEEK_END)) {fclose(f);return NULL;}
    long n=ftell(f);
    if (n<0 || n>256*1024*1024) {fclose(f);return NULL;}
    rewind(f);
    uint8_t *p=malloc(n?(size_t)n:1);
    if (!p || fread(p,1,(size_t)n,f)!=(size_t)n) {free(p);fclose(f);return NULL;}
    fclose(f);*size=(size_t)n;return p;
}

/* Windows assets use case-insensitive filenames. Ambiguity is an error,
 * rather than dependence on directory iteration order on a Linux host. */
static char *resolve(const char *directory,const char *name) {
    if (strchr(name,'/') || strchr(name,'\\') || !strcmp(name,".") || !strcmp(name,"..")) return NULL;
    DIR *dir=opendir(directory);if (!dir) return NULL;
    char *path=NULL;struct dirent *entry;
    while ((entry=readdir(dir))) {
        if (strcasecmp(entry->d_name,name)) continue;
        if (path) {free(path);path=NULL;break;}
        size_t n=strlen(directory)+strlen(entry->d_name)+2;
        path=malloc(n);if (!path) break;
        snprintf(path,n,"%s/%s",directory,entry->d_name);
    }
    closedir(dir);return path;
}

static int prepare(Scene *scene) {
    size_t size=0;
    scene->bytes=read_blob(scene->path,&size);
    if (!scene->bytes || size<128) return -1;
    const uint8_t *p=scene->bytes;
    unsigned meshes=p[2]|(unsigned)p[3]<<8,textures=p[16]|(unsigned)p[17]<<8;
    scene->meshes=calloc(meshes?meshes:1,sizeof(*scene->meshes));
    scene->textures=calloc(textures?textures:1,sizeof(*scene->textures));
    if (!scene->meshes || !scene->textures || messiah_3dx_open(&scene->model,p,size,
        scene->meshes,meshes,scene->textures,textures)) return -1;
    for (unsigned i=0;i<=meshes;++i) {
        const uint8_t *tree;size_t bytes,count=0,consumed=0;
        if (messiah_3dx_collision_tree(&scene->model,i,&tree,&bytes)) return -1;
        int status=messiah_collision_tree_load(tree,bytes,NULL,0,&count,&consumed);
        if ((status && status!=-2) || count>1000000) return -1;
        MessiahCollisionNode *nodes=calloc(count?count:1,sizeof(*nodes));
        if (!nodes) return -1;
        status=messiah_collision_tree_load(tree,bytes,nodes,count,&count,&consumed);
        free(nodes);
        if (status) return -1;
        scene->tree_nodes+=count;
    }
    return 0;
}

/* Explicit120-stage integration run; eligibility/game-tick order is external. */
static int pose_snapshot(MessiahWorldActors *actors,uint64_t handle) {
    MessiahWorldActor *a=messiah_world_actor_get(actors,handle);
    const MessiahModel *resource=messiah_model_instance_get(a->model_instance)->model;
    const MessiahModelView *model=messiah_model_get(resource);
    size_t bytes=model->node_count*12*sizeof(float);
    float *previous=calloc(1,bytes);int result=-1;unsigned changes=0;
    size_t points=0,triangles=0;uint64_t hash=UINT64_C(14695981039346656037);
    if (!previous) goto done;
    for (unsigned step=0;step<120;++step) {
        if (messiah_world_actor_update_pose(actors,handle,1024*1024)) goto done;
        if (step && memcmp(a->poses,previous,bytes)) ++changes;
        memcpy(previous,a->poses,bytes);
        for (size_t j=0;j<bytes;++j) hash=(hash^((const uint8_t *)a->poses)[j])*UINT64_C(1099511628211);
        MessiahModelMesh *mesh=NULL;
        if (messiah_model_mesh_create(resource,a->poses,a->pose_count,1,16*1024*1024,&mesh)) goto done;
        points=mesh->point_count;triangles=mesh->triangle_count;messiah_model_mesh_destroy(mesh);
    }
    printf("persistent_pose actor=%" PRIu64 " updates=%u phase=%u events=%u changed=%u nodes=%zu points=%zu triangles=%zu hash=%016" PRIx64 "; no movement/scheduler\n",
        handle,a->pose_updates,a->playback.phase,a->animation_events,changes,a->pose_count,points,triangles,hash);
    printf("motion_target actor=%" PRIu64 " position=%.9g,%.9g,%.9g requested=%.9g,%.9g,%.9g; collision pending\n",
        handle,a->position.positions[0][0],a->position.positions[0][1],a->position.positions[0][2],
        a->requested_position[0],a->requested_position[1],a->requested_position[2]);
    result=0;
done:
    free(previous);return result;
}

/* Synthetic query program executes through the VM against live contact data;
 * it is deliberately separate from the unintegrated original actor program. */
static int contact_script(MessiahWorldActors *actors,uint64_t handle) {
    uint8_t data[200]={0},records[32],global_data[24]={0};
    MessiahCommandLinks link;MessiahCmpCommand command;MessiahCmpSpan operations[3];
    MessiahCmpProgram program={records,&link,&command,operations,1,3,0,0,{0,0}};
    int16_t ids[3]={18,44,26};data[56]=1;data[75]=255;data[88]=3;
    for (unsigned i=0;i<3;++i) {
        uint8_t *op=data+104+32*i;float id=ids[i];
        op[0]=17;op[1]=0x10;op[8]=(uint8_t)i;op[10]=9;
        memcpy(op+4,&id,4);global_data[8*i+2]=1;
    }
    if (messiah_cmp_load_program(data,sizeof data,0,&program)) return -1;
    MessiahActorVariables globals={global_data,sizeof global_data,3,sizeof global_data};
    size_t budget=100;MessiahScalarRun report;
    if (messiah_world_actor_run_script(actors,handle,data,sizeof data,&program,&globals,NULL,&budget,&report)) return -1;
    for (unsigned i=0;i<3;++i) {
        int32_t expected;float actual;
        if (messiah_world_actor_collision_query(actors,handle,ids[i],-1,&expected)) return -1;
        memcpy(&actual,global_data+8*i+4,4);
        if (actual!=(float)expected) return -1;
    }
    printf("diagnostic_contact_script actor=%" PRIu64 " operations=%zu; synthetic query18/44/26 assignments through VM, not original Bob script\n",handle,report.operations);
    return report.operations==3?0:-1;
}

/* Explicit diagnostic registry, NOT original scene activation. */
static int ground_snapshot(MessiahWorldActors *actors,uint64_t handle,Scene *scene,uint16_t owner_flags,int motion) {
    MessiahWorldActor *a=messiah_world_actor_get(actors,handle);
    size_t n=scene->tree_nodes?scene->tree_nodes:1;
    MessiahCollisionWorkspace scratch[2]={{0}};int result=-1;
    for (unsigned i=0;i<2;++i) {
        scratch[i].nodes=calloc(n,sizeof *scratch[i].nodes);
        scratch[i].stack=calloc(n,sizeof *scratch[i].stack);
        scratch[i].candidates=calloc(n,sizeof *scratch[i].candidates);
        scratch[i].node_capacity=scratch[i].stack_capacity=scratch[i].candidate_capacity=n;
        if (!scratch[i].nodes || !scratch[i].stack || !scratch[i].candidates) goto done;
    }
    MessiahCollisionScene entry={&scene->model,a->scene,owner_flags,1,1};
    MessiahSceneMoveConfig config={0,0,0,1,1,n,n,n};
    float offset[3]={0,a->actor.core.feet_offset,0};
    if (motion) {
        /* Explicit resumed snapshot: not a claim about constructor ordering. */
        memcpy(a->previous_orientation,a->orientation,sizeof a->previous_orientation);
        unsigned contacts=0,grounded=0,changed=0,stationary_tail=0,settled_tail=0;float initial_y=a->position.positions[0][1];
        float last_y=initial_y,last_position[3];
        memcpy(last_position,a->position.positions[0],sizeof last_position);
        for (unsigned tick=0;tick<120;++tick) {
            result=messiah_world_actor_update_pose(actors,handle,16*1024*1024);
            if (result) goto motion_error;
            result=messiah_world_actor_apply_ground_motion(actors,handle,offset,&entry,1,0,2,
                &config,&scratch[0],&scratch[1]);
            if (result) goto motion_error;
            MessiahSceneMoveConfig movement=config;movement.iterations=5;
            result=messiah_world_actor_collide_sphere(actors,handle,offset,&entry,1,6,
                &movement,&scratch[0],&scratch[1]);
            if (result) goto motion_error;
            contacts+=a->movement.contacts;grounded+=!!(a->actor.core.flags&0x80000);
            stationary_tail=memcmp(last_position,a->position.positions[0],sizeof last_position)?0:stationary_tail+1;
            memcpy(last_position,a->position.positions[0],sizeof last_position);
            settled_tail=(a->position.positions[0][1]==last_y && a->physical_velocity[1]==0 &&
                (a->actor.core.flags&0x80000))?settled_tail+1:0;
            changed+=a->position.positions[0][1]!=last_y;last_y=a->position.positions[0][1];
            result=messiah_world_actor_publish_contact(actors,handle);
            if (result) goto motion_error;
            result=messiah_world_actor_finish_motion(actors,handle);
            if (result) goto motion_error;
            if (tick<20 || tick>=115)
                printf("diagnostic_motion_step tick=%u y=%.9g velocity_y=%.9g ground_contacts=%u move_contacts=%u flags=%08x x=%.9g z=%.9g root_dx=%.9g root_dz=%.9g vx=%.9g vz=%.9g\n",
                    tick+1,last_y,a->physical_velocity[1],a->ground_movement.contacts,a->movement.contacts,a->actor.core.flags,a->position.positions[0][0],a->position.positions[0][2],a->pose.delta[0],a->pose.delta[2],a->physical_velocity[0],a->physical_velocity[2]);
        }
        printf("diagnostic_motion actor=%" PRIu64 " steps=120 initial_y=%.9g final_y=%.9g changed=%u contacts=%u grounded=%u stationary_tail=%u settled_tail=%u velocity_y=%.9g; explicit static-scene stages, no scheduler/platform/script proof\n",
            handle,initial_y,last_y,changed,contacts,grounded,stationary_tail,settled_tail,a->physical_velocity[1]);
        int32_t angle,face,material;
        if (messiah_world_actor_collision_query(actors,handle,18,-1,&angle) ||
            messiah_world_actor_collision_query(actors,handle,44,-1,&face) ||
            messiah_world_actor_collision_query(actors,handle,26,-1,&material)) {
            result=-1;goto motion_error;
        }
        printf("diagnostic_contact actor=%" PRIu64 " angle=%d face=%d material=%08x normal=%.9g,%.9g,%.9g; native query18/44/26, no script execution\n",
            handle,angle,face,(unsigned)material,a->contact.normal[0],a->contact.normal[1],a->contact.normal[2]);
        result=contact_script(actors,handle);
        if (result) goto motion_error;
        result=0;goto done;
motion_error:
        fprintf(stderr,"Diagnostic motion failed status=%d\n",result);goto done;
    }
    result=messiah_world_actor_apply_ground_motion(actors,handle,offset,&entry,1,0,2,
        &config,&scratch[0],&scratch[1]);
    printf("diagnostic_ground actor=%" PRIu64 " status=%d type=%u action_flags=%u sphere_contacts=%u ray_used=%u ray_contacts=%u distance=%d target_y=%.9g velocity_y=%.9g; selected scene enabled only in diagnostic registry, no game activation\n",
        handle,result,a->actor.core.type,a->action_record[3],a->ground_movement.contacts,
        a->ground_ray_used,a->ground_ray.contacts,a->ground_distance,a->requested_position[1],a->physical_velocity[1]);
done:
    for (unsigned i=0;i<2;++i) {free(scratch[i].nodes);free(scratch[i].stack);free(scratch[i].candidates);}
    return result;
}
int main(int argc,char **argv) {
    if ((argc!=3 && argc!=7 && argc!=12 && argc!=13) || (argc==13 && strcmp(argv[12],"--ground-probe") && strcmp(argv[12],"--motion-probe"))) {fprintf(stderr,"Usage: %s level.scn 3dx-directory [Messiah.cmp ACTOR_ID model.dcr cache.000max [anim.idx anim.dta seed0 seed1 seed2 [--ground-probe|--motion-probe]]]\n",argv[0]);return 2;}
    int32_t actor_id=0;
    if (argc>=7) {
        char *end;long id=strtol(argv[4],&end,10);
        if (!*argv[4] || *end || id<INT16_MIN || id>INT16_MAX) return 2;
        actor_id=(int32_t)id;
    }
    uint8_t *cmp=NULL,*dcr=NULL,*cache=NULL;size_t cmp_size=0,dcr_size=0,cache_size=0;
    MessiahModel *actor_model=NULL;MessiahWorldActors *actors=NULL;
    uint8_t *animation_index=NULL,*animation_data=NULL;size_t index_size=0,animation_size=0,action_count=0;
    MessiahAnimationArchive archive={0};MessiahAnimationRandom random={{0,0,0}};
    MessiahCmpAction *actions=NULL;
    if (argc>=12) for (unsigned i=0;i<3;++i) {
        char *end;unsigned long n=strtoul(argv[9+i],&end,10);
        if (!*argv[9+i] || *end || n>UINT32_MAX) return 2;
        random.words[i]=(uint32_t)n;
    }
    size_t size=0,prepared=0,spawns=0;int result=1;
    uint8_t *data=read_blob(argv[1],&size);MessiahScn view={0};Scene *scenes=NULL;MessiahScnInitial *states=NULL;
    if (!data || messiah_scn_open(data,size,&view)) {
        fprintf(stderr,"SCN invalid or unreadable: %s\n",argv[1]);goto done;
    }
    scenes=calloc(view.count?view.count:1,sizeof(*scenes));if (!scenes) goto done;
    states=calloc(view.count?view.count:1,sizeof(*states));if (!states) goto done;
    for (size_t i=0;i<view.count;++i)
        if (messiah_scn_initial(&view,i,SIZE_MAX,states+i)) goto done;
    if (argc>=7) {
        MessiahActorModelSpec spec;
        cmp=read_blob(argv[3],&cmp_size);dcr=read_blob(argv[5],&dcr_size);cache=read_blob(argv[6],&cache_size);
        if (!cmp || !dcr || !cache || messiah_actor_model_spec(cmp,cmp_size,actor_id,&spec)) goto done;
        size_t n=spec.model_path.length,hostlen=strlen(argv[5]);
        if (n>hostlen) goto done;
        for (size_t j=0;j<n;++j) {
            unsigned char a=cmp[spec.model_path.offset+j],b=(unsigned char)argv[5][hostlen-n+j];
            if (a=='\\') a='/';
            if (b=='\\') b='/';
            if (tolower(a)!=tolower(b)) goto done;
        }
        if (messiah_model_create_cached(dcr,dcr_size,cache,cache_size,spec.resource_scale,8,0x40,spec.material_flags,1000000,&actor_model) ||
            messiah_world_actors_create(view.count?view.count:1,16*1024*1024,&actors)) goto done;
    }
    if (argc>=12) {
        animation_index=read_blob(argv[7],&index_size);animation_data=read_blob(argv[8],&animation_size);
        if (!animation_index || !animation_data || messiah_animation_archive_open(&archive,
            animation_index,index_size,animation_data,animation_size)) goto done;
        int rc=messiah_cmp_actions(cmp,cmp_size,NULL,0,&action_count);
        if ((rc && rc!=-2) || action_count>1000000) goto done;
        actions=calloc(action_count?action_count:1,sizeof(*actions));
        if (!actions || messiah_cmp_actions(cmp,cmp_size,actions,action_count,&action_count)) goto done;
    }
    MessiahScnRegistry registry={states,view.count,view.count?0:SIZE_MAX,view.count};
    for (size_t i=0;i<view.count;++i) {
        Scene *s=scenes+i;MessiahScnInitial *state=states+i;
        uint32_t token=0;
        if (messiah_scn_lookup(&registry,(const uint8_t *)state->entry.filename,
            strlen(state->entry.filename),&token) || token!=i+1) {
            fprintf(stderr,"Scene registry self-lookup failed: %s\n",state->entry.filename);goto done;
        }
        s->path=resolve(argv[2],state->entry.filename);
        if (!s->path) {fprintf(stderr,"Missing or ambiguous model: %s\n",state->entry.filename);goto done;}
        if (!state->entry.initial_load && !state->entry.initial_spawn) continue;
        if (prepare(s)) {fprintf(stderr,"Startup geometry invalid: %s\n",s->path);goto done;}
        ++prepared;
        printf("scene=%zu id=%u owner_flags=%u model=%s initial_load=%u initial_spawn=%u meshes=%u textures=%u tree_nodes=%zu enabled=%u loaded=%u\n",
            i,state->entry.id,state->entry.owner_flags,state->entry.filename,
            state->entry.initial_load,state->entry.initial_spawn,s->model.mesh_count,
            s->model.texture_count,s->tree_nodes,state->entry.enabled,state->loaded);
        if (state->entry.initial_spawn) {
            float point[3];int status=messiah_3dx_spawn_point(s->model.data,s->model.size,point);
            if (status<0) {fprintf(stderr,"Invalid spawn metadata: %s\n",s->path);goto done;}
            if (!status) {
                ++spawns;printf("spawn_scene=%zu position=%.9g,%.9g,%.9g\n",i,point[0],point[1],point[2]);
                if (actors) {
                    uint64_t handle;
                    if (messiah_world_actor_spawn(actors,cmp,cmp_size,actor_id,actor_model,0,
                        (uint32_t)i+1,(uint32_t)spawns-1,point,4*1024*1024,&handle)) goto done;
                    MessiahWorldActor *a=messiah_world_actor_get(actors,handle);
                    if (argc>=12) {
                        const MessiahCmpAction *action=NULL;
                        for (size_t k=0;k<action_count;++k) if (actions[k].id==a->actor.current_action) {action=actions+k;break;}
                        if (!action || messiah_world_actor_prepare_animation(actors,handle,cmp,cmp_size,action,
                            &archive,&random,a->actor.has_ai?a->actor.ai_class:0,4*1024*1024)) goto done;
                        const MessiahActionAnimationGroup *g=a->animations.groups+a->selected_group;
                        printf("prepared_animation actor=%" PRIu64 " action=%u group=%zu parts=%zu rows=%u samples=%u scale=%g speed=%u\n",
                            handle,a->actor.current_action,a->selected_group,g->part_count,g->sequence.track_count,
                            g->sequence.sample_count,a->animation_scale,g->speed);
                        if (pose_snapshot(actors,handle)) goto done;
                        if (argc==13 && ground_snapshot(actors,handle,s,state->entry.owner_flags,!strcmp(argv[12],"--motion-probe"))) goto done;
                    }
                    printf("prepared_actor=%" PRIu64 " id=%d scene=%u serial=%u ai=%u locals=%zu position=%.9g,%.9g,%.9g\n",
                        handle,actor_id,a->scene,a->serial,a->ai.valid,a->actor.variables.count,
                        a->position.positions[0][0],a->position.positions[0][1],a->position.positions[0][2]);
                }
            }
            else printf("spawn_scene=%zu position=absent\n",i);
        }
    }
    printf("PASS resource preflight: scenes=%u resolved=%u prepared=%zu spawn_points=%zu\n",
        view.count,view.count,prepared,spawns);
    printf("Owned prepared actors=%zu. Resources retained together until exit; scene postprocessing, actor activation and scheduler remain pending.\n",messiah_world_actor_count(actors));
    result=0;
done:
    messiah_world_actors_destroy(actors);messiah_model_destroy(actor_model);
    free(actions);free(animation_index);free(animation_data);
    free(cmp);free(dcr);free(cache);
    if (scenes) for (size_t i=0;i<view.count;++i) {
        free(scenes[i].textures);free(scenes[i].meshes);free(scenes[i].bytes);free(scenes[i].path);
    }
    free(states);free(scenes);free(data);return result;
}
