#include "messiah_runtime.h"
#include <string.h>
#include <math.h>
#include "messiah_collision.h"

typedef struct {
    const uint8_t *data; size_t size;
    const MessiahCmpProgram *program; MessiahMutableScalarScope *scope;
    size_t *budget; MessiahScalarRun *report;
    MessiahModelState *model;
    const MessiahScriptCalls *calls; unsigned depth;
} Runtime;
static int run(const uint8_t *,size_t,const MessiahCmpProgram *,MessiahMutableScalarScope *,
               MessiahModelState *,const MessiahScriptCalls *,unsigned,int,size_t *,MessiahScalarRun *);
static unsigned u16(const uint8_t *p) { return p[0] | (unsigned)p[1]<<8; }
static uint32_t u32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1]<<8 | (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24;
}
static float f32(const uint8_t *p) {
    uint32_t bits=(uint32_t)p[0] | (uint32_t)p[1]<<8 | (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24;
    float value; memcpy(&value,&bits,4); return value;
}
int messiah_script_print_decode(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,MessiahScriptPrint *output) {
    if (!op || !output || size<32 || op[0]!=23 || op[1]==255 ||
        (op[1]&0x88)!=0x88 || u32(op+12)!=size-32) return -1;
    const uint8_t *end=memchr(op+32,0,size-32);
    if (!end) return -1;
    uint32_t raw=u32(op+4);
    int32_t integer=raw<UINT32_C(0x80000000)?(int32_t)raw:(int32_t)((int64_t)raw-INT64_C(4294967296));
    MessiahScriptPrint result={op+32,(size_t)(end-(op+32)),0,integer!=-1};
    if (messiah_scalar_resolve(scope,op[1],1,(float)integer,&result.value)) return -1;
    *output=result;return 0;
}
static int print_operation(Runtime *r,const uint8_t *op,size_t size) {
    if (!r->calls) return -1;
    if (r->calls->suppress_print) return 0;
    if (!r->calls->print) return -1;
    MessiahScalarScope scope={r->scope->locals,r->scope->globals,r->scope->parameters,
        r->scope->local_count,r->scope->global_count,r->scope->parameter_count};
    MessiahScriptPrint output;
    if (messiah_script_print_decode(op,size,&scope,&output)) return -1;
    return r->calls->print(r->calls->context,&output);
}
static int integer_operand(const MessiahScalarScope *scope,uint8_t flags,uint8_t selector,
    uint32_t raw,uint32_t *mask) {
    int32_t integer=raw<UINT32_C(0x80000000)?(int32_t)raw:(int32_t)((int64_t)raw-INT64_C(4294967296));
    double resolved;
    if (messiah_scalar_resolve(scope,flags,selector,(float)integer,&resolved)) return -1;
    /* Original45cbf0..45cc42 uses SHLD and an x86 masked shift count. Avoid
     * C floating-to-integer overflow; this also preserves the original's
     * unusual results outside the conventional signed integer range. */
    uint64_t bits;memcpy(&bits,&resolved,8);
    uint32_t high=(uint32_t)(bits>>32),low=(uint32_t)bits;
    unsigned exponent=(high>>20)&0x7ff;
    uint32_t result=0;
    if (exponent>0x3fe) {
        result=((high<<11)|(low>>21)|UINT32_C(0x80000000))>>((0x41e - exponent)&31);
        if (high&UINT32_C(0x80000000)) result=0-result;
    }
    *mask=result;return 0;
}
int messiah_script_sound_decode(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,int available,MessiahScriptSound *out) {
    if (!op || size!=32 || !out || (available!=0 && available!=1) ||
        (op[0]!=5 && op[0]!=44 && op[0]!=57 && op[0]!=77)) return -1;
    MessiahScriptSound next={.type=op[0],.enabled=(uint8_t)available};
    if (!available) {*out=next;return 0;}
    if (op[1]==255) return -1;
    next.id=u32(op+4);
    next.actor_position=op[0]==57 || (u16(op+8)&0x8000)!=0;
    if (!next.actor_position) {
        MessiahVariableReference reference;
        if (messiah_variable_reference(scope,op[1],1,(uint16_t)u16(op+8),&reference)) return -1;
        next.position_bits=reference.bits;next.position_space=reference.space;next.position_index=reference.index;
    }
    uint32_t bits;
    if (op[0]==5) {
        int32_t a=(int32_t)u16(op+10),b=(int32_t)u16(op+2);
        if (a>=32768) a-=65536;
        if (b>=32768) b-=65536;
        if (integer_operand(scope,op[1],2,(uint32_t)a,&bits)) return -1;
        next.volume=bits<0x80000000u?(int32_t)bits:(int32_t)((int64_t)bits-4294967296LL);
        if (integer_operand(scope,op[1],4,(uint32_t)b,&bits)) return -1;
        next.parameter=bits<0x80000000u?(int32_t)bits:(int32_t)((int64_t)bits-4294967296LL);
    } else if (op[0]==57) {
        int32_t a=(int32_t)u16(op+8);if (a>=32768) a-=65536;
        if (integer_operand(scope,op[1],1,(uint32_t)a,&bits)) return -1;
        next.volume=bits<0x80000000u?(int32_t)bits:(int32_t)((int64_t)bits-4294967296LL);
    }
    *out=next;return 0;
}
static int sound_operation(Runtime *r,const uint8_t *op,size_t size) {
    if (!r->calls || (r->calls->sound_available!=1 && r->calls->sound_available!=2)) return -1;
    MessiahScalarScope scope={r->scope->locals,r->scope->globals,r->scope->parameters,
        r->scope->local_count,r->scope->global_count,r->scope->parameter_count};
    if (op[0]==77 && (!r->calls->direction ||
        r->calls->direction(r->calls->context,38,UINT32_C(0x4000000)))) return -1;
    MessiahScriptSound request;
    if (messiah_script_sound_decode(op,size,&scope,r->calls->sound_available==1,&request)) return -1;
    if (!request.enabled) return 0;
    void *sound_context=r->calls->sound_context?r->calls->sound_context:r->calls->context;
    if (op[0]==77) {
        int playing;
        if (!r->calls->sound_playing || r->calls->sound_playing(sound_context,&request,&playing)) return -1;
        return playing?r->calls->direction(r->calls->context,36,UINT32_C(0x4000000)):0;
    }
    return r->calls->sound?r->calls->sound(sound_context,&request):-1;
}
int messiah_script_camera_sequence_decode(const uint8_t *op,size_t size,
    MessiahScriptCameraSequence *request) {
    if (!op || !request || size<32 || op[0]!=60 || op[1]==255) return -1;
    MessiahScriptCameraSequence next={.index=u32(op+4)};
    if (op[1]&0x88) {
        if ((op[1]&0x88)!=0x88 || u32(op+12)!=size-32 || !memchr(op+32,0,size-32)) return -1;
        next.name=op+32;next.name_size=size-32;
    } else if (size!=32) return -1;
    *request=next;return 0;
}
int messiah_script_camera_timeline_decode(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,int32_t *selector,int32_t *mode,uint32_t *value) {
    if (!op || size!=32 || op[0]!=4 || u32(op+4)!=94 || op[1]==255 ||
        !selector || !mode || !value) return -1;
    unsigned a=u16(op+8),b=u16(op+10),v=u16(op+2);
    int32_t operand=b<32768?(int32_t)b:(int32_t)b-65536;uint32_t resolved;
    if (integer_operand(scope,op[1],2,(uint32_t)operand,&resolved)) return -1;
    *selector=a<32768?(int32_t)a:(int32_t)a-65536;
    *mode=resolved<0x80000000u?(int32_t)resolved:(int32_t)((int64_t)resolved-4294967296LL);
    *value=(uint32_t)(v<32768?(int32_t)v:(int32_t)v-65536);return 0;
}
int messiah_script_target_check_decode(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,MessiahScriptTargetCheck *out) {
    if (!op || size!=32 || op[0]!=4 || u32(op+4)!=201 || op[1]==255 || !out) return -1;
    unsigned word=u16(op+8);int32_t interval=word<32768?(int32_t)word:(int32_t)word-65536;
    uint32_t value;
    if (integer_operand(scope,op[1],1,(uint32_t)interval,&value)) return -1;
    MessiahScriptTargetCheck next={u32(op+24),value<UINT32_C(0x80000000)?(int32_t)value:
        (int32_t)((int64_t)value-INT64_C(4294967296)),u16(op+10)!=0};
    *out=next;return 0;
}
int messiah_script_nearby_decode(const uint8_t *op,size_t size,MessiahScriptNearby *out) {
    if (!op || size!=32 || op[0]!=4 || u32(op+4)!=83 || !out) return -1;
    unsigned a=u16(op+8),b=u16(op+10);
    MessiahScriptNearby next={(int16_t)(a<32768?(int)a:(int)a-65536),
        (float)(b<32768?(int)b:(int)b-65536),u16(op+2)!=0};
    *out=next;return 0;
}
int messiah_script_ai_vision_decode(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,uint8_t *enabled) {
    if (!op || size!=32 || op[0]!=4 || u32(op+4)!=157 || op[1]==255 || !enabled) return -1;
    unsigned word=u16(op+8);int32_t operand=word<32768?(int32_t)word:(int32_t)word-65536;
    uint32_t value;
    if (integer_operand(scope,op[1],1,(uint32_t)operand,&value)) return -1;
    *enabled=value!=0;return 0;
}
int messiah_script_set_frame_decode(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,uint32_t *phase) {
    if (!op || size!=32 || op[0]!=28 || op[1]==255 || !phase) return -1;
    uint32_t frame;
    if (integer_operand(scope,op[1],1,u32(op+4),&frame)) return -1;
    *phase=frame<<16;return 0;
}
static int set_frame_operation(Runtime *r,const uint8_t *op,size_t size) {
    if (!r->calls || !r->calls->set_frame) return -1;
    MessiahScalarScope scope={r->scope->locals,r->scope->globals,r->scope->parameters,
        r->scope->local_count,r->scope->global_count,r->scope->parameter_count};
    uint32_t phase;
    if (messiah_script_set_frame_decode(op,size,&scope,&phase)) return -1;
    return r->calls->set_frame(r->calls->context,phase);
}
int messiah_script_spawn_action_decode(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,uint32_t *id) {
    if (!op || size!=32 || op[0]!=7 || op[1]==255 || !id) return -1;
    return integer_operand(scope,op[1],1,u32(op+4),id);
}
static int spawn_action_operation(Runtime *r,const uint8_t *op,size_t size) {
    MessiahScalarScope scope={r->scope->locals,r->scope->globals,r->scope->parameters,
        r->scope->local_count,r->scope->global_count,r->scope->parameter_count};
    uint32_t id;
    if (messiah_script_spawn_action_decode(op,size,&scope,&id)) return -1;
    if (!id) return 0;
    if (!r->calls || !r->calls->spawn_action) return -1;
    return r->calls->spawn_action(r->calls->context,id);
}
static int flag_decode(const uint8_t *op,size_t size,unsigned type,
    const MessiahScalarScope *scope,uint16_t *mode,uint32_t *mask) {
    if (!op || size!=32 || op[0]!=type || op[1]==255 || !mode || !mask) return -1;
    uint32_t result;
    if (integer_operand(scope,op[1],1,u32(op+4),&result)) return -1;
    *mode=(uint16_t)u16(op+2);*mask=result;return 0;
}
int messiah_script_actor_flag_decode(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,uint16_t *mode,uint32_t *mask) {
    return flag_decode(op,size,50,scope,mode,mask);
}
int messiah_script_direction_decode(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,uint16_t *mode,uint32_t *mask) {
    return flag_decode(op,size,9,scope,mode,mask);
}
int messiah_script_state_decode(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,uint16_t *mode,uint32_t *mask,uint32_t *replacement) {
    uint16_t operation;uint32_t first,second=0;
    if (!mode || !mask || !replacement || flag_decode(op,size,8,scope,&operation,&first)) return -1;
    if (operation==39 && integer_operand(scope,op[1],4,u32(op+12),&second)) return -1;
    *mode=operation;*mask=first;*replacement=second;return 0;
}
int messiah_script_camera_clearance_decode(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,float *value) {
    if (!op || size!=32 || op[0]!=38 || op[1]==255 || !value) return -1;
    uint32_t raw=u32(op+4);
    int32_t integer=raw<UINT32_C(0x80000000)?(int32_t)raw:(int32_t)((int64_t)raw-INT64_C(4294967296));
    double resolved;
    if (messiah_scalar_resolve(scope,op[1],1,(float)integer,&resolved)) return -1;
    *value=(float)resolved;return 0;
}
int messiah_script_camera_pair_decode(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,float *distance,float *angle) {
    if (!op || size!=32 || (op[0]!=15 && op[0]!=16) || op[1]==255 || !distance || !angle) return -1;
    uint32_t raw=u32(op+4);unsigned word=u16(op+8);
    int32_t first=raw<UINT32_C(0x80000000)?(int32_t)raw:(int32_t)((int64_t)raw-INT64_C(4294967296));
    int second=word<32768?(int)word:(int)word-65536;
    double a,b;
    if (messiah_scalar_resolve(scope,op[1],1,(float)first,&a) ||
        messiah_scalar_resolve(scope,op[1],2,(float)second,&b)) return -1;
    *distance=(float)a;*angle=(float)b;return 0;
}
static int camera_pair_operation(Runtime *r,const uint8_t *op,size_t size) {
    if (!r->calls || !r->calls->camera_pair) return -1;
    MessiahScalarScope scope={r->scope->locals,r->scope->globals,r->scope->parameters,
        r->scope->local_count,r->scope->global_count,r->scope->parameter_count};
    float distance,angle;
    if (messiah_script_camera_pair_decode(op,size,&scope,&distance,&angle)) return -1;
    return r->calls->camera_pair(r->calls->context,op[0],distance,angle);
}
static int camera_clearance_operation(Runtime *r,const uint8_t *op,size_t size) {
    if (!r->calls || !r->calls->camera_ground_clearance) return -1;
    MessiahScalarScope scope={r->scope->locals,r->scope->globals,r->scope->parameters,
        r->scope->local_count,r->scope->global_count,r->scope->parameter_count};
    float value;
    if (messiah_script_camera_clearance_decode(op,size,&scope,&value)) return -1;
    return r->calls->camera_ground_clearance(r->calls->context,value);
}
static int state_operation(Runtime *r,const uint8_t *op,size_t size) {
    if (!r->calls || !r->calls->state) return -1;
    MessiahScalarScope scope={r->scope->locals,r->scope->globals,r->scope->parameters,
        r->scope->local_count,r->scope->global_count,r->scope->parameter_count};
    uint16_t mode;uint32_t mask,replacement;
    if (messiah_script_state_decode(op,size,&scope,&mode,&mask,&replacement)) return -1;
    return r->calls->state(r->calls->context,mode,mask,replacement);
}
static int direction_operation(Runtime *r,const uint8_t *op,size_t size) {
    if (!r->calls || !r->calls->direction) return -1;
    MessiahScalarScope scope={r->scope->locals,r->scope->globals,r->scope->parameters,
        r->scope->local_count,r->scope->global_count,r->scope->parameter_count};
    uint16_t mode;uint32_t mask;
    if (messiah_script_direction_decode(op,size,&scope,&mode,&mask)) return -1;
    return r->calls->direction(r->calls->context,mode,mask);
}
static int actor_flag_operation(Runtime *r,const uint8_t *op,size_t size) {
    if (!r->calls || !r->calls->actor_flag) return -1;
    MessiahScalarScope scope={r->scope->locals,r->scope->globals,r->scope->parameters,
        r->scope->local_count,r->scope->global_count,r->scope->parameter_count};
    uint16_t mode;uint32_t mask;
    if (messiah_script_actor_flag_decode(op,size,&scope,&mode,&mask)) return -1;
    return r->calls->actor_flag(r->calls->context,mode,mask);
}
static int numeric_query(Runtime *r,int16_t id,int32_t mask,float *value) {
    int32_t integer;
    if (!r->calls || !r->calls->query || r->calls->query(r->calls->context,id,mask,&integer)) return -1;
    if (integer==100000000)
        return r->calls->query_float?r->calls->query_float(r->calls->context,id,value):-1;
    *value=(float)integer;
    return 0;
}
static int query_assignment(Runtime *r,const uint8_t *op) {
    float number=f32(op+4);
    if (!(number>=-32768.0f && number<=32767.0f)) return -1;
    float rounded;
    if (numeric_query(r,(int16_t)number,-1,&rounded)) return -1;
    uint8_t assignment[32]; memcpy(assignment,op,32);
    assignment[1]&=(uint8_t)~0x22; assignment[10]=8; assignment[11]=0;
    uint32_t bits; memcpy(&bits,&rounded,4);
    for (unsigned i=0;i<4;++i) assignment[4+i]=(uint8_t)(bits>>(i*8));
    return messiah_scalar_operation(assignment,32,r->scope);
}
int messiah_script_rotation_add(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,float angles[3]) {
    if (!op || size!=32 || op[0]!=12 || !angles) return -1;
    uint32_t bits=u32(op+4);
    int32_t arguments[3]={bits<UINT32_C(0x80000000)?(int32_t)bits:
        (int32_t)((int64_t)bits-INT64_C(4294967296)),0,0};
    for (unsigned i=1;i<3;++i) {
        unsigned word=u16(op+6+2*i);arguments[i]=word<32768?(int32_t)word:(int32_t)word-65536;
    }
    for (unsigned i=0;i<3;++i) {
        double value;
        if (messiah_scalar_resolve(scope,op[1],(uint8_t)(1u<<i),(float)arguments[i],&value)) return -1;
        angles[i]=(float)((long double)angles[i]+value);
    }
    return 0;
}
int messiah_script_velocity_add(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,float velocity[3]) {
    if (!op || size!=32 || op[0]!=6 || !velocity) return -1;
    const unsigned offsets[3]={4,12,16};double values[3];float result[3];
    for (unsigned i=0;i<3;++i)
        if (messiah_scalar_resolve(scope,op[1],(uint8_t)(1u<<i),f32(op+offsets[i]),values+i)) return -1;
    for (unsigned i=0;i<3;++i) result[i]=(float)((long double)velocity[i]+values[i]);
    memcpy(velocity,result,sizeof result);return 0;
}
static int model_operation(Runtime *r,const uint8_t *op) {
    if (op[0]==4 && u32(op+4)==119) {
        if (!r->calls || !r->calls->global_ambient) return -1;
        MessiahScalarScope scope={r->scope->locals,r->scope->globals,r->scope->parameters,
            r->scope->local_count,r->scope->global_count,r->scope->parameter_count};
        const unsigned offsets[3]={8,10,2};
        double rgb[3];
        for (unsigned i=0;i<3;++i)
            if (messiah_scalar_resolve(&scope,op[1],1u<<i,(int16_t)u16(op+offsets[i]),rgb+i)) return -1;
        return r->calls->global_ambient(r->calls->context,rgb);
    }
    if (op[0]==4 && u32(op+4)==122)
        return r->calls && r->calls->clear_collision_buffers?r->calls->clear_collision_buffers(r->calls->context):-1;
    if (op[0]==4 && u32(op+4)==126)
        return r->calls && r->calls->reset_offset?r->calls->reset_offset(r->calls->context):-1;
    if (op[0]==4 && u32(op+4)==1)
        return r->calls && r->calls->attached_actors?
            r->calls->attached_actors(r->calls->context,op[8]):-1;
    if (op[0]==4 && u32(op+4)==9) {
        if (!r->calls || !r->calls->aim) return -1;
        MessiahScalarScope scope={r->scope->locals,r->scope->globals,r->scope->parameters,
            r->scope->local_count,r->scope->global_count,r->scope->parameter_count};
        unsigned a=u16(op+8),b=u16(op+10);uint32_t mask;double unused;
        int32_t first=a<32768?(int32_t)a:(int32_t)a-65536;
        int32_t second=b<32768?(int32_t)b:(int32_t)b-65536;
        if (integer_operand(&scope,op[1],1,(uint32_t)first,&mask) ||
            messiah_scalar_resolve(&scope,op[1],2,(float)second,&unused)) return -1;
        int32_t signed_mask=mask<UINT32_C(0x80000000)?(int32_t)mask:
            (int32_t)((int64_t)mask-INT64_C(4294967296));
        return r->calls->aim(r->calls->context,signed_mask,(float)unused);
    }
    if (op[0]==4 && u32(op+4)==23)
        return r->calls && r->calls->material_effect?
            r->calls->material_effect(r->calls->context,op,32,r->scope):-1;
    if (op[0]==4 && u32(op+4)==135) {
        unsigned bit=u16(op+10);
        return r->calls && r->calls->script_flag?r->calls->script_flag(r->calls->context,u16(op+8),
            (int16_t)(bit<32768?(int32_t)bit:(int32_t)bit-65536)):-1;
    }
    if (op[0]==4 && u32(op+4)==0) {
        unsigned a=u16(op+8),b=u16(op+10);
        return r->calls && r->calls->interact?r->calls->interact(r->calls->context,
            (int16_t)(a<32768?(int32_t)a:(int32_t)a-65536),
            (int16_t)(b<32768?(int32_t)b:(int32_t)b-65536)):-1;
    }
    if (op[0]==4 && u32(op+4)==35)
        return r->calls && r->calls->check_triggers?r->calls->check_triggers(r->calls->context):-1;
    if (op[0]==4 && u32(op+4)==157) {
        if (!r->calls || !r->calls->ai_vision) return -1;
        MessiahScalarScope scope={r->scope->locals,r->scope->globals,r->scope->parameters,
            r->scope->local_count,r->scope->global_count,r->scope->parameter_count};
        uint8_t enabled;
        if (messiah_script_ai_vision_decode(op,32,&scope,&enabled)) return -1;
        return r->calls->ai_vision(r->calls->context,enabled);
    }
    if (op[0]==4 && u32(op+4)==83) {
        MessiahScriptNearby request;
        if (!r->calls || !r->calls->nearby || messiah_script_nearby_decode(op,32,&request)) return -1;
        return r->calls->nearby(r->calls->context,&request);
    }
    if (op[0]==4 && u32(op+4)==94) {
        if (!r->calls || !r->calls->camera_timeline) return -1;
        MessiahScalarScope scope={r->scope->locals,r->scope->globals,r->scope->parameters,
            r->scope->local_count,r->scope->global_count,r->scope->parameter_count};
        int32_t selector,mode;uint32_t value;
        if (messiah_script_camera_timeline_decode(op,32,&scope,&selector,&mode,&value)) return -1;
        return r->calls->camera_timeline(r->calls->context,selector,mode,value);
    }
    if (op[0]==4 && u32(op+4)==201) {
        if (!r->calls || !r->calls->ai_target_check) return -1;
        MessiahScalarScope scope={r->scope->locals,r->scope->globals,r->scope->parameters,
            r->scope->local_count,r->scope->global_count,r->scope->parameter_count};
        MessiahScriptTargetCheck request;
        if (messiah_script_target_check_decode(op,32,&scope,&request)) return -1;
        return r->calls->ai_target_check(r->calls->context,&request);
    }
    if (op[0]==4 && (u32(op+4)==223 || u32(op+4)==234))
        return r->calls && r->calls->mark_enemy?r->calls->mark_enemy(r->calls->context,u32(op+4)==223):-1;
    if (op[0]==4 && u32(op+4)==208) {
        if (!r->calls || !r->calls->ai_update) return -1;
        return r->calls->ai_update(r->calls->context);
    }
    if (!r->model || op[0]!=4 || op[4]!=30 || op[5] || op[6] || op[7]) return -1;
    const unsigned offsets[3]={8,10,2}; int32_t arguments[3];
    MessiahScalarScope scope={r->scope->locals,r->scope->globals,r->scope->parameters,
        r->scope->local_count,r->scope->global_count,r->scope->parameter_count};
    for (unsigned i=0;i<3;++i) {
        unsigned raw=u16(op+offsets[i]);
        int signed_word=raw<32768?(int)raw:(int)raw-65536;
        double value;
        if (messiah_scalar_resolve(&scope,op[1],(uint8_t)(1u<<i),(float)signed_word,&value) ||
            !(value>=-2147483648.0 && value<=2147483647.0)) return -1;
        arguments[i]=(int32_t)value;
    }
    return messiah_model_ambient(r->model,arguments[0],arguments[1],arguments[2]);
}
static int condition(void *context,size_t node,int *truth) {
    Runtime *r=context; const uint8_t *n=r->program->records+node*32;
    r->report->fault_command=node; r->report->failure=1;
    if (n[10]&0x88) return -1;
    MessiahScalarScope scope={r->scope->locals,r->scope->globals,r->scope->parameters,
        r->scope->local_count,r->scope->global_count,r->scope->parameter_count};
    double left,right;
    if (messiah_scalar_resolve(&scope,n[10],2,f32(n+12),&right)) return -1;
    if (n[10]&0x11) {
        if (messiah_scalar_resolve(&scope,n[10],1,(float)u16(n+8),&left)) return -1;
    } else {
        if (!(right>=-2147483648.0 && right<=2147483647.0)) return -1;
        unsigned raw=u16(n+8); int16_t id=(int16_t)(raw<32768?(int)raw:(int)raw-65536);
        float value;
        if (numeric_query(r,id,(int32_t)right,&value)) return -1;
        left=value;
        if (messiah_scalar_resolve(&scope,n[10],2,f32(n+12),&right)) return -1;
    }
    if (messiah_scalar_condition(n[2],(float)left,(float)right,truth)) return -1;
    ++r->report->conditions; r->report->failure=0; r->report->fault_command=SIZE_MAX;
    return 0;
}
static int action(void *context,size_t node,int *value) {
    Runtime *r=context; const MessiahCmpCommand *command=r->program->commands+node;
    r->report->fault_command=node; r->report->failure=2;
    int chain_value=1;
    if (command->first_operation>r->program->operation_count ||
        command->operation_count>r->program->operation_count-command->first_operation) return -1;
    for (size_t i=0;i<command->operation_count;++i) {
        size_t index=command->first_operation+i;
        r->report->fault_operation=index;
        MessiahCmpSpan span=r->program->operations[index];
        if (!*r->budget || span.offset>r->size || span.length>r->size-span.offset || span.length<32) return -1;
        --*r->budget;
        const uint8_t *op=r->data+span.offset;
        if (op[0]==32) {
            uint32_t parameters=u32(op+16);
            if (op[1] || parameters>(span.length-32)/6 || span.length-32!=(size_t)parameters*6 ||
                !r->calls || !r->calls->lookup || r->depth>=r->calls->max_call_depth) return -1;
            const MessiahCmpProgram *callee=r->calls->lookup(r->calls->context,(uint16_t)u16(op+4));
            if (!callee) return -1;
            MessiahMutableScalarScope scope=*r->scope;
            scope.parameters=parameters?op+32:NULL; scope.parameter_count=parameters;
            MessiahScalarRun nested;
            int status=run(r->data,r->size,callee,&scope,r->model,r->calls,r->depth+1,chain_value,r->budget,&nested);
            r->report->operations+=nested.operations; r->report->conditions+=nested.conditions;
            if (status) {
                if (r->calls->fault) r->calls->fault(r->calls->context,(uint16_t)u16(op+4),&nested);
                return -1;
            }
            chain_value=nested.value;
        } else if (op[0]==5 || op[0]==44 || op[0]==57 || op[0]==77) { if (sound_operation(r,op,span.length)) return -1; }
        else if (op[0]==23) { if (print_operation(r,op,span.length)) return -1; }
        else if (op[0]==15 || op[0]==16) { if (camera_pair_operation(r,op,span.length)) return -1; }
        else if (op[0]==60) {
            if (!r->calls || !r->calls->camera_sequence ||
                r->calls->camera_sequence(r->calls->context,op,span.length)) return -1;
        }
        else if (op[0]==38) { if (camera_clearance_operation(r,op,span.length)) return -1; }
        else if (op[0]==8) { if (state_operation(r,op,span.length)) return -1; }
        else if (op[0]==9) { if (direction_operation(r,op,span.length)) return -1; }
        else if (op[0]==54 && span.length==32) {
            MessiahScalarScope scope={r->scope->locals,r->scope->globals,r->scope->parameters,
                r->scope->local_count,r->scope->global_count,r->scope->parameter_count};
            uint32_t degrees;
            if (!r->calls || !r->calls->slope || integer_operand(&scope,op[1],1,u32(op+4),&degrees) ||
                r->calls->slope(r->calls->context,(int32_t)degrees,(uint16_t)u16(op+8))) return -1;
        }
        else if (op[0]==18) {
            if (!r->calls || !r->calls->vector_operation ||
                r->calls->vector_operation(r->calls->context,op,span.length,r->scope)) return -1;
        }
        else if (op[0]==12) {
            if (!r->calls || !r->calls->rotation_delta ||
                r->calls->rotation_delta(r->calls->context,op,span.length,r->scope)) return -1;
        }
        else if (op[0]==6) {
            if (!r->calls || !r->calls->animation_velocity ||
                r->calls->animation_velocity(r->calls->context,op,span.length,r->scope)) return -1;
        }
        else if (op[0]==22) {
            if (!r->calls || !r->calls->rotation_scale ||
                r->calls->rotation_scale(r->calls->context,op,span.length,r->scope)) return -1;
        }
        else if (op[0]==2) {
            if (!r->calls || !r->calls->init_actor ||
                r->calls->init_actor(r->calls->context,op,span.length,r->scope)) return -1;
        }
        else if (op[0]==30 || op[0]==61) {
            if (!r->calls || !r->calls->light_operation ||
                r->calls->light_operation(r->calls->context,op,span.length,r->scope)) return -1;
        }
        else if (op[0]==28) { if (set_frame_operation(r,op,span.length)) return -1; }
        else if (op[0]==7) { if (spawn_action_operation(r,op,span.length)) return -1; }
        else if (op[0]==50) { if (actor_flag_operation(r,op,span.length)) return -1; }
        else if (op[0]==4) { if (model_operation(r,op)) return -1; }
        else if (op[0]==17 && u16(op+10)==31) {
            if (!r->calls || !r->calls->scalar_random ||
                r->calls->scalar_random(r->calls->context,op,span.length,r->scope)) return -1;
        }
        else if (op[0]==17 && u16(op+10)==9) { if (query_assignment(r,op)) return -1; }
        else if (messiah_scalar_operation(op,span.length,r->scope)) return -1;
        ++r->report->operations;
    }
    *value=chain_value; r->report->failure=0;
    r->report->fault_command=r->report->fault_operation=SIZE_MAX;
    return 0;
}
static int run(const uint8_t *data,size_t size,const MessiahCmpProgram *program,
               MessiahMutableScalarScope *scope,MessiahModelState *model,const MessiahScriptCalls *calls,
               unsigned depth,int initial,size_t *budget,MessiahScalarRun *report) {
    if (!report) return -1;
    *report=(MessiahScalarRun){0,0,SIZE_MAX,SIZE_MAX,initial,3,SIZE_MAX};
    if (!data || !scope || !budget || !program || program->command_count>SIZE_MAX/32 ||
        program->command_count>program->command_capacity || program->operation_count>program->operation_capacity ||
        (program->command_count && (!program->records || !program->links || !program->commands)) ||
        (program->operation_count && !program->operations)) return -1;
    Runtime runtime={data,size,program,scope,budget,report,model,calls,depth}; report->failure=0;
    int status=messiah_program_run(program->records,program->command_count*32,program->links,
        program->command_count?0:SIZE_MAX,0,budget,&runtime,condition,action,&report->value,&report->returned);
    if (status && !report->failure) report->failure=3;
    return status;
}
int messiah_run_script_calls(const uint8_t *data,size_t size,const MessiahCmpProgram *program,
                             MessiahMutableScalarScope *scope,MessiahModelState *model,
                             const MessiahScriptCalls *calls,size_t *budget,MessiahScalarRun *report) {
    if (calls && (!calls->max_call_depth || calls->max_call_depth>64)) {
        if (report) *report=(MessiahScalarRun){0,0,SIZE_MAX,SIZE_MAX,1,3,SIZE_MAX};
        return -1;
    }
    return run(data,size,program,scope,model,calls,0,1,budget,report);
}
int messiah_run_script(const uint8_t *data,size_t size,const MessiahCmpProgram *program,
                       MessiahMutableScalarScope *scope,MessiahModelState *model,
                       size_t *budget,MessiahScalarRun *report) {
    return messiah_run_script_calls(data,size,program,scope,model,NULL,budget,report);
}
int messiah_run_scalar(const uint8_t *data,size_t size,const MessiahCmpProgram *program,
                       MessiahMutableScalarScope *scope,size_t *budget,MessiahScalarRun *report) {
    return messiah_run_script(data,size,program,scope,NULL,budget,report);
}

int messiah_script_spawn_request(const uint8_t *op,size_t size,const MessiahScalarScope *scope,
    const float extra[3],const float matrix[12],uint8_t is_player,uint8_t override,
    int32_t view_mode,MessiahScriptSpawnRequest *out) {
    if (!op || size!=32 || op[0]!=1 || !extra || !out) return -1;
    MessiahScriptSpawnRequest next={0};float offsets[3];unsigned at[3]={4,12,16};
    for (unsigned i=0;i<3;++i) {
        double value;
        if (messiah_scalar_resolve(scope,op[1],(uint8_t)(2u<<i),f32(op+at[i]),&value)) return -1;
        offsets[i]=(float)value;
    }
    for (unsigned i=0;i<3;++i) {
        if (!isfinite(extra[i])) return -1;
        next.position[i]=(float)((long double)offsets[i]+extra[i]);
        if (!isfinite(next.position[i])) return -1;
    }
    if (!u16(op+10) && !(is_player && (override || view_mode>=0)))
        if (messiah_collision_transform(next.position,matrix,1,next.position)) return -1;
    unsigned raw=u16(op+2);int32_t id=raw<32768?(int32_t)raw:(int32_t)raw-65536;uint32_t bits;
    if (integer_operand(scope,op[1],1,(uint32_t)id,&bits)) return -1;
    next.actor_id=bits<UINT32_C(0x80000000)?(int32_t)bits:(int32_t)((int64_t)bits-INT64_C(4294967296));
    next.attach=u16(op+8)!=0;*out=next;return 0;
}
