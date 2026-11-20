#include "messiah_trigger.h"
#include <math.h>
#include <string.h>
int messiah_trigger_box_contains(const float position[3],const float center[3],const float extent[3]) {
    if (!position || !center || !extent) return -1;
    for (unsigned i=0;i<3;++i) {
        double lower=(double)center[i]-extent[i],upper=(double)center[i]+extent[i];
        if (!(position[i]>=lower) || position[i]>upper) return 0;
    }
    return 1;
}
int messiah_trigger_sphere_test(const float position[3],const float offset[3],
    uint16_t radius,const float center[3],float trigger_radius,uint8_t check,uint8_t *inside) {
    if (!position || !offset || !center || !inside) return -1;
    long double delta[3];
    for (unsigned i=0;i<3;++i) {
        if (!isfinite(position[i]) || !isfinite(offset[i]) || !isfinite(center[i])) return -1;
        delta[i]=((long double)position[i]-center[i])+offset[i];
    }
    long double sum=(long double)radius+trigger_radius;
    double radius_squared=(double)(sum*sum);
    double distance_squared=(double)((delta[1]*delta[1]+delta[2]*delta[2])+delta[0]*delta[0]);
    *inside=!check || radius_squared>distance_squared;return 0;
}

static long double plane_distance(const float point[3],const float plane[4]) {
    return (((long double)point[2]*plane[2]+(long double)point[1]*plane[1])+
        (long double)point[0]*plane[0])+plane[3];
}
int messiah_trigger_plane_test(const float position[3],const float previous[3],
    const float planes[5][4],uint8_t *crossed) {
    if (!position || !previous || !planes || !crossed) return -1;
    for (unsigned i=0;i<3;++i)
        if (!isfinite(position[i]) || !isfinite(previous[i])) return -1;
    for (unsigned i=0;i<5;++i) for (unsigned j=0;j<4;++j)
        if (!isfinite(planes[i][j])) return -1;
    uint8_t hit=plane_distance(position,planes[0])<=0 && plane_distance(previous,planes[0])>0;
    for (unsigned i=1;i<5 && hit;++i) hit=plane_distance(position,planes[i])<0;
    *crossed=hit;return 0;
}

int messiah_trigger_pass(uint16_t scene_count,MessiahTriggerNode *nodes,size_t count,
    size_t head,MessiahTriggerPass *state,MessiahTriggerVisit visit,void *context,size_t budget) {
    if (!state) return -1;
    if (!scene_count) return 0;
    if ((count && !nodes) || (state->camera_trigger!=SIZE_MAX && state->camera_trigger>=count)) return -1;
    size_t length=0;
    for (size_t i=head;i!=SIZE_MAX;i=nodes[i].next) {
        if (i>=count || length>=count) return -1;
        if (length>=budget) return -2;
        if ((!length || !(nodes[i].flags&2)) && !visit) return -1;
        ++length;
    }
    state->actor_flags&=UINT32_C(0xffffdff9);
    uint8_t camera_hit=0;size_t ordinal=0;
    for (size_t i=head;i!=SIZE_MAX;i=nodes[i].next,++ordinal) {
        if (ordinal && (nodes[i].flags&2)) continue;
        nodes[i].state&=0x7fff;
        uint8_t hit=0;
        int status=visit(context,i,&hit);
        if (status) return status;
        if (hit && (nodes[i].flags&0x40)) camera_hit=1;
    }
    if (state->camera_trigger!=SIZE_MAX && !(state->header_flags&2) && !camera_hit) {
        if (state->camera_trigger>=count) return -1;
        MessiahTriggerNode *n=nodes+state->camera_trigger;
        if (n->saved_distance) state->camera_distance=n->saved_distance;
        if (n->saved_height) state->camera_height=n->saved_height;
        state->camera_trigger=SIZE_MAX;
    }
    return 0;
}

int messiah_trigger_contact(MessiahTriggerActor *actor,MessiahTriggerContact *trigger,
    uint8_t check_distance,uint8_t *hit) {
    if (!actor || !trigger || !hit) return -1;
    MessiahTriggerActor a=*actor;MessiahTriggerContact t=*trigger;uint8_t result=0;
    if (t.flags&0x20) {
        if (t.has_planes) {
            if (messiah_trigger_plane_test(a.position,a.previous,t.planes,&result)) return -1;
            if (result) {
                a.core_flags|=0x2000000;t.state|=0x8000;
                for (unsigned i=0;i<3;++i) a.normal[i]=t.planes[0][i];
            }
        }
    } else {
        if (messiah_trigger_sphere_test(a.position,a.body_offset,a.body_radius,
            t.position,t.radius,check_distance,&result)) return -1;
        if (result) {
            if (t.flags&5) return -3; /* Prioritized interaction branches1/4. */
            uint8_t mark=0;
            if (t.flags&8) mark=1;
            else if (t.flags&0x10) {
                for (unsigned i=0;i<3;++i)
                    if (!isfinite(a.facing[i]) || !isfinite(t.direction[i])) return -1;
                long double facing=((long double)a.facing[1]*t.direction[1]+
                    (long double)a.facing[0]*t.direction[0])-(long double)a.facing[2]*t.direction[2];
                mark=facing>(long double)0.8;
            } else if (t.flags&0x40) return -3;
            if (mark) {
                a.core_flags|=0x2000000;t.state|=0x8000;
                if ((t.flags&0x2000) || !t.linked_animation_active) {
                    if (t.flags&0x800) a.actor_flags|=2;
                    else if (t.flags&0x1000) a.actor_flags|=4;
                    else if (t.flags&0x4000) a.actor_flags|=0x2000;
                }
            }
        }
    }
    if ((t.flags&0x200) && (t.state&0x8000) && a.is_player) {
        if (t.has_message) return -3;
        t.flags&=(uint16_t)~0x200;
    }
    *actor=a;*trigger=t;*hit=result;return 0;
}

/* Original camera save converts a double with SHLD and masked x86 shifts. */
static uint32_t trigger_integer(float input) {
    double value=input;uint64_t bits;memcpy(&bits,&value,sizeof bits);
    uint32_t high=(uint32_t)(bits>>32),low=(uint32_t)bits;
    unsigned exponent=(high>>20)&0x7ff;
    if (exponent<=0x3fe) return 0;
    uint32_t result=((high<<11)|(low>>21)|UINT32_C(0x80000000))>>((0x41e - exponent)&31);
    return high&UINT32_C(0x80000000)?0-result:result;
}
int messiah_trigger_camera_enter(MessiahTriggerNode *nodes,size_t count,size_t index,
    MessiahTriggerPass *state,const MessiahTriggerCameraControls *controls,
    int16_t distance,int16_t height) {
    if (!state || !controls) return -1;
    if (controls->override_active || controls->transition_active ||
        !(state->header_flags&1) || controls->locked) return 0;
    if (controls->scene_camera_count) return -3;
    if (!distance && !height) return 0;
    if (!nodes || index>=count || (state->camera_trigger!=SIZE_MAX && state->camera_trigger>=count)) return -1;
    if (state->camera_trigger==SIZE_MAX) {
        state->camera_trigger=index;
        if (distance) {
            uint16_t bits=(uint16_t)trigger_integer(state->camera_distance);
            nodes[index].saved_distance=bits<32768?(int16_t)bits:(int16_t)((int32_t)bits-65536);
        }
        if (height) nodes[index].saved_height=(uint16_t)trigger_integer(state->camera_height);
    }
    if (distance) state->camera_distance=distance;
    if (height) state->camera_height=height;
    return 0;
}

int messiah_trigger_camera_nearest(const MessiahTriggerCameraPoint *points,size_t count,
    size_t head,const float position[3],MessiahTriggerCameraControls *controls,
    float target[3],size_t budget) {
    if (!position || !controls || !target || (count && !points)) return -1;
    for (unsigned i=0;i<3;++i) if (!isfinite(position[i])) return -1;
    long double best=100000000.0L;size_t selected=SIZE_MAX,visited=0;
    for (size_t i=head;i!=SIZE_MAX;i=points[i].next) {
        if (i>=count || visited>=count) return -1;
        if (visited++>=budget) return -2;
        long double delta[3];
        for (unsigned j=0;j<3;++j) {
            if (!isfinite(points[i].position[j])) return -1;
            delta[j]=(long double)points[i].position[j]-position[j];
        }
        long double distance=(delta[1]*delta[1]+delta[2]*delta[2])+delta[0]*delta[0];
        if (distance<best) {best=distance;selected=i;}
    }
    if (selected!=SIZE_MAX) memcpy(target,points[selected].position,3*sizeof(float));
    controls->locked=1;return 0;
}

int messiah_trigger_activate_chain(const MessiahTriggerNode *nodes,
    const MessiahTriggerAnimationLink *links,size_t count,size_t head,
    MessiahTriggerAnimation *animations,size_t animation_count,uint16_t frame,
    uint8_t mode,uint8_t state,size_t budget) {
    size_t visited=0;
    for (size_t i=head;i!=SIZE_MAX;i=nodes[i].next) {
        if (!nodes || i>=count || visited>=count) return -1;
        if (visited++>=budget) return -2;
        if (!(nodes[i].flags&2)) break;
        if (!links || !links[i].has_mesh) return -1;
        size_t index=links[i].animation;
        if (index!=SIZE_MAX && (!animations || index>=animation_count)) return -1;
    }
    for (size_t i=head;i!=SIZE_MAX && (nodes[i].flags&2);i=nodes[i].next) {
        size_t index=links[i].animation;
        if (index!=SIZE_MAX) animations[index]=(MessiahTriggerAnimation){state,mode,frame};
    }
    return 0;
}
