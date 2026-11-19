#include "messiah_trigger_scene.h"
#include "messiah_pose.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
static uint16_t u16(const uint8_t *p) {return (uint16_t)(p[0]|(unsigned)p[1]<<8);}
static int16_t s16(const uint8_t *p) {unsigned n=u16(p);return n<32768?(int16_t)n:(int16_t)((int)n-65536);}
static float f32(const uint8_t *p) {
    uint32_t bits=(uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
    float value;memcpy(&value,&bits,4);return value;
}
void messiah_trigger_scene_destroy(MessiahTriggerScene *s) {
    if (!s) return;
    free(s->nodes);free(s->contacts);free(s->records);free(s->links);
    free(s->clocks);free(s->animations);free(s->resources);free(s->animation_present);free(s->cameras);free(s);
}
static int charge(size_t *bytes,size_t count,size_t size,size_t limit) {
    if (*bytes>limit || (size && count>(limit-*bytes)/size)) return -2;
    *bytes+=count*size;return 0;
}
int messiah_trigger_scene_create(const Messiah3dx *view,size_t budget,size_t limit,MessiahTriggerScene **out) {
    if (!view || !out || !view->data || view->size<128 || view->mesh_count!=u16(view->data+2) ||
        (view->mesh_count && !view->meshes)) return -1;
    size_t n=u16(view->data+20),m=view->mesh_count,c=u16(view->data+26),bytes=sizeof(MessiahTriggerScene);
    if (bytes>limit || charge(&bytes,n,sizeof(MessiahTriggerNode),limit) ||
        charge(&bytes,n,sizeof(MessiahTriggerContact),limit) || charge(&bytes,n,sizeof(Messiah3dxTrigger),limit) ||
        charge(&bytes,n,sizeof(MessiahTriggerAnimationLink),limit) || charge(&bytes,m,sizeof(MessiahTriggerAnimation),limit) ||
        charge(&bytes,m,sizeof(Messiah3dxObjectAnimation),limit) || charge(&bytes,m,sizeof(struct MessiahObjectClock),limit) || charge(&bytes,m,1,limit) ||
        charge(&bytes,c,sizeof(MessiahTriggerCameraPoint),limit)) return -2;
    MessiahTriggerScene *s=calloc(1,sizeof *s);if (!s) return -2;
    s->source=*view;s->count=n;s->mesh_count=m;s->camera_count=c;s->allocated_bytes=bytes;
#define ALLOC(field,count) do { if (count) {s->field=calloc(count,sizeof *s->field);if (!s->field) {messiah_trigger_scene_destroy(s);return -2;}} } while(0)
    ALLOC(nodes,n);ALLOC(contacts,n);ALLOC(records,n);ALLOC(links,n);
    s->process_keyframes=s->process_scroll_uv=1;
    ALLOC(clocks,m);ALLOC(animations,m);ALLOC(resources,m);ALLOC(animation_present,m);ALLOC(cameras,c);
#undef ALLOC
    int status;
    for (size_t i=0;i<m;++i) {
        status=messiah_3dx_object_animation(view,i,budget,s->resources+i);
        if (status==1) continue;
        if (status) goto fail;
        Messiah3dxObjectAnimation *r=s->resources+i;s->animation_present[i]=1;
        const uint8_t *header=view->data+r->record_offset;
        memcpy(&s->clocks[i].phase,header+0x1c,4);
        s->clocks[i].known=1;s->clocks[i].flags=header[3];
        s->animations[i]=(MessiahTriggerAnimation){r->state,r->mode,r->frame};
    }
    for (size_t i=0;i<n;++i) {
        status=messiah_3dx_trigger(view,i,budget,s->records+i);if (status) goto fail;
        Messiah3dxTrigger *r=s->records+i;Messiah3dxTriggerGeometry geometry;
        status=messiah_3dx_trigger_geometry(view,i,budget,&geometry);if (status) goto fail;
        const uint8_t *p=view->data+r->record_offset;
        s->nodes[i]=(MessiahTriggerNode){r->next,u16(p+40),r->flags,s16(p+48),u16(p+50)};
        MessiahTriggerContact *contact=s->contacts+i;contact->flags=r->flags;contact->state=u16(p+40);
        memcpy(contact->position,geometry.position,sizeof contact->position);contact->radius=geometry.radius;
        memcpy(contact->planes,geometry.planes,sizeof contact->planes);contact->has_planes=geometry.kind==2;
        contact->has_message=r->payload_size!=0;
        for (unsigned j=0;j<3;++j) contact->direction[j]=f32(p+24+j*4);
        s->links[i].has_mesh=r->mesh!=SIZE_MAX;
        s->links[i].animation=r->mesh!=SIZE_MAX && s->animation_present[r->mesh]?r->mesh:SIZE_MAX;
        /* linked_animation_active is a live animation read, not cached here. */
    }
    status=messiah_3dx_camera_points(view,s->cameras,c,&s->camera_count,budget);if (status) goto fail;
    *out=s;return 0;
fail:
    messiah_trigger_scene_destroy(s);return status;
}
/* 481b90..481ca0. Rotation and position are local to the optional
 * animated parent. The caller supplies its current world transform. */
/* Original 44d0b0 writes the selected track and its consecutive flag-2 links. */
int messiah_trigger_scene_segment(MessiahTriggerScene *s,size_t trigger,uint8_t first,uint8_t last) {
    if (!s || trigger>=s->count) return -1;
    for (size_t index=trigger,visited=0;index!=SIZE_MAX;index=s->nodes[index].next) {
        if (index>=s->count || visited++>=s->count) return -1;
        if (index!=trigger && !(s->nodes[index].flags&2)) break;
        size_t mesh=s->links[index].animation;
        if (mesh==SIZE_MAX) {
            if (index==trigger) return 0;
            continue;
        }
        if (mesh>=s->mesh_count) return -1;
        s->resources[mesh].first_segment=first;
        s->resources[mesh].last_segment=last;
    }
    return 0;
}
int messiah_object_pose(const uint8_t left[44],const uint8_t right[44],
    float fraction,const float parent[12],float out[12]) {
    if (!left || !right || !out || !isfinite(fraction) || fraction<0 || fraction>1) return -1;
    float q0[4],q1[4],q[4],matrix[12];
    for (unsigned i=0;i<4;++i) {
        q0[i]=f32(left+24+4*i);q1[i]=f32(right+24+4*i);
    }
    if (messiah_pose_interpolate(q0,q1,fraction,q) || messiah_pose_quaternion(q,matrix)) return -1;
    for (unsigned i=0;i<3;++i) {
        long double a=f32(left+4*i),b=f32(right+4*i);
        matrix[9+i]=(float)((b-a)*fraction+a);
        if (!isfinite(matrix[9+i])) return -1;
    }
    if (parent) return messiah_pose_compose(matrix,parent,out);
    memcpy(out,matrix,sizeof matrix);
    return 0;
}
/* Original 482e2d..482e5f and 4830d3..483113, independent forward tracks.
 * A query reaching linked playback or an unsupported boundary fails explicitly. */
void messiah_trigger_scene_tick_clocks(MessiahTriggerScene *scene) {
    if (!scene || !scene->process_keyframes) return;
    for (size_t i=0;i<scene->mesh_count;++i) {
        struct MessiahObjectClock *clock=scene->clocks+i;
        const MessiahTriggerAnimation *animation=scene->animations+i;
        if (!clock->known || !animation->state) continue;
        const Messiah3dxObjectAnimation *r=scene->resources+i;
        const uint8_t *h=scene->source.data+r->record_offset;
        uint32_t frame=clock->phase>>16;
        if (animation->state!=1 || (int8_t)animation->mode<0 || h[12]!=255 ||
            u16(h+22)!=UINT16_MAX || frame>=r->last_keyframe) {clock->known=0;continue;}
        if (clock->flags&0x40) {clock->flags&=(uint8_t)~0x40;continue;}
        const uint8_t *key=scene->source.data+r->frames_offset+44*frame;
        uint32_t next=clock->phase+(uint32_t)animation->mode*u16(key+12);
        uint32_t segment=next>>16;
        if (segment!=frame) {
            if (segment>=r->last_keyframe || (h[10] && segment>=h[11]) ||
                memcmp(key+44+20,"\xff\xff\xff\xff",4)) {clock->known=0;continue;}
            next&=UINT32_C(0xffff0000);
        }
        clock->phase=next;
    }
}
int messiah_trigger_scene_activate(MessiahTriggerScene *s,size_t head,uint16_t frame,
    uint8_t mode,uint8_t state,size_t budget) {
    return s?messiah_trigger_activate_chain(s->nodes,s->links,s->count,head,s->animations,
        s->mesh_count,frame,mode,state,budget):-1;
}

typedef struct {
    MessiahTriggerScene *scene;MessiahTriggerActor *actor;MessiahTriggerPass *pass;
    MessiahTriggerCameraControls *controls;float *target;size_t budget;
    MessiahTriggerSceneReport *report;const MessiahTriggerObjectBindings *objects;
} TriggerCheck;
static int scene_visit(void *context,size_t index,uint8_t *hit) {
    TriggerCheck *c=context;MessiahTriggerScene *s=c->scene;
    ++c->report->visited;c->report->stopped_index=index;
    MessiahTriggerContact trigger=s->contacts[index];
    trigger.flags=s->nodes[index].flags;trigger.state=s->nodes[index].state;
    size_t animation=s->links[index].animation;
    if (animation!=SIZE_MAX && (animation>=s->mesh_count || !s->animation_present[animation])) return -1;
    trigger.linked_animation_active=animation!=SIZE_MAX && s->animations[animation].state!=0;
    MessiahTriggerActor actor=*c->actor;actor.actor_flags=c->pass->actor_flags;
    uint16_t original_flags=trigger.flags;
    uint8_t use=(trigger.flags&4) && !(trigger.flags&0x21),use_passed=0,use_matched=0;
    if (use) {
        uint8_t inside;
        int status=messiah_trigger_sphere_test(actor.position,actor.body_offset,actor.body_radius,
            trigger.position,trigger.radius,1,&inside);if (status) return status;
        if (inside) {
            if ((trigger.flags&0x2000) || !trigger.linked_animation_active) {
                if (trigger.flags&0x800) actor.actor_flags|=2;
                else if (trigger.flags&0x1000) actor.actor_flags|=4;
                else if (trigger.flags&0x4000) actor.actor_flags|=0x2000;
            }
            if (actor.core_flags&0x4000) {
                for (unsigned j=0;j<3;++j)
                    if (!isfinite(actor.facing[j]) || !isfinite(trigger.direction[j])) return -1;
                long double dot=((long double)actor.facing[1]*trigger.direction[1]+
                    (long double)actor.facing[0]*trigger.direction[0])-
                    (long double)actor.facing[2]*trigger.direction[2];
                use_passed=dot>(long double)(double)0.6;
                const uint8_t *p=s->source.data+s->records[index].record_offset;
                use_matched=use_passed && animation!=SIZE_MAX &&
                    s->resources[animation].animation_id==s16(p+46);
            }
        }
        /* Delegate geometry/mark/message tail with lower-priority bits removed. */
        trigger.flags=(uint16_t)((trigger.flags&~0x5du)|(use_matched?8:0));
    }
    uint8_t activation=(trigger.flags&1) && !(trigger.flags&0x2020);
    /* Non-spawning flag1 has the same contact/188 effects as flag8, before
     * direct and chained animation activation. Keep original priority even
     * when lower-priority interaction/directional/camera bits coexist. */
    if (activation) trigger.flags=(uint16_t)((trigger.flags&~0x55u)|8);
    uint8_t camera=(trigger.flags&0x40) && !(trigger.flags&0x3d);
    if (camera) trigger.flags&=(uint16_t)~0x40;
    int status=messiah_trigger_contact(&actor,&trigger,1,hit);if (status) return status;
    if (use) {
        trigger.flags=(uint16_t)((original_flags&~0x200u)|(trigger.flags&0x200));
        if (use_passed) {
            uint16_t frame=(uint16_t)s->nodes[index].saved_distance;
            if (use_matched) {
                const MessiahTriggerObjectBindings *b=c->objects;size_t mesh=s->records[index].mesh;
                if (!b || !b->queue || !b->objects) return -3;
                if (mesh>=b->count || mesh>=s->mesh_count) return -1;
                status=messiah_object_queue_add(b->queue,b->owner,b->objects[mesh],NULL,0);
                if (status) return status;
            }
            status=messiah_trigger_scene_activate(s,s->nodes[index].next,frame,1,1,c->budget);
            if (status) return status;
            if (use_matched) {
                s->animations[animation].state=1;s->animations[animation].frame=frame;
                actor.core_flags^=0x4000;
            }
        }
    }
    if (activation) {
        trigger.flags=(uint16_t)((original_flags&~0x200u)|(trigger.flags&0x200));
        if (*hit) {
            uint16_t frame=(uint16_t)s->nodes[index].saved_distance;
            /* Chain preflights before writes. Direct and chain writes share
             * state/frame; only the chain changes mode, so this ordering has
             * the original final result even when the animation is shared. */
            status=messiah_trigger_scene_activate(s,s->nodes[index].next,frame,1,1,c->budget);
            if (status) return status;
            const uint8_t *p=s->source.data+s->records[index].record_offset;
            if (animation!=SIZE_MAX && s->resources[animation].animation_id==s16(p+46)) {
                s->animations[animation].state=1;s->animations[animation].frame=frame;
            }
        }
    }
    if (camera) {
        trigger.flags|=0x40;
        if (*hit) {
            MessiahTriggerCameraControls controls=*c->controls;
            controls.scene_camera_count=(uint16_t)s->camera_count;
            const uint8_t *p=s->source.data+s->records[index].record_offset;
            status=messiah_trigger_camera_enter(s->nodes,s->count,index,c->pass,&controls,s16(p+44),s16(p+46));
            if (status==-3) status=messiah_trigger_camera_nearest(s->cameras,s->camera_count,
                s->camera_count?0:SIZE_MAX,actor.position,&controls,c->target,c->budget);
            if (status) return status;
            *c->controls=controls;
        }
    }
    *c->actor=actor;c->pass->actor_flags=actor.actor_flags;
    s->nodes[index].flags=trigger.flags;s->nodes[index].state=trigger.state;
    c->report->hits+=*hit!=0;c->report->stopped_index=SIZE_MAX;return 0;
}
int messiah_trigger_scene_check_objects(MessiahTriggerScene *s,MessiahTriggerActor *actor,
    MessiahTriggerPass *pass,MessiahTriggerCameraControls *controls,float target[3],
    size_t budget,MessiahTriggerSceneReport *report,const MessiahTriggerObjectBindings *objects) {
    if (!s || !actor || !pass || !controls || !target || !report) return -1;
    *report=(MessiahTriggerSceneReport){0,0,SIZE_MAX};
    MessiahTriggerPass next=*pass;next.actor_flags=actor->actor_flags;
    TriggerCheck context={s,actor,&next,controls,target,budget,report,objects};
    int status=messiah_trigger_pass((uint16_t)s->count,s->nodes,s->count,s->count?0:SIZE_MAX,
        &next,scene_visit,&context,budget);
    if (!status || report->visited) {*pass=next;actor->actor_flags=next.actor_flags;}
    return status;
}

int messiah_trigger_scene_check(MessiahTriggerScene *s,MessiahTriggerActor *actor,
    MessiahTriggerPass *pass,MessiahTriggerCameraControls *controls,float target[3],
    size_t budget,MessiahTriggerSceneReport *report) {
    return messiah_trigger_scene_check_objects(s,actor,pass,controls,target,budget,report,NULL);
}
