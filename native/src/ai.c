#include "messiah_ai.h"
#include "messiah_collision.h"
#include <string.h>
#include <math.h>
#include <float.h>
static void put32(uint8_t *p,uint32_t n) {
    for (unsigned i=0;i<4;++i) p[i]=(uint8_t)(n>>(8*i));
}
int messiah_ai_init(const void *header,size_t size,uint32_t serial,MessiahAIState *out) {
    const uint8_t *h=header;
    if (!h || size<542 || !out) return -1;
    if (!(h[8]&0x18)) return 1;
    MessiahAIState next={0};
    put32(next.record,serial);
    put32(next.record+4,14);put32(next.record+8,14);
    memcpy(next.record+0xac,h+0xfc,2);
    memcpy(next.record+0xae,h+0x11a,2);
    next.record[0xb1]=h[0xfe];
    next.record[0xb4]=h[0x100];next.record[0xb6]=h[0x102];
    /* The source fields above are words, not byte-sized settings. */
    next.record[0xb5]=h[0x101];next.record[0xb7]=h[0x103];
    memcpy(next.record+0x160,h+0x104,4);
    for (unsigned i=0;i<4;++i) memcpy(next.record+0x168+4*i,h+0x108+4*i,4);
    int32_t signed_byte=h[0xff]<128?h[0xff]:(int32_t)h[0xff]-256;
    put32(next.record+0x98,(uint32_t)signed_byte);
    put32(next.record+0x9c,(uint32_t)h[0x1a]*100);
    put32(next.record+0xa0,(uint32_t)h[0x1b]*100);
    next.record[0x178]=1;
    next.valid=1;*out=next;return 0;
}

static uint32_t get32(const uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static int32_t signed32(uint32_t n) {
    return (int32_t)(n<UINT32_C(0x80000000)?(int64_t)n:(int64_t)n-INT64_C(4294967296));
}
static int divide(uint32_t value,uint32_t divisor,int32_t *out) {
    int32_t a=signed32(value),b=signed32(divisor);
    if (!b || (a==INT32_MIN && b==-1)) return -1;
    *out=a/b;return 0;
}
static int visit(const MessiahAIWorldActor *world,size_t count,size_t index,
    size_t *budget,const MessiahAIWorldActor **actor) {
    if (index>=count) return -1;
    if (!*budget) return -2;
    --*budget;*actor=world+index;
    if ((*actor)->ai && !(*actor)->ai->valid) return -1;
    return 0;
}
static int strength(const MessiahAIWorldActor *world,size_t count,size_t index,
    float distance,size_t *budget,int32_t *out) {
    const MessiahAIWorldActor *actor;int status=visit(world,count,index,budget,&actor);
    if (status) return status;
    if (!actor->ai) {*out=0;return 0;}
    uint32_t own=get32(actor->ai->record+0x98),sum=0,n=1;
    for (index=actor->attached_next;index!=SIZE_MAX;index=actor->attached_next) {
        status=visit(world,count,index,budget,&actor);if (status) return status;
        const uint8_t *r=actor->ai?actor->ai->record:NULL;
        if (r && (long double)signed32(get32(r+0x9c))<distance &&
            (long double)signed32(get32(r+0xa0))>distance && get32(r+0x98)) {
            sum+=get32(r+0x98);++n;
        }
        if (actor->type&16) {
            if (!r) return -1; /* Original dereferences a missing AI here. */
            if (!get32(r+0x98) && n==1) ++n;
        }
    }
    return divide(n!=1 && !sum?0:own+sum,n,out);
}
int messiah_ai_group_statistics(const MessiahAIWorldActor *world,size_t count,
    size_t leader,size_t budget,MessiahAIGroupStats *out) {
    if (!world || !out || leader>=count || !world[leader].ai || !world[leader].ai->valid) return -1;
    const MessiahAIState *ai=world[leader].ai;
    uint32_t distance_bits=get32(ai->group+0x18);float distance;
    memcpy(&distance,&distance_bits,4);
    if (!(distance<=3.4028234663852886e38f && distance>=-3.4028234663852886e38f)) return -1;
    uint32_t health=0,power=0,divisor=get32(ai->group)+1;
    MessiahAIGroupStats next;
    for (size_t i=leader;i!=SIZE_MAX;i=world[i].group_next) {
        const MessiahAIWorldActor *actor;int32_t value;
        int status=visit(world,count,i,&budget,&actor);if (status) return status;
        if (!actor->ai) return -1;
        health+=get32(actor->ai->record+0xa8);
        status=strength(world,count,i,distance,&budget,&value);if (status) return status;
        power+=(uint32_t)value;
    }
    if (divide(health,divisor,&next.health) || divide(power,divisor,&next.strength)) return -1;
    uint32_t own_class=get32(ai->record+0x160)&UINT32_C(0xffff9fff),allies=0,enemies=0;
    for (size_t i=0;i<count;++i) {
        const MessiahAIWorldActor *actor;int status=visit(world,count,i,&budget,&actor);
        if (status) return status;
        if (!actor->ai) return -1; /* Original AI world list requires AI. */
        const uint8_t *r=actor->ai->record;
        if (!get32(r+0x98) || !(actor->flags&0x100)) continue;
        if ((get32(r+0x160)&UINT32_C(0xffff9fff))&own_class) ++allies;
        else if (!(get32(r+0x168)&own_class)) ++enemies;
    }
    next.balance=10000;
    if (enemies && divide(allies*100,enemies,&next.balance)) return -1;
    *out=next;return 0;
}

static float get_float(const uint8_t *p) {
    uint32_t bits=get32(p);float v;memcpy(&v,&bits,4);return v;
}
static void put_float(uint8_t *p,float v) {
    uint32_t bits;memcpy(&bits,&v,4);put32(p,bits);
}
/* Original x87 result is stored as double before its custom integer conversion. */
static uint32_t integer_bits(double value) {
    uint64_t bits;memcpy(&bits,&value,8);
    uint32_t hi=(uint32_t)(bits>>32),lo=(uint32_t)bits,result=0;
    unsigned exponent=(hi>>20)&0x7ff;
    if (exponent>0x3fe) {
        result=((hi<<11)|(lo>>21)|UINT32_C(0x80000000))>>((0x41e - exponent)&31);
        if (hi&UINT32_C(0x80000000)) result=0-result;
    }
    return result;
}
static int ai_update_impl(const MessiahAIWorldActor *world,size_t count,size_t leader,
    int16_t health,int16_t header_health,size_t target,size_t group_target,
    const float (*positions)[3],MessiahAIWorldActor *scratch,size_t capacity,
    size_t budget,MessiahAIUpdate *out) {
    if (!world || !out || leader>=count || !world[leader].ai ||
        !world[leader].ai->valid || !header_health || !scratch || count>SIZE_MAX/sizeof(*world)) return -1;
    if (capacity<count || !budget) return -2;
    MessiahAIUpdate next={.state=*world[leader].ai,.reset_target=SIZE_MAX};
    uint8_t *r=next.state.record,*g=next.state.group;
    put32(r+0xa8,integer_bits((double)((100.0L/header_health)*health)));
    memcpy(scratch,world,count*sizeof(*world));scratch[leader].ai=&next.state;
    if (r[0x178]) {
        MessiahAIGroupStats stats;
        int status=messiah_ai_group_statistics(scratch,count,leader,budget,&stats);
        if (status) return status;
        put32(g+0x34,(uint32_t)stats.health);put32(g+0x2c,(uint32_t)stats.strength);
        put32(g+0x30,(uint32_t)stats.balance);
        if (target!=SIZE_MAX) {
            int32_t power;float distance=get_float(r+0x34);size_t remaining=budget;
            if (!isfinite(distance) || target>=count) return -1;
            if (world[target].ai) {
                status=strength(scratch,count,target,distance,&remaining,&power);
                if (status) return status;
                put32(g+0x28,(uint32_t)power);next.reset_target=target;
                if (target==leader) put32(r+0x14,0);
            }
        }
        if (group_target!=SIZE_MAX) {
            float delta[3];long double squared,length;
            if (group_target>=count || !positions) return -1;
            for (unsigned k=0;k<3;++k) {
                if (!isfinite(positions[leader][k]) || !isfinite(positions[group_target][k])) return -1;
                long double d=(long double)positions[group_target][k]-positions[leader][k];
                if (fabsl(d)>FLT_MAX) return -1;
                delta[k]=(float)d;
            }
            squared=(long double)delta[2]*delta[2]+(long double)delta[1]*delta[1];
            squared+=(long double)delta[0]*delta[0];
            length=sqrtl(squared);if (length>FLT_MAX) return -1;
            put_float(g+0x18,(float)length);
            for (unsigned k=0;k<3;++k) {
                put_float(g+0x1c+4*k,length?(float)((long double)delta[k]*(1.0L/length)):delta[k]);
                put_float(g+0x0c+4*k,positions[group_target][k]);
            }
        }
    }
    float decay=get_float(r+0x6c);
    if (!isfinite(decay)) return -1;
    put_float(r+0x6c,(float)((long double)decay*0.949999988079071044921875L));
    put32(r+0x0c,get32(r+0x0c)+1);put32(r+0x14,get32(r+0x14)+1);
    put32(r+8,get32(r+4));
    if (!(get32(r+0x160)&UINT32_C(0x80000000))) put32(r+0x164,0);
    /* Scratch is transient; do not leave a pointer to this stack snapshot. */
    scratch[leader]=world[leader];
    *out=next;return 0;
}

int messiah_ai_update(const MessiahAIWorldActor *world,size_t count,size_t leader,
    int16_t health,int16_t header_health,size_t target,size_t group_target,
    const float (*positions)[3],MessiahAIWorldActor *scratch,size_t capacity,
    size_t budget,MessiahAIUpdate *out) {
    int status=ai_update_impl(world,count,leader,health,header_health,target,group_target,
        positions,scratch,capacity,budget,out);
    if (world && scratch && leader<count && capacity>=count && count<=SIZE_MAX/sizeof(*world))
        scratch[leader]=world[leader];
    return status;
}

static int timers_valid(const MessiahAITimers *timers) {
    return timers && timers->count<=timers->capacity &&
        timers->capacity<=SIZE_MAX/sizeof(*timers->entries) &&
        (!timers->capacity || timers->entries);
}
int messiah_ai_timer_get(const MessiahAITimers *timers,uint32_t key,int32_t *deadline) {
    if (!timers_valid(timers) || !deadline) return -1;
    int32_t value=-1;
    for (size_t i=0;i<timers->count;++i) if (timers->entries[i].key==key) {
        value=timers->entries[i].deadline;break;
    }
    *deadline=value;return 0;
}
int messiah_ai_timer_set(MessiahAITimers *timers,uint32_t key,int32_t deadline) {
    if (!timers_valid(timers)) return -1;
    for (size_t i=0;i<timers->count;++i) if (timers->entries[i].key==key) {
        timers->entries[i].deadline=deadline;return 0;
    }
    if (timers->count==timers->capacity) return -2;
    if (timers->count) memmove(timers->entries+1,timers->entries,timers->count*sizeof(*timers->entries));
    timers->entries[0].key=key;timers->entries[0].deadline=deadline;
    ++timers->count;return 0;
}
int messiah_ai_target_check_due(const MessiahAITimers *timers,uint32_t key,
    uint32_t actor_time,uint8_t force,int *due) {
    int32_t deadline;
    if (!due || messiah_ai_timer_get(timers,key,&deadline)) return -1;
    *due=deadline<signed32(actor_time) || force!=0;return 0;
}

static int work_valid(const MessiahAIWorkQueue *queue) {
    return queue && queue->count<=queue->capacity &&
        queue->capacity<=SIZE_MAX/sizeof(*queue->entries) &&
        (!queue->capacity || queue->entries);
}
int messiah_ai_work_push(MessiahAIWorkQueue *queue,const MessiahAIWork *work) {
    if (!work_valid(queue) || !work) return -1;
    MessiahAIWork next=*work;
    for (size_t i=0;i<queue->count;++i)
        if (queue->entries[i].actor==next.actor) return 0;
    if (queue->count==queue->capacity) return -2;
    if (queue->count) memmove(queue->entries+1,queue->entries,queue->count*sizeof(*queue->entries));
    queue->entries[0]=next;++queue->count;return 0;
}
int messiah_ai_work_step(MessiahAIWorkQueue *queue,const size_t *live,size_t live_count,
    size_t budget,MessiahAIWorkRun run,void *context) {
    if (!work_valid(queue) || (live_count && !live)) return -1;
    if (!queue->count) return 1;
    MessiahAIWork oldest=queue->entries[queue->count-1];
    for (size_t i=0;i<live_count;++i) {
        if (!budget) return -2;
        --budget;
        if (live[i]==oldest.actor) {
            if (!run || run(context,&oldest)) return -1;
            break;
        }
    }
    --queue->count;return 0;
}

int messiah_ai_target_schedule_prepare(const MessiahAITimers *timers,uint32_t key,
    uint32_t actor_time,int32_t interval,uint8_t force,uint32_t random_state,
    MessiahAITargetSchedule *out) {
    MessiahAITargetSchedule next={.random_state=random_state};
    int due;
    if (!out || messiah_ai_target_check_due(timers,key,actor_time,force,&due) ||
        messiah_ai_timer_get(timers,key,&next.deadline)) return -1;
    next.due=(uint8_t)due;
    if (due) {
        next.random_state=random_state*UINT32_C(214013)+UINT32_C(2531011);
        int32_t random=(int32_t)((next.random_state>>16)&0x7fff)-16384;
        long double jitter=(long double)random*0x1p-14L*1.9900000095367431640625L;
        int32_t base=signed32(actor_time+(uint32_t)interval);
        next.deadline=signed32(integer_bits((double)(jitter+base)));
        next.immediate=force!=0;
    }
    *out=next;return 0;
}

int messiah_ai_target_schedule_dispatch(MessiahAITimers *timers,MessiahAIWorkQueue *queue,
    uint32_t *random_state,size_t actor,uint32_t kind,uint32_t key,uint32_t actor_time,
    int32_t interval,uint8_t force,MessiahAIWorkRun run,void *context,
    MessiahAITargetSchedule *out) {
    if (!random_state || !out) return -1;
    MessiahAITargetSchedule next;
    int rc=messiah_ai_target_schedule_prepare(timers,key,actor_time,interval,force,*random_state,&next);
    if (rc) return rc;
    if (!next.due) {*out=next;return 0;}
    int existing=0;
    for (size_t i=0;i<timers->count;++i) if (timers->entries[i].key==key) {existing=1;break;}
    if (!existing && timers->count==timers->capacity) return -2;
    MessiahAIWork work={actor,interval,kind};
    if (next.immediate) {
        if (!run || run(context,&work)) return -1;
    } else {
        if (!work_valid(queue)) return -1;
        int queued=0;
        for (size_t i=0;i<queue->count;++i) if (queue->entries[i].actor==actor) {queued=1;break;}
        if (!queued && queue->count==queue->capacity) return -2;
        /* Validated and no callback runs on the queued path. */
        rc=messiah_ai_work_push(queue,&work);if (rc) return rc;
    }
    /* Preflight guarantees capacity; the service cannot alter scheduler state. */
    rc=messiah_ai_timer_set(timers,key,next.deadline);if (rc) return rc;
    *random_state=next.random_state;*out=next;return 0;
}

int messiah_actor_nearby(const MessiahNearbyActor *actors,size_t count,
    const float observer[3],int32_t enabled,float radius,uint8_t set_target,
    size_t budget,MessiahNearbyState *state) {
    if (!state) return -1;
    MessiahNearbyState next=*state;
    if (set_target) next.selected=SIZE_MAX;
    if (!enabled) {next.header_class=next.type=next.rank=0;*state=next;return 0;}
    if ((count && !actors) || !observer || !isfinite(radius)) return -1;
    double limit=(double)((long double)radius*radius);
    for (size_t i=0;i<count;++i) {
        if (!budget) return -2;
        --budget;
        const MessiahNearbyActor *a=actors+i;
        if (!(a->actor_flags&0x100)) continue;
        long double d[3];
        for (unsigned j=0;j<3;++j) {
            if (!isfinite(observer[j]) || !isfinite(a->position[j]) || !isfinite(a->offset[j])) return -1;
            d[j]=((long double)a->position[j]-observer[j])+a->offset[j];
        }
        long double distance=(d[1]*d[1]+d[2]*d[2])+d[0]*d[0];
        if (distance>=limit) continue;
        next.header_class=a->header_class;next.type=a->type;next.rank=a->rank;
        if (set_target) next.selected=i;
        *state=next;return 0;
    }
    *state=next;return 0;
}

static uint16_t get16(const uint8_t *p) {return (uint16_t)(p[0]|(uint16_t)p[1]<<8);}
static int hostile(uint32_t mask,const MessiahAIState *ai) {
    uint32_t cls=get32(ai->record+0x160);
    return !(mask&cls) || ((cls&UINT32_C(0x80000000)) && (mask&get32(ai->record+0x164)));
}
static long double search_distance(const float a[3],const float b[3]) {
    long double x=(long double)a[0]-b[0],y=(long double)a[1]-b[1],z=(long double)a[2]-b[2];
    return (y*y+z*z)+x*x;
}
int messiah_ai_search(const MessiahAISearchActor *world,size_t count,
    const size_t *ai_order,size_t ai_count,const size_t *object_order,size_t object_count,
    size_t observer,size_t parent,size_t target,int32_t interval,size_t budget,
    const MessiahAISearchServices *services,uint8_t *scratch,uint8_t *seen,
    MessiahAISearchResult *out) {
    if (!world || !out || !scratch || !seen || scratch==seen || observer>=count ||
        (parent!=SIZE_MAX && parent>=count) || (target!=SIZE_MAX && target>=count) ||
        (ai_count && !ai_order) || (object_count && !object_order) ||
        !world[observer].ai || !world[observer].ai->valid) return -1;
    /* Bound validation as well as traversal. Lists are supplied by the world
     * registry; duplicate detection is linear via scratch, not quadratic. */
    if (count>budget) return -2;
    budget-=count;
    for (size_t i=0;i<count;++i) {
        if (world[i].ai && !world[i].ai->valid) return -1;
        for (unsigned j=0;j<3;++j)
            if (!isfinite(world[i].position[j]) ||
                (world[i].has_sight_point && !isfinite(world[i].sight_point[j]))) return -1;
        scratch[i]=0;
    }
    for (unsigned list=0;list<2;++list) {
        const size_t *order=list?object_order:ai_order;size_t n=list?object_count:ai_count;
        for (size_t j=0;j<n;++j) {
            if (!budget) return -2;
            --budget;size_t i=order[j];uint8_t bit=(uint8_t)(1u<<list);
            if (i>=count || (scratch[i]&bit) || (!list && !world[i].ai)) return -1;
            scratch[i]|=bit;
        }
    }
    for (size_t i=0;i<count;++i) scratch[i]=world[i].ai?world[i].ai->record[0x18f]:0;
    const MessiahAISearchActor *own=world+observer;
    const uint8_t *r=own->ai->record;
    uint32_t mask=get32((parent!=SIZE_MAX && world[parent].ai?world[parent].ai:own->ai)->record+0x168);
    double range=get16(r+0xb4);
    if (own->flags&UINT32_C(0x10000000)) range*=7;
    else if (own->flags&0x4000) range*=2;
    long double squared=(long double)range*range;
    double fourth=(double)(squared*squared);
    int field=get16(r+0xac);if (field>=32768) field-=65536;
    int32_t ray_kind=1;
    MessiahAISearchResult next={0};
    next.previous_flags=r[0xb3];next.elapsed=get32(r+0x18);
    for (unsigned list=0;list<2;++list) {
        const size_t *order=list?object_order:ai_order;size_t n=list?object_count:ai_count;
        for (size_t j=0;j<n && next.count<20;++j) {
            if (!budget) return -2;
            --budget;size_t i=order[j];const MessiahAISearchActor *candidate=world+i;
            if (i==observer) continue;
            if (!list) {
                if (i==parent || get32(candidate->ai->record)==get32(r) ||
                    (candidate->state&0x100) || (get32(candidate->ai->record+4)&0x100000)) continue;
                scratch[i]=0;
            } else if (candidate->category<18) continue;
            long double dist=search_distance(candidate->position,own->position);
            long double object_range=(long double)candidate->object_range*3;
            double limit=list?(double)(object_range*object_range):fourth;
            if (!((long double)limit>dist)) continue;
            double distance=(double)dist;
            double attenuation=(double)(1.0L-(long double)distance/limit);
            int32_t angle;
            if (!services || !services->angle ||
                services->angle(services->context,observer,i,own->sight_bone,&angle)) return -1;
            if (angle<0) angle=signed32(0u-(uint32_t)angle);
            int visual=angle<field,blocked=0;uint8_t kind=1,flags=8;
            unsigned noise=candidate->has_action?candidate->action_noise:100;
            if (!list) {
                visual=visual && squared>distance;
                int enemy=hostile(mask,candidate->ai);kind=2;flags=enemy?2:1;
                if (visual && enemy && (target==SIZE_MAX || target==i)) {
                    if (!services->ai_blocked ||
                        services->ai_blocked(services->context,observer,i,&blocked)) return -1;
                    ray_kind=0;visual=!blocked;kind=1;
                }
                if (!visual) {
                    long double radius=(own->body_radius+(uint32_t)candidate->body_radius)*
                        (long double)0.699999988079071044921875;
                    double near_squared=(double)(radius*radius);
                    long double sound=(long double)0.0000999999974737875163555145263671875*
                        attenuation*r[0xb1]*noise;
                    if (!(sound>(long double)0.2 || distance<near_squared)) continue;
                    kind=0;flags=((target==i && enemy) || noise>100)?2:4;
                }
                scratch[i]=1;
            } else {
                visual=visual && candidate->has_sight_point;
                if (visual) {
                    if (!services->object_blocked || services->object_blocked(services->context,
                        own->scene==candidate->scene?own->scene:SIZE_MAX,ray_kind,
                        candidate->sight_point,own->position,&blocked)) return -1;
                    visual=!blocked;
                }
                if (!visual) {
                    long double sound=(long double)0.0000999999974737875163555145263671875*
                        attenuation*r[0xb1]*noise;
                    if (!(sound>(long double)0.2)) continue;
                }
            }
            next.contacts[next.count++]=(MessiahAIContact){i,kind};next.flags|=flags;
        }
    }
    if (next.flags&6) {next.elapsed=0;next.previous_flags=next.flags;}
    else next.elapsed+=(uint32_t)interval;
    memcpy(seen,scratch,count);*out=next;return 0;
}

int messiah_ai_sight_angle(const float observer[3],const float target[3],
    const float rotation[12],int32_t *out) {
    if (!observer || !target || !rotation || !out ||
        !isfinite(observer[0]) || !isfinite(observer[2]) ||
        !isfinite(target[0]) || !isfinite(target[2]) ||
        !isfinite(rotation[2]) || !isfinite(rotation[8])) return -1;
    long double x=(long double)observer[0]-target[0],z=(long double)observer[2]-target[2];
    if (fabsl(x)>FLT_MAX || fabsl(z)>FLT_MAX) return -1;
    float delta[2]={(float)x,(float)z},facing[2]={rotation[2],-rotation[8]};
    double length,angle;
    if (messiah_collision_normalize(delta,&length) ||
        messiah_collision_normalize(facing,&length) ||
        messiah_collision_angle(delta,facing,&angle)) return -1;
    *out=signed32(integer_bits(angle));return 0;
}

int messiah_ai_visibility(const MessiahAISearchActor *observer,
    const MessiahAISearchActor *target,const MessiahAISearchServices *services,
    int *blocked) {
    if (!observer || !target || !services || !services->object_blocked || !blocked) return -1;
    int both=observer->has_sight_point && target->has_sight_point;
    const float *start=both && observer->sight_bone?observer->sight_point:observer->position;
    const float *end=both && target->sight_bone?target->sight_point:target->position;
    for (unsigned i=0;i<3;++i) if (!isfinite(start[i]) || !isfinite(end[i])) return -1;
    int hit=0;
    if (services->object_blocked(services->context,
        observer->scene==target->scene?observer->scene:SIZE_MAX,1,start,end,&hit)) return -1;
    *blocked=hit!=0;return 0;
}

int messiah_ai_aim(uint8_t has_ai,const float position[3],const float matrix[12],
    const MessiahAIAimCandidate *target,float target_angle,
    const MessiahAIAimCandidate *const *contacts,size_t count,int32_t mask,
    size_t budget,MessiahAIAim *state) {
    if (!state) return -1;
    MessiahAIAim next=*state;next.angle=0;
    if (has_ai && target) {
        memcpy(next.position,target->position,sizeof next.position);next.angle=target_angle;
    } else if (has_ai) {
        if (count>budget) return -2;
        if (count && !contacts) return -1;
        for (size_t i=0;i<count;++i) {
            const MessiahAIAimCandidate *c=contacts[i];
            if (!c || !((uint32_t)mask&c->type)) continue;
            if (!position || !matrix || !isfinite(matrix[5])) return -1;
            float delta[2]={(float)((long double)position[0]-c->position[0]),
                (float)((long double)position[2]-c->position[2])};
            float facing[2]={matrix[2],-matrix[8]};double length,angle;
            if (fabsl(matrix[5])>(long double)0.01 && messiah_collision_normalize(facing,&length)) return -1;
            if (messiah_collision_normalize(delta,&length) || messiah_collision_angle(delta,facing,&angle)) return -1;
            memcpy(next.position,c->position,sizeof next.position);next.angle=(float)angle;
        }
    }
    *state=next;return 0;
}

int messiah_ai_aim_query(const MessiahAIAim *state,int32_t *value) {
    if (!state || !value) return -1;
    uint32_t bits=integer_bits(state->angle);
    *value=bits<UINT32_C(0x80000000)?(int32_t)bits:(int32_t)((int64_t)bits-INT64_C(4294967296));
    return 0;
}

int messiah_actor_timed_create(MessiahAITimers *timers,uint32_t key,uint32_t actor_time,
    uint32_t *core_flags,MessiahTimedActorCreate create,void *context) {
    int32_t deadline;
    if (!core_flags || messiah_ai_timer_get(timers,key,&deadline)) return -1;
    if (deadline>=signed32(actor_time)) {
        *core_flags&=~UINT32_C(0x04000000);return 0;
    }
    if (!create) return -4;
    if (timers->count==timers->capacity) {
        size_t i=0;
        for (;i<timers->count;++i) if (timers->entries[i].key==key) break;
        if (i==timers->count) return -2;
    }
    int32_t delay=0;int status=create(context,&delay);
    if (status) return status;
    status=messiah_ai_timer_set(timers,key,signed32(actor_time+(uint32_t)delay));
    if (status) return status;
    if (delay) *core_flags|=UINT32_C(0x04000000);
    return 0;
}
