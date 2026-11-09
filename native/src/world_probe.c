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

/* Integration diagnostic, not original constructor orientation or tick order. */
static int pose_snapshot(const MessiahWorldActor *a,uint64_t handle,
    const MessiahActionAnimationGroup *g) {
    const MessiahModel *resource=messiah_model_instance_get(a->model_instance)->model;
    const MessiahModelView *model=messiah_model_get(resource);
    size_t bytes=model->node_count*12*sizeof(float);
    float *poses=calloc(1,bytes),*previous=calloc(1,bytes);
    int result=-1;unsigned ends=0,changes=0;size_t points=0,triangles=0;
    uint64_t hash=UINT64_C(14695981039346656037);
    if (!poses || !previous) goto done;
    MessiahAnimationClock clock={0,a->actor.state,a->actor.core.flags,0};
    MessiahAnimationPlayback playback={0};playback.group=g;
    MessiahAnimationPoseBinding binding={0};MessiahPoseState pose={0};
    pose.flags=1;memcpy(pose.world,a->orientation,sizeof pose.world);
    float rotation[12];memcpy(rotation,a->action_rotation,sizeof rotation);
    memcpy(pose.world+9,a->position.positions[0],3*sizeof(float));
    for (unsigned step=0;step<120;++step) {
        MessiahAnimationClockEffect effect;
        if (messiah_animation_clock_step(&clock,g,a->action_record,&effect)) goto done;
        if (effect.release_constraint) {
            fprintf(stderr,"Pose diagnostic needs world boundary-effect services\n");goto done;
        }
        if (messiah_pose_end_rotation(effect.rotation_degrees,pose.world,rotation)) goto done;
        ends+=effect.ended;playback.phase=clock.phase;
        if (messiah_animation_pose_bind(&playback,&binding)) goto done;
        pose.packed_frame=binding.packed_frame;pose.second_frame=binding.second_frame;pose.blend=binding.blend;
        if (messiah_pose_evaluate(model->geometry+model->node_offset,model->geometry_size-model->node_offset,
            model->node_count,&binding.first->sequence,binding.first->flags,a->animation_scale,
            NULL,0,1,NULL,1024*1024,&pose,poses,model->node_count*12,NULL,0)) goto done;
        if (step && memcmp(poses,previous,bytes)) ++changes;
        memcpy(previous,poses,bytes);
        for (size_t j=0;j<bytes;++j) hash=(hash^((const uint8_t *)poses)[j])*UINT64_C(1099511628211);
        MessiahModelMesh *mesh=NULL;
        if (messiah_model_mesh_create(resource,poses,model->node_count,1,16*1024*1024,&mesh)) goto done;
        points=mesh->point_count;triangles=mesh->triangle_count;messiah_model_mesh_destroy(mesh);
    }
    printf("pose_snapshot actor=%" PRIu64 " steps=120 phase=%u ends=%u changed=%u nodes=%zu points=%zu triangles=%zu hash=%016" PRIx64 "; identity orientation, no movement/scheduler\n",
        handle,clock.phase,ends,changes,model->node_count,points,triangles,hash);
    result=0;
done:
    free(previous);free(poses);return result;
}

int main(int argc,char **argv) {
    if (argc!=3 && argc!=7 && argc!=12) {fprintf(stderr,"Usage: %s level.scn 3dx-directory [Messiah.cmp ACTOR_ID model.dcr cache.000max [anim.idx anim.dta seed0 seed1 seed2]]\n",argv[0]);return 2;}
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
    if (argc==12) for (unsigned i=0;i<3;++i) {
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
    if (argc==12) {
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
                    if (argc==12) {
                        const MessiahCmpAction *action=NULL;
                        for (size_t k=0;k<action_count;++k) if (actions[k].id==a->actor.current_action) {action=actions+k;break;}
                        if (!action || messiah_world_actor_prepare_animation(actors,handle,cmp,cmp_size,action,
                            &archive,&random,a->actor.has_ai?a->actor.ai_class:0,4*1024*1024)) goto done;
                        const MessiahActionAnimationGroup *g=a->animations.groups+a->selected_group;
                        printf("prepared_animation actor=%" PRIu64 " action=%u group=%zu parts=%zu rows=%u samples=%u scale=%g speed=%u\n",
                            handle,a->actor.current_action,a->selected_group,g->part_count,g->sequence.track_count,
                            g->sequence.sample_count,a->animation_scale,g->speed);
                        if (pose_snapshot(a,handle,g)) goto done;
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
