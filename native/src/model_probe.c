/* Host model/instance/pose/position skinning check; no rendering. */
#include "messiah_dcr_model.h"
#include "messiah_pik.h"
#include "messiah_particle.h"
#include "messiah_model_loader.h"
#include "messiah_world_actor.h"
#include <dirent.h>
#include <strings.h>
#include "messiah_model_instance.h"
#include "messiah_pose.h"
#include "messiah_skin.h"
#include "messiah_topology.h"
#include "messiah_model_mesh.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void *read_blob(const char *path,size_t *size) {
    FILE *f=fopen(path,"rb");if (!f) return NULL;
    if (fseek(f,0,SEEK_END)) {fclose(f);return NULL;}
    long length=ftell(f);
    if (length<=0 || length>256*1024*1024) {fclose(f);return NULL;}
    rewind(f);void *bytes=malloc((size_t)length);
    if (!bytes || fread(bytes,1,(size_t)length,f)!=(size_t)length) {free(bytes);fclose(f);return NULL;}
    fclose(f);*size=(size_t)length;return bytes;
}
typedef struct { const uint8_t *cmp;const char *root; } FileProvider;
static char *resource_file(const char *root,const char *relative) {
    char *path=malloc(strlen(root)+1);if (!path) return NULL;
    strcpy(path,root);
    while (*relative) {
        const char *end=strchr(relative,'/');size_t len=end?(size_t)(end-relative):strlen(relative);
        if (!len || (len==1 && relative[0]=='.') || (len==2 && !memcmp(relative,"..",2))) {free(path);return NULL;}
        DIR *dir=opendir(path);if (!dir) {free(path);return NULL;}
        struct dirent *entry;char *next=NULL;int ambiguous=0;
        while ((entry=readdir(dir))) if (strlen(entry->d_name)==len && !strncasecmp(entry->d_name,relative,len)) {
            if (next) {ambiguous=1;break;}
            size_t size=strlen(path)+len+2;next=malloc(size);
            if (!next) break;
            snprintf(next,size,"%s/%s",path,entry->d_name);
        }
        closedir(dir);free(path);
        if (!next || ambiguous) {free(next);return NULL;}
        path=next;if (!end) break;relative=end+1;
    }
    return path;
}
static int model_read(void *context,const MessiahHeaderModelSpec *spec,unsigned kind,
    const uint8_t **bytes,size_t *size) {
    FileProvider *provider=context;
    char *relative=malloc(spec->model_path.length+8);if (!relative) return -1;
    memcpy(relative,provider->cmp+spec->model_path.offset,spec->model_path.length);
    relative[spec->model_path.length]=0;
    for (size_t i=0;i<spec->model_path.length;++i) if (relative[i]=='\\') relative[i]='/';
    if (kind) {
        char *extension=strrchr(relative,'.'),*slash=strrchr(relative,'/');
        if (!extension || (slash && extension<slash)) {free(relative);return -1;}
        strcpy(extension,".000max");
    }
    char *path=resource_file(provider->root,relative);free(relative);
    if (!path) return -1;
    void *blob=read_blob(path,size);
    fprintf(stderr,"resource header=%u kind=%s file=%s bytes=%zu\n",spec->header_id,kind?"cache":"DCR",path,blob?*size:0);
    free(path);if (!blob) return -1;*bytes=blob;return 0;
}
static void model_release(void *context,const uint8_t *bytes) { (void)context;free((void *)bytes); }
static int check_joins(const MessiahModelView *model) {
    size_t pairs=0,total=0;
    for (size_t g=1;g<model->spans.group_count;++g) {
        const MessiahDcrGroup *a=model->groups+g-1,*b=model->groups+g;
        if (a->part!=b->part || a->part_flags || b->part_flags) continue;
        size_t as=(a->record_count+1)*10,bs=(b->record_count+1)*10;
        if (as>model->geometry_size-a->records_offset || bs>model->geometry_size-b->records_offset) return -1;
        uint8_t *ar=malloc(as),*br=malloc(bs);size_t cap=a->record_count+b->record_count+2;
        MessiahPackedTriangle *tri=malloc(cap*sizeof *tri);
        if (!ar || !br || !tri) {free(ar);free(br);free(tri);return -1;}
        memcpy(ar,model->geometry+a->records_offset,as);memcpy(br,model->geometry+b->records_offset,bs);
        /* Full-detail selection; preserve actual following bytes for lookahead. */
        for (size_t i=0;i<a->record_count;++i) ar[i*10+9]|=1;
        for (size_t i=0;i<b->record_count;++i) br[i*10+9]|=1;
        size_t written=0;int rc=messiah_topology_join(ar,as,a->record_count,br,bs,b->record_count,
            (uint32_t)b->part,cap*sizeof *tri,tri,cap,&written);
        if (!rc) for (size_t t=0;t<written;++t) for (unsigned j=0;j<3;++j)
            if (tri[t].index[j]>=cap) rc=-1;
        free(ar);free(br);free(tri);
        if (rc) {fprintf(stderr,"topology join failed at group %zu\n",g);return -1;}
        ++pairs;total+=written;
    }
    printf("prepared row joins: pairs=%zu triangles=%zu (full detail, actual lookahead; row-join-only check; no draw)\n",pairs,total);
    return 0;
}
static int check_poses(const MessiahModel *owned_model,const char *idx_path,
                       const char *data_path,const char *prefix) {
    const MessiahModelView *model=messiah_model_get(owned_model);
    size_t is=0,ds=0;void *ib=read_blob(idx_path,&is),*db=read_blob(data_path,&ds);
    MessiahAnimationArchive archive;int result=1;
    float *poses=NULL;
    if (messiah_animation_archive_open(&archive,ib,is,db,ds) || !model->node_count) goto done;
    size_t floats=model->node_count*12;
    poses=malloc(floats*sizeof *poses);if (!poses) goto done;
    size_t matched=0,evaluated=0,frames=0,single_row=0,skin_points=0,meshes=0,mesh_points=0,mesh_triangles=0,seam_points=0;uint64_t hash=UINT64_C(14695981039346656037);
    size_t prefix_length=strlen(prefix);
    if (!prefix_length || prefix_length>=120) goto done;
    for (size_t offset=0;offset<is;offset+=128) {
        const char *name=(const char *)ib+offset;
        if (strncmp(name,prefix,prefix_length)) continue;
        ++matched;MessiahAnimation animation;MessiahAnimationSequence sequence;
        if (messiah_animation_find(&archive,name,&animation) ||
            messiah_animation_sequence_open(&sequence,&animation,1) ||
            sequence.sample_count!=model->node_count) goto done;
        if (sequence.track_count<2) {++single_row;continue;}
        MessiahPoseState state={0};state.flags=1;
        state.world[0]=state.world[4]=state.world[8]=1;
        /* Runtime flags0, scale1 and identity world are explicit probe inputs.
         * Evaluate both integer and fractional times including clamped end. */
        for (uint32_t frame=0;frame<=(uint32_t)sequence.field0;++frame) {
            for (unsigned half=0;half<2;++half) {
                state.packed_frame=(frame<<16)|(half?0x8000:0);
                if (messiah_pose_evaluate(model->geometry+model->node_offset,
                    model->geometry_size-model->node_offset,model->node_count,
                    &sequence,0,1,NULL,0,1,NULL,1024*1024,&state,poses,floats,NULL,0)) {
                    fprintf(stderr,"pose failed at archive entry %zu frame %u/%u\n",offset/128,frame,half);goto done;
                }
                const unsigned char *bytes=(const unsigned char *)poses;
                for (size_t j=0;j<floats*sizeof *poses;++j) hash=(hash^bytes[j])*UINT64_C(1099511628211);
                if (!frame && !half) for (size_t g=0;g<model->spans.group_count;++g) {
                    const MessiahDcrGroup *group=model->groups+g;
                    for (size_t r=0;r<group->record_count;++r) {
                        size_t at=group->records_offset+r*10;MessiahSkinPoint point;
                        if (messiah_skin_record(model->geometry+at,model->geometry_size-at,
                            model->vertices,model->spans.vertex_count,poses,model->node_count,1,&point)) {
                            fprintf(stderr,"weighted skin failed entry %zu group %zu record %zu\n",offset/128,g,r);goto done;
                        }
                        ++skin_points;
                    }
                }
                if (!frame && !half) {
                    MessiahModelMesh *mesh=NULL;
                    if (messiah_model_mesh_create(owned_model,poses,model->node_count,1,16*1024*1024,&mesh)) goto done;
                    for (size_t t=0;t<mesh->triangle_count;++t) {
                        if (mesh->triangles[t].part>=model->part_count) {messiah_model_mesh_destroy(mesh);goto done;}
                        for (unsigned j=0;j<3;++j) if (mesh->triangles[t].index[j]>=mesh->point_count) {
                            messiah_model_mesh_destroy(mesh);goto done;
                        }
                    }
                    if (!meshes) for (size_t part=0;part<model->part_count;++part) {
                        const uint8_t *d=model->geometry;size_t at=0;
                        for (unsigned k=0;k<4;++k) at|=(size_t)d[40+part*4+k]<<(k*8);
                        size_t shared=0;for (unsigned k=0;k<4;++k) shared|=(size_t)d[at+28+k]<<(k*8);
                        if (!shared) continue;
                        size_t count=d[shared+2]|(size_t)d[shared+3]<<8;
                        for (size_t entry=0;entry<count;++entry) {
                            MessiahModelSeamReference ref;MessiahSkinPoint point;
                            if (messiah_model_seam_reference(owned_model,part,entry,-1,&ref) ||
                                messiah_skin_record(d+ref.record_offset,model->geometry_size-ref.record_offset,
                                    model->vertices,model->spans.vertex_count,poses,model->node_count,1,&point)) {
                                fprintf(stderr,"seam reference failed part %zu entry %zu\n",part,entry);
                                messiah_model_mesh_destroy(mesh);goto done;
                            }
                            ++seam_points;
                        }
                    }
                    ++meshes;mesh_points=mesh->point_count;mesh_triangles=mesh->triangle_count;
                    messiah_model_mesh_destroy(mesh);
                }
                ++frames;
            }
        }
        ++evaluated;
    }
    printf("pose corpus: matched=%zu evaluated=%zu single-row-unsupported=%zu frames=%zu matrix-hash=%016llx (runtime flags0, scale1; no draw)\n",
        matched,evaluated,single_row,frames,(unsigned long long)hash);
    printf("weighted skin corpus: points=%zu (first pose per animation; no normals/topology/draw)\n",skin_points);
    printf("assembled meshes: count=%zu points=%zu triangles=%zu per mesh (material parts retained; full-selected seams included; draw separate)\n",meshes,mesh_points,mesh_triangles);
    printf("seam references: resolved and skinned=%zu (mesh seam emission checked separately)\n",seam_points);
    result=(!matched || !evaluated);
done:
    free(poses);free(ib);free(db);return result;
}
typedef struct { MessiahWorldActors *world;uint64_t handle;const int32_t *view; } ChildQuery;
static int child_query(void *context,int16_t id,int32_t mask,int32_t *value) {
    ChildQuery *q=context;
    if (id==63 && q->view) return messiah_world_actor_view_query(q->world,q->handle,*q->view,value);
    fprintf(stderr,"HALO missing query=%d mask=%d\n",id,mask);return -1;
}
static int child_print(void *context,const MessiahScriptPrint *output) {
    (void)context;
    if (fwrite(output->text,1,output->length,stderr)!=output->length) return -1;
    if (output->has_value) return fprintf(stderr,"%6.2f\n",output->value)<0?-1:0;
    return fputc('\n',stderr)==EOF?-1:0;
}
static int check_child_script(MessiahWorldActors *world,uint64_t handle,const uint8_t *cmp,size_t size,uint32_t counter,uint32_t state,const int32_t *view,const uint8_t *override,const uint32_t *random_words) {
    MessiahWorldActor *actor=messiah_world_actor_get(world,handle);
    MessiahCmpProgram program={0};MessiahCmpStats stats;MessiahActorVariables globals={0};int rc=-1;
    if (!actor || messiah_cmp_scan(cmp,size,&stats,NULL,NULL) || !stats.programs) goto done;
    int status=messiah_cmp_load_program(cmp,size,actor->actor.definition.program_ordinal,&program);
    if (status && status!=-2) goto done;
    program.command_capacity=program.command_count;program.operation_capacity=program.operation_count;
    program.records=calloc(program.command_count?program.command_count:1,32);
    program.links=calloc(program.command_count?program.command_count:1,sizeof *program.links);
    program.commands=calloc(program.command_count?program.command_count:1,sizeof *program.commands);
    program.operations=calloc(program.operation_count?program.operation_count:1,sizeof *program.operations);
    if (!program.records || !program.links || !program.commands || !program.operations ||
        messiah_cmp_load_program(cmp,size,actor->actor.definition.program_ordinal,&program)) goto done;
    status=messiah_global_variables_from_cmp(cmp,size,stats.programs-1,&globals);
    if (status && status!=-2) goto done;
    globals.capacity=globals.size;globals.data=malloc(globals.size?globals.size:1);
    if (!globals.data || messiah_global_variables_from_cmp(cmp,size,stats.programs-1,&globals) ||
        messiah_world_counter_set(world,counter)) goto done;
    actor->actor.state=state;
    printf("explicit HALO snapshot counter=%u state=0x%08x (no inferred transition)\n",counter,state);
    if (override && messiah_world_camera_override_set(world,*override)) goto done;
    if (override) printf("explicit camera-override snapshot=%u\n",*override);
    if (random_words && messiah_world_random_set(world,random_words)) goto done;
    if (random_words) printf("explicit script RNG=%u,%u,%u\n",random_words[0],random_words[1],random_words[2]);
    ChildQuery context={world,handle,view};
    if (view) printf("explicit view-mode snapshot=%d\n",*view);
    MessiahScriptCalls calls={.context=&context,.max_call_depth=1,.print=child_print,.query=child_query};
    for (unsigned i=0;i<2;++i) {
        size_t budget=10000;MessiahScalarRun report={0};
        status=messiah_world_actor_run_script(world,handle,cmp,size,&program,&globals,&calls,&budget,&report);
        printf("HALO world script invocation=%u status=%d operations=%zu conditions=%zu failure=%d command=%zu operation=%zu\n",
            i+1,status,report.operations,report.conditions,report.failure,report.fault_command,report.fault_operation);
        if (status) {
            if (report.failure==2 && report.fault_operation<program.operation_count) {
                size_t offset=program.operations[report.fault_operation].offset;
                const uint8_t *op=cmp+offset;
                fprintf(stderr,"HALO fault offset=%zu type=%u flags=%u sub=%u\n",offset,op[0],op[1],op[10]|(unsigned)op[11]<<8);
            }
            goto done;
        }
    }
    rc=0;
done:
    free(globals.data);free(program.records);free(program.links);free(program.commands);free(program.operations);return rc;
}
typedef struct { const char *root;unsigned calls; } ParticleFileLoader;
static int load_particle_image(void *context,const uint8_t *cmp,size_t size,
    const MessiahParticleImageSpec *spec,MessiahPikImage **out) {
    ParticleFileLoader *loader=context;++loader->calls;(void)size;
    size_t image_size=0,palette_size=0;uint8_t *bytes=NULL,*palette=NULL;
    char *relative=NULL,*path=NULL,*palette_path=NULL;int result=-1;
    const uint8_t *name=cmp+spec->image_path.offset;
    size_t length=spec->image_path.length;relative=malloc(length+1);if (!relative) goto done;
    for (size_t i=0;i<length;++i) relative[i]=name[i]=='\\'?'/':(char)name[i];
    relative[length]=0;path=resource_file(loader->root,relative);
    palette_path=resource_file(loader->root,"pc/fx/palette/Explo.PAL");
    if (!path || !palette_path) goto done;
    bytes=read_blob(path,&image_size);palette=read_blob(palette_path,&palette_size);
    if (messiah_pik_image_create(bytes,image_size,palette,palette_size,16*1024*1024,out)) goto done;
    free(bytes);bytes=NULL;free(palette);palette=NULL; /* Prove resource owns its data. */
    result=0;
done:
    free(bytes);free(palette);free(relative);free(path);free(palette_path);return result;
}
static int check_particle_image(const char *cmp_path,const char *root,size_t template_index) {
    size_t size=0;uint8_t *cmp=read_blob(cmp_path,&size);int result=1;
    ParticleFileLoader loader={root,0};MessiahParticleImageCache *cache=NULL;
    MessiahParticleImageSpec spec;MessiahPikImage *image=NULL,*again=NULL;
    if (!cmp || messiah_particle_image_cache_create(cmp,size,1,load_particle_image,&loader,&cache) ||
        messiah_particle_image_cache_get(cache,template_index,&spec,&image) ||
        messiah_particle_image_cache_get(cache,template_index,&spec,&again) || image!=again || loader.calls!=1) goto done;
    MessiahPikFrameView view;
    if (messiah_pik_image_frame(image,0,&view)) goto done;
    uint32_t frames=view.info.frames,width=view.info.width,height=view.info.height;size_t total=0;
    for (uint32_t i=0;i<frames;++i) {
        if (messiah_pik_image_frame(image,i,&view)) goto done;
        total+=view.bytes;
    }
    printf("particle image template=%zu header=%u frames=%u size=%ux%u RGB_bytes=%zu loads=%u cache_hit=yes (CPU resource, no instance/GPU)\n",
        template_index,spec.header_id,frames,width,height,total,loader.calls);result=0;
done:
    messiah_particle_image_cache_destroy(cache);free(cmp);return result;
}
int main(int argc,char **argv) {
    if (argc==5 && !strcmp(argv[1],"--particle")) {
        char *end;unsigned long index=strtoul(argv[3],&end,0);
        if (!*argv[3] || *end || index>UINT32_MAX) return 2;
        return check_particle_image(argv[2],argv[4],(size_t)index);
    }

    if ((argc==4 || argc==6 || argc==7 || argc==8 || argc==11) && !strcmp(argv[1],"--spawn-pair")) {
        uint32_t snapshots[2]={0,0};
        int32_t view_mode=0;
        uint8_t camera_override=0;
        uint32_t random_words[3]={0};
        if (argc==11) for (unsigned i=0;i<3;++i) {
            char *end;unsigned long long value=strtoull(argv[8+i],&end,0);
            if (!*argv[8+i] || argv[8+i][0]=='-' || *end || value>UINT32_MAX) return 2;
            random_words[i]=(uint32_t)value;
        }
        if (argc>=8) {
            char *end;unsigned long value=strtoul(argv[7],&end,0);
            if (!*argv[7] || *end || value>255) return 2;
            camera_override=(uint8_t)value;
        }
        if (argc>=7) {
            char *end;long long value=strtoll(argv[6],&end,0);
            if (!*argv[6] || *end || value<INT32_MIN || value>INT32_MAX) return 2;
            view_mode=(int32_t)value;
        }
        if (argc>=6) for (unsigned i=0;i<2;++i) {
            char *end;unsigned long long value=strtoull(argv[4+i],&end,0);
            if (!*argv[4+i] || argv[4+i][0]=='-' || *end || value>UINT32_MAX) return 2;
            snapshots[i]=(uint32_t)value;
        }
        size_t size=0;uint8_t *cmp=read_blob(argv[2],&size);
        FileProvider provider={cmp,argv[3]};MessiahWorldActors *world=NULL;
        uint8_t *index_bytes=NULL,*animation_bytes=NULL;MessiahCmpAction *actions=NULL;
        char *index_path=NULL,*animation_path=NULL;

        uint64_t bob=0,halo=0;float point[3]={0,0,0};int rc=1;
        if (messiah_world_actors_create(2,1024*1024,&world)) goto pair_done;
        if (messiah_world_actor_load(world,cmp,size,1439,0,1,1,point,0,NULL,NULL,
            8,0x40,64*1024*1024,16*1024*1024,model_read,model_release,&provider,&bob)) goto pair_done;
        if (messiah_world_actor_load(world,cmp,size,1442,0,1,2,point,bob,NULL,NULL,
            8,0x40,64*1024*1024,16*1024*1024,model_read,model_release,&provider,&halo)) goto pair_done;
        MessiahWorldActor *child=messiah_world_actor_get(world,halo);
        if (!child || child->animation_source!=bob) goto pair_done;
        printf("owned world actors=%zu Bob=%llu HALO=%llu HALO_source=%llu action=%u\n",
            messiah_world_actor_count(world),(unsigned long long)bob,(unsigned long long)halo,
            (unsigned long long)child->animation_source,child->actor.current_action);
        size_t index_size=0,animation_size=0,action_count=0;
        index_path=resource_file(argv[3],"pc/anim.idx");
        animation_path=resource_file(argv[3],"pc/anim.dta");
        if (!index_path || !animation_path) goto pair_done;
        index_bytes=read_blob(index_path,&index_size);animation_bytes=read_blob(animation_path,&animation_size);
        MessiahAnimationArchive archive;
        if (messiah_animation_archive_open(&archive,index_bytes,index_size,animation_bytes,animation_size)) goto pair_done;
        if (messiah_cmp_actions(cmp,size,NULL,0,&action_count)!=-2 || !action_count) goto pair_done;
        actions=calloc(action_count,sizeof *actions);if (!actions) goto pair_done;
        if (messiah_cmp_actions(cmp,size,actions,action_count,&action_count)) goto pair_done;
        MessiahAnimationRandom random={{1,2,3}};
        uint64_t handles[2]={bob,halo};
        for (unsigned i=0;i<2;++i) {
            MessiahWorldActor *actor=messiah_world_actor_get(world,handles[i]);
            const MessiahCmpAction *action=NULL;
            for (size_t j=0;j<action_count;++j) if (actions[j].id==actor->actor.current_action) {action=actions+j;break;}
            MessiahAnimationRandom before=random;
            if (!action || messiah_world_actor_prepare_animation(world,handles[i],cmp,size,action,
                &archive,&random,actor->actor.has_ai?actor->actor.ai_class:0,4*1024*1024)) goto pair_done;
            if (i && (actor->playback.group || actor->animations.group_count || memcmp(&before,&random,sizeof before))) goto pair_done;
            printf("initial action bound actor=%d action=%u groups=%zu nodes=%zu\n",actor->actor.definition.actor_id,
                actor->actor.current_action,actor->animations.group_count,
                messiah_model_get(messiah_model_instance_get(actor->model_instance)->model)->node_count);
        }
        for (unsigned i=0;i<4;++i) {
            if (messiah_world_actor_update_pose(world,bob,16*1024*1024)) goto pair_done;
            int32_t parent_frame,child_frame;
            if (messiah_world_actor_frame_query(world,bob,&parent_frame) ||
                messiah_world_actor_frame_query(world,halo,&child_frame) || parent_frame!=child_frame) goto pair_done;
            printf("pose sample=%u Bob_frame=%d HALO_linked_frame=%d\n",i+1,parent_frame,child_frame);
        }
        if (check_child_script(world,halo,cmp,size,snapshots[0],snapshots[1],argc>=7?&view_mode:NULL,argc>=8?&camera_override:NULL,argc==11?random_words:NULL)) goto pair_done;
        /* Source is an independently owned resource: deleting child must not
         * invalidate Bob's model, nor leave the child's model allocated. */
        if (messiah_world_actor_remove(world,halo)) goto pair_done;
        MessiahWorldActor *parent=messiah_world_actor_get(world,bob);
        const MessiahModelInstanceView *instance=parent?messiah_model_instance_get(parent->model_instance):NULL;
        const MessiahModelView *model=instance?messiah_model_get(instance->model):NULL;
        if (!model || model->node_count!=25 || messiah_world_actor_count(world)!=1) goto pair_done;
        printf("child removal passed; Bob model nodes=%zu. Explicit origin/scene and four Bob pose stages; no activation, physics, child update or scheduler.\n",model->node_count);
        rc=0;
    pair_done:
        messiah_world_actors_destroy(world);free(actions);free(index_bytes);free(animation_bytes);
        free(index_path);free(animation_path);free(cmp);return rc;
    }

    if (argc==5 && !strcmp(argv[1],"--actor")) {
        char *end;long id=strtol(argv[3],&end,10);
        if (!*argv[3] || *end || id<INT16_MIN || id>INT16_MAX) return 2;
        size_t size=0;uint8_t *cmp=read_blob(argv[2],&size);MessiahModel *model=NULL;
        FileProvider provider={cmp,argv[4]};
        int rc=messiah_actor_model_load(cmp,size,(int32_t)id,8,0x40,64*1024*1024,
            model_read,model_release,&provider,&model);
        free(cmp);
        if (rc) {fprintf(stderr,"actor model load failed: %d\n",rc);return 1;}
        const MessiahModelView *view=messiah_model_get(model);
        printf("actor=%ld owned model parts=%zu nodes=%zu groups=%zu vertices=%zu textures=%zu material_flags=0x%x\n",
            id,view->part_count,view->node_count,view->spans.group_count,view->spans.vertex_count,
            view->texture_count,view->material_flags);
        messiah_model_destroy(model);return 0;
    }

    if (argc==4 && !strcmp(argv[1],"--resources")) {
        char *end;long id=strtol(argv[3],&end,10);
        if (!*argv[3] || *end || id<INT16_MIN || id>INT16_MAX) return 2;
        size_t size=0,count=0;uint8_t *cmp=read_blob(argv[2],&size);
        int rc=messiah_actor_model_chain(cmp,size,(int32_t)id,NULL,0,&count);
        if (rc!=-2 || count>65536) {free(cmp);return 1;}
        MessiahHeaderModelSpec *chain=calloc(count,sizeof *chain);
        if (!chain) {free(cmp);return 1;}
        rc=messiah_actor_model_chain(cmp,size,(int32_t)id,chain,count,&count);
        if (!rc) for (size_t i=0;i<count;++i)
            printf("resource[%zu] header=%u shared=%d scale=%g flags=0x%x path=%.*s\n",
                i,chain[i].header_id,chain[i].shared_material_header,chain[i].resource_scale,
                chain[i].material_flags,(int)chain[i].model_path.length,cmp+chain[i].model_path.offset);
        free(chain);free(cmp);return rc?1:0;
    }

    int shared=argc==5 && !strcmp(argv[1],"--shared");
    if (!shared && argc!=3 && argc!=6) {fprintf(stderr,"usage: %s MODEL.dcr MATERIAL.000max [anim.idx anim.dta NAME_PREFIX] or --shared CHILD.dcr SOURCE.dcr SOURCE.000max or --resources Messiah.cmp ACTOR_ID or --particle Messiah.cmp TEMPLATE_INDEX INSTALL_ROOT or --actor Messiah.cmp ACTOR_ID INSTALL_ROOT or --spawn-pair Messiah.cmp INSTALL_ROOT [COUNTER STATE [VIEW_MODE [CAMERA_OVERRIDE_BYTE [RNG0 RNG1 RNG2]]]]\n",argv[0]);return 2;}
    size_t model_size=0,cache_size=0;
    void *model_bytes=read_blob(argv[shared?2:1],&model_size),*cache=read_blob(argv[shared?4:2],&cache_size);
    MessiahModel *model=NULL;int status;
    if (shared) {
        size_t source_size=0;void *source_bytes=read_blob(argv[3],&source_size);MessiahModel *source=NULL;
        status=messiah_model_create_cached(source_bytes,source_size,cache,cache_size,1,8,0x40,0,1000000,&source);
        if (!status) status=messiah_model_create_shared(model_bytes,model_size,source,1,0x40,1000000,&model);
        messiah_model_destroy(source);free(source_bytes);
    } else status=messiah_model_create_cached(model_bytes,model_size,cache,cache_size,1,8,0x40,0,1000000,&model);
    if (model_bytes) memset(model_bytes,0xa5,model_size);
    if (cache) memset(cache,0x5a,cache_size);
    free(model_bytes);free(cache);
    if (status) {fprintf(stderr,"model resource failed: %d\n",status);return 1;}
    const MessiahModelView *v=messiah_model_get(model);
    uint64_t checksum=UINT64_C(14695981039346656037);
    for (size_t i=0;i<v->geometry_size;++i) checksum=(checksum^v->geometry[i])*UINT64_C(1099511628211);
    for (size_t i=0;i<v->cache_size;++i) checksum=(checksum^v->cache[i])*UINT64_C(1099511628211);
    printf("owned model: parts=%zu nodes=%zu groups=%zu records=%zu vertices=%zu textures=%zu checksum=%016llx\n",
        v->part_count,v->node_count,v->spans.group_count,v->spans.record_count,v->spans.vertex_count,v->texture_count,(unsigned long long)checksum);
    MessiahModelInstance *instance=NULL;
    status=messiah_model_instance_create(model,0,0,4*1024*1024,&instance);
    if (status) {fprintf(stderr,"instance resource failed: %d\n",status);messiah_model_destroy(model);return 1;}
    MessiahModelInstanceView *state=messiah_model_instance_get(instance);
    printf("private instance: records=%zu vectors=%zu indices=%zu (default capacities; no pose or draw)\n",
        state->record_capacity,state->vector_capacity,state->index_capacity);
    if (argc==6) {status=check_poses(model,argv[3],argv[4],argv[5]);
        if (!status) status=check_joins(v);
    }
    messiah_model_instance_destroy(instance);messiah_model_destroy(model);return status;
}
