#include "messiah_vector.h"
#include "messiah_particle.h"
#include <string.h>
#include <math.h>
static unsigned word(const uint8_t *p) { return p[0]|(unsigned)p[1]<<8; }
static float real(const uint8_t *p) {
    uint32_t bits=p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
    float f;memcpy(&f,&bits,4);return f;
}
static uint32_t dword(const uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static int32_t signed_dword(uint32_t value) {
    return value<UINT32_C(0x80000000)?(int32_t)value:(int32_t)((int64_t)value-INT64_C(4294967296));
}
static uint32_t script_integer_bits(double value) {
    /* Original4600a4 integer conversion, including masked x86 shifts. */
    uint64_t bits;memcpy(&bits,&value,8);
    uint32_t high=(uint32_t)(bits>>32),low=(uint32_t)bits,result=0;
    unsigned exponent=(high>>20)&0x7ff;
    if (exponent>0x3fe) {
        result=((high<<11)|(low>>21)|UINT32_C(0x80000000))>>((0x41e - exponent)&31);
        if (high&UINT32_C(0x80000000)) result=0-result;
    }
    return result;
}
static int resolve(MessiahActorVariables *locals,MessiahActorVariables *globals,
    const uint8_t *parameters,size_t count,uint8_t flags,unsigned selector,
    size_t index,MessiahActorVariables **owner,size_t *resolved) {
    unsigned mask=selector<<4;int global=!!(flags&mask);
    if (!global && parameters) {
        if (count>SIZE_MAX/6 || index>=count) return -1;
        const uint8_t *p=parameters+index*6;
        unsigned kind=word(p);float mapped=real(p+2);
        if (!kind || !(mapped>=0) || mapped>65535) return -1;
        index=(size_t)mapped;global=!!(kind&mask);
    }
    MessiahActorVariables *v=global?globals:locals;
    if (!v || !v->data || v->size>v->capacity || v->count>v->size/8 || index>=v->count) return -1;
    *owner=v;*resolved=index;return 0;
}
int messiah_script_init_actor_decode(const uint8_t *op,size_t size,
    MessiahActorVariables *locals,MessiahActorVariables *globals,
    const uint8_t *parameters,size_t parameter_count,MessiahScriptInitActor *out) {
    if (!op || size<32 || op[0]!=2 || op[1]==255 || !out) return -1;
    MessiahScriptInitActor next={0};
    size_t length=dword(op+12);
    if ((op[1]&0x88)==0x88) {
        if (length!=size-32) return -1;
        if (length) {
            const uint8_t *end=memchr(op+32,0,length);
            if (!end) return -1;
            next.scene_name=op+32;next.scene_length=(size_t)(end-(op+32));
        }
    } else if (size!=32 || length) return -1;
    if ((locals && (locals->size>locals->capacity || locals->count>locals->size/8)) ||
        (globals && (globals->size>globals->capacity || globals->count>globals->size/8))) return -1;
    next.startup=(dword(op+4)&UINT32_C(0x80000000))!=0;
    next.has_script=word(op+10)!=0;next.script=signed_dword(dword(op+16));
    MessiahActorVariables *owner;size_t index;uint8_t *payload;
    if (resolve(locals,globals,parameters,parameter_count,op[1],2,word(op+8),&owner,&index) ||
        messiah_actor_variable_vector(owner,index,&payload)) return -1;
    for (unsigned i=0;i<3;++i) {
        next.angles[i]=real(payload+i*4);
        if (!isfinite(next.angles[i])) return -1;
    }
    MessiahScalarScope scope={locals?locals->data:NULL,globals?globals->data:NULL,parameters,
        locals?locals->count:0,globals?globals->count:0,parameter_count};
    unsigned raw=word(op+2);int actor=raw<32768?(int)raw:(int)raw-65536;double value;
    if (messiah_scalar_resolve(&scope,op[1],4,(float)actor,&value)) return -1;
    uint64_t bits;memcpy(&bits,&value,8);
    uint32_t high=(uint32_t)(bits>>32),low=(uint32_t)bits,result=0;
    unsigned exponent=(high>>20)&0x7ff;
    if (exponent>0x3fe) {
        result=((high<<11)|(low>>21)|UINT32_C(0x80000000))>>((0x41e - exponent)&31);
        if (high&UINT32_C(0x80000000)) result=0-result;
    }
    next.actor_id=signed_dword(result);
    if (!next.startup) {
        if (resolve(locals,globals,parameters,parameter_count,op[1],1,word(op+4),&owner,&index) ||
            messiah_actor_variable_vector(owner,index,&payload)) return -1;
        for (unsigned i=0;i<3;++i) {
            next.position[i]=real(payload+i*4);
            if (!isfinite(next.position[i])) return -1;
        }
    }
    *out=next;return 0;
}
int messiah_script_init_actor_operation(void *context,const uint8_t *op,size_t size,
    const MessiahMutableScalarScope *scope) {
    MessiahScriptInitActorContext *c=context;
    if (!c || !scope || scope->locals!=(c->locals?c->locals->data:NULL) ||
        scope->globals!=(c->globals?c->globals->data:NULL) ||
        scope->local_count!=(c->locals?c->locals->count:0) ||
        scope->global_count!=(c->globals?c->globals->count:0)) return -1;
    MessiahScriptInitActor next;
    if (messiah_script_init_actor_decode(op,size,c->locals,c->globals,scope->parameters,scope->parameter_count,&next)) return -1;
    MessiahActorVariables *owner;size_t index;uint8_t *payload;
    if (resolve(c->locals,c->globals,scope->parameters,scope->parameter_count,op[1],2,word(op+8),&owner,&index) ||
        messiah_actor_variable_vector(owner,index,&payload)) return -1;
    float new_y=(float)((long double)next.angles[1]-2048.0L);
    if (!isfinite(new_y)) return -1;
    if (next.startup) {
        if (!c->startup || c->startup(c->context,next.actor_id,next.angles)) return -1;
    } else {
        uint32_t scene=c->current_scene;
        if (next.scene_name && (!c->scene_lookup ||
            c->scene_lookup(c->context,next.scene_name,next.scene_length,&scene))) return -1;
        int result=messiah_actor_pending_create(c->pending,1,next.actor_id,next.position,next.angles,
            NULL,scene,next.has_script,next.script);
        if (result) return result;
    }
    memcpy(payload+4,&new_y,4);return 0;
}
int messiah_script_particle_decode(const uint8_t *op,size_t size,
    MessiahActorVariables *locals,MessiahActorVariables *globals,
    const uint8_t *parameters,size_t count,MessiahScriptParticle *out) {
    if (!op || size!=32 || op[0]!=29 || op[1]==255 || !out ||
        (locals && (locals->size>locals->capacity || locals->count>locals->size/8)) ||
        (globals && (globals->size>globals->capacity || globals->count>globals->size/8))) return -1;
    MessiahScriptParticle next={0};next.template_index=dword(op+4);next.mode=op[16];
    unsigned selector=word(op+8);
    next.transform_selector=(int16_t)(selector<32768?(int)selector:(int)selector-65536);
    for (unsigned i=0;i<2;++i) {
        MessiahActorVariables *owner;size_t index;uint8_t *payload;
        if (resolve(locals,globals,parameters,count,op[1],1u<<i,word(op+(i?2:10)),&owner,&index) ||
            messiah_actor_variable_vector(owner,index,&payload)) return -1;
        memcpy(next.vectors[i],payload,12);
    }
    MessiahScalarScope scope={locals?locals->data:NULL,globals?globals->data:NULL,parameters,
        locals?locals->count:0,globals?globals->count:0,count};
    double value;
    if (messiah_scalar_resolve(&scope,op[1],4,(float)signed_dword(dword(op+12)),&value)) return -1;
    next.override_value=signed_dword(script_integer_bits(value));*out=next;return 0;
}
int messiah_script_light_decode(const uint8_t *op,size_t size,
    MessiahActorVariables *locals,MessiahActorVariables *globals,
    const uint8_t *parameters,size_t parameter_count,MessiahScriptLight *out) {
    if (!op || size!=32 || op[0]!=30 || op[1]==255 || !out) return -1;
    MessiahScriptLight next={0};
    next.template_index=(uint32_t)op[4]|(uint32_t)op[5]<<8|(uint32_t)op[6]<<16|(uint32_t)op[7]<<24;
    next.selector=real(op+12);
    float *vectors[3]={next.position,next.color,next.direction};
    unsigned offsets[3]={8,10,2};
    for (unsigned i=0;i<3;++i) {
        MessiahActorVariables *owner;size_t index;uint8_t *payload;
        if (resolve(locals,globals,parameters,parameter_count,op[1],1u<<i,word(op+offsets[i]),&owner,&index) ||
            messiah_actor_variable_vector(owner,index,&payload)) return -1;
        for (unsigned j=0;j<3;++j) {
            vectors[i][j]=real(payload+j*4);
            if (!isfinite(vectors[i][j])) return -1;
        }
    }
    MessiahScalarScope scope={locals?locals->data:NULL,globals?globals->data:NULL,parameters,
        locals?locals->count:0,globals?globals->count:0,parameter_count};
    /* Validate descriptor spans also when only the radius uses one table. */
    if ((locals && (locals->size>locals->capacity || locals->count>locals->size/8)) ||
        (globals && (globals->size>globals->capacity || globals->count>globals->size/8))) return -1;
    double radius;
    if (messiah_scalar_resolve(&scope,op[1],8,real(op+16),&radius)) return -1;
    next.radius=(float)radius;
    if (!isfinite(next.selector) || !isfinite(next.radius)) return -1;
    *out=next;return 0;
}
int messiah_script_light_operation(void *context,const uint8_t *op,size_t size,
    const MessiahMutableScalarScope *active_scope) {
    MessiahScriptLightContext *c=context;
    if (!c || !active_scope || !c->next_id ||
        active_scope->locals!=(c->locals?c->locals->data:NULL) ||
        active_scope->globals!=(c->globals?c->globals->data:NULL) ||
        active_scope->local_count!=(c->locals?c->locals->count:0) ||
        active_scope->global_count!=(c->globals?c->globals->count:0)) return -1;
    if (size==32 && op && op[0]==61) {
        /* 45da70 / 460e90: first matching template ID and live XYZ. */
        MessiahActorVariables *owner;size_t index;uint8_t *payload;
        MessiahScalarScope scope={active_scope->locals,active_scope->globals,active_scope->parameters,
            active_scope->local_count,active_scope->global_count,active_scope->parameter_count};
        double duration;
        if (resolve(c->locals,c->globals,scope.parameters,scope.parameter_count,op[1],2,word(op+8),&owner,&index) ||
            messiah_actor_variable_vector(owner,index,&payload) ||
            messiah_scalar_resolve(&scope,op[1],4,real(op+16),&duration) || !isfinite(duration) ||
            !c->registry || !c->templates || c->registry->count>c->registry->capacity ||
            (c->registry->count && !c->registry->entries)) return -1;
        if (c->registry->count>c->budget) return -2;
        for (size_t i=0;i<c->registry->count;++i) {
            MessiahLightEntry *entry=c->registry->entries+i;
            if (entry->template_index>=c->template_bytes/103) return -1;
            if (dword(c->templates+entry->template_index*103+4)!=dword(op+4)) continue;
            const float *at=entry->runtime.light.position;
            if (at[0]!=real(payload) || at[1]!=real(payload+4) || at[2]!=real(payload+8)) continue;
            if (duration==0) {
                --c->registry->count;
                memmove(entry,entry+1,(c->registry->count-i)*sizeof *entry);
            } else {
                entry->runtime.factor=0;
                entry->runtime.remaining=entry->runtime.total=script_integer_bits(duration);
            }
            break;
        }
        return 0;
    }
    MessiahScriptLight light;
    if (messiah_script_light_decode(op,size,c->locals,c->globals,active_scope->parameters,
        active_scope->parameter_count,&light)) return -1;
    float color[4]={light.color[0],light.color[1],light.color[2],0};
    int rc=messiah_light_spawn(c->registry,c->templates,c->template_bytes,light.template_index,
        c->next_id,c->owner,light.selector,c->gate,c->actor_position,light.position,c->bones,
        c->bone_count,color,light.direction,light.radius,c->budget);
    if (!rc) ++c->next_id;
    return rc==1?0:rc;
}
typedef int (*VectorPayload)(void *,MessiahActorVariables *,size_t,uint8_t **);
static int vector_operation_resolved(const uint8_t *op,size_t size,
    MessiahActorVariables *locals,MessiahActorVariables *globals,
    const uint8_t *parameters,size_t count,const MessiahActorPosition *position,
    VectorPayload payload,void *context) {
    if (!op || size<32 || op[0]!=18 || op[1]==255) return -1;
    unsigned code=word(op+10);
    if (size!=(code==8?56u:32u)) return -1;
    int adjust_component=code>=51 && code<=56;
    if (!adjust_component && code!=8 && code!=10 && code!=11 && code!=12 && code!=32 && code!=33 && code!=41 && code!=15 && (code<25 || code>30)) return -1;
    MessiahActorVariables *source;size_t index;uint8_t *vector;
    if (resolve(locals,globals,parameters,count,op[1],1,word(op+8),&source,&index) ||
        payload(context,source,index,&vector)) return -1;
    if (code==8) {
        /* Original45a150 copies the loader-relocated inline payload as bits.
         * Serialized+12 is an obsolete pointer, never a native address. */
        for (unsigned i=0;i<3;++i) memmove(vector+i*4,op+32+i*4,4);
        return 0;
    }
    if (adjust_component || (code>=28 && code<=30)) {
        if ((locals && (locals->size>locals->capacity || locals->count>locals->size/8)) ||
            (globals && (globals->size>globals->capacity || globals->count>globals->size/8))) return -1;
        MessiahScalarScope scope={locals?locals->data:NULL,globals?globals->data:NULL,parameters,
            locals?locals->count:0,globals?globals->count:0,count};
        double value;
        if (messiah_scalar_resolve(&scope,op[1],2,real(op+4),&value)) return -1;
        unsigned axis=adjust_component?(code-51)%3:code-28;
        uint8_t *dest=vector+4*axis;
        float component=(float)value;
        if (adjust_component) {
            long double previous=real(dest);
            component=(float)(code<54?previous-value:previous+value);
        }
        memcpy(dest,&component,4);
        return 0;
    }
    if (code==41) {
        MessiahScalarScope scope={locals?locals->data:NULL,globals?globals->data:NULL,parameters,
            locals?locals->count:0,globals?globals->count:0,count};
        double degrees;
        if (messiah_scalar_resolve(&scope,op[1],2,real(op+4),&degrees)) return -1;
        long double radians=(long double)degrees*0x1.1df46cp-6f;
        long double cosine,sine;
#if defined(__i386__) || defined(__x86_64__)
        __asm__("fcos" : "=t"(cosine) : "0"(radians));
        __asm__("fsin" : "=t"(sine) : "0"((long double)(double)radians));
#else
        cosine=cosl(radians);sine=sinl((double)radians);
#endif
        cosine=(double)cosine;
        long double x=real(vector),z=real(vector+8);
        float rx=(float)(cosine*x-sine*z),rz=(float)(sine*x+cosine*z);
        memcpy(vector,&rx,4);memcpy(vector+8,&rz,4);
        return 0;
    }
    if (code==33) {
        if ((locals && (locals->size>locals->capacity || locals->count>locals->size/8)) ||
            (globals && (globals->size>globals->capacity || globals->count>globals->size/8))) return -1;
        MessiahScalarScope scope={locals?locals->data:NULL,globals?globals->data:NULL,parameters,
            locals?locals->count:0,globals?globals->count:0,count};
        unsigned raw=word(op+2);int angle=raw<32768?(int)raw:(int)raw-65536;
        double value,length;
        if (messiah_scalar_resolve(&scope,op[1],2,(float)angle,&value)) return -1;
        /* 45a6d4 rounds radians to double before resolving the magnitude. */
        double radians=(double)((long double)value*0x1.921fb54442eeap-10);
        if (messiah_scalar_resolve(&scope,op[1],4,real(op+4),&length)) return -1;
        long double sine,cosine;
#if defined(__i386__) || defined(__x86_64__)
        __asm__("fsin" : "=t"(sine) : "0"((long double)radians));
        __asm__("fcos" : "=t"(cosine) : "0"((long double)radians));
#else
        sine=sinl(radians);cosine=cosl(radians);
#endif
        float x=(float)(-sine*length),z=(float)(cosine*length),y=0;
        memcpy(vector,&x,4);memcpy(vector+8,&z,4);memcpy(vector+4,&y,4);
        return 0;
    }
    if (code==10 || code==11 || code==12 || code==32) {
        MessiahActorVariables *other;size_t other_index;uint8_t *input;
        if (resolve(locals,globals,parameters,count,op[1],2,word(op+2),&other,&other_index) ||
            payload(context,other,other_index,&input)) return -1;
        /* Original reads/writes components sequentially, including overlaps. */
        for (unsigned i=0;i<3;++i) {
            if (code==32) {uint8_t bits[4];memcpy(bits,input+i*4,4);memcpy(vector+i*4,bits,4);}
            else {
                long double from=real(input+i*4), to=real(vector+i*4);
                float value;
                if (code==12) value=(float)(from*to);
                else if (code==11) value=(float)(to-from);
                else value=(float)(from+to);
                memcpy(vector+i*4,&value,4);
            }
        }
        return 0;
    }
    if (code==15) {
        if (!position || !(position->valid&1)) return -1;
        memcpy(vector,position->positions[0],12);return 0;
    }
    MessiahActorVariables *destination;size_t target;
    if (resolve(locals,globals,parameters,count,op[1],2,word(op+4),&destination,&target)) return -1;
    uint8_t *entry=destination->data+target*8;
    if (entry[2]!=1 && entry[2]!=4) return -1;
    memmove(entry+4,vector+(code-25)*4,4);return 0;
}

static int actor_vector_payload(void *context,MessiahActorVariables *owner,size_t index,uint8_t **out) {
    (void)context;return messiah_actor_variable_vector(owner,index,out);
}
int messiah_vector_operation(const uint8_t *op,size_t size,
    MessiahActorVariables *locals,MessiahActorVariables *globals,
    const uint8_t *parameters,size_t count,const MessiahActorPosition *position) {
    return vector_operation_resolved(op,size,locals,globals,parameters,count,position,actor_vector_payload,NULL);
}
int messiah_actor_vector_operation(const uint8_t *op,size_t size,
    MessiahActorVariables *locals,MessiahActorVariables *globals,const uint8_t *parameters,
    size_t count,const MessiahActorPosition *position,uint32_t flags) {
    if (!op || size<32 || op[0]!=18 || word(op+10)!=40)
        return messiah_vector_operation(op,size,locals,globals,parameters,count,position);
    MessiahActorVariables *owner;size_t index;uint8_t *vector;
    if (size!=32 || op[1]==255 ||
        resolve(locals,globals,parameters,count,op[1],1,word(op+8),&owner,&index) ||
        messiah_actor_variable_vector(owner,index,&vector)) return -1;
    /* Original 45a7e0, direction bits at actor+8. Forward and left
     * take precedence when both opposing keys are held. */
    float speed[3]={0};
    if (flags&8) speed[2]=(flags&128)?-.4f:-1.f;
    else if (flags&16) speed[2]=(flags&128)?.2f:.5f;
    if (flags&32) speed[0]=(flags&128)?-.5f:-1.f;
    else if (flags&64) speed[0]=(flags&128)?.5f:1.f;
    memcpy(vector,speed,sizeof speed);
    return 0;
}
typedef struct { MessiahActorVariables *locals;MessiahParticleScriptState *state; } ParticleVectors;
static int particle_vector_payload(void *context,MessiahActorVariables *owner,size_t index,uint8_t **out) {
    ParticleVectors *vectors=context;
    return owner==vectors->locals?messiah_particle_script_vector(vectors->state,index,out):
        messiah_actor_variable_vector(owner,index,out);
}
int messiah_particle_vector_operation(void *context,const uint8_t *op,size_t size,
    const MessiahMutableScalarScope *scope) {
    MessiahParticleVectorContext *c=context;
    uint8_t *table;size_t count,ordinal;
    if (!c || !scope || messiah_particle_script_table(c->state,&table,&count,&ordinal) ||
        scope->locals!=table || scope->local_count!=count ||
        scope->globals!=(c->globals?c->globals->data:NULL) ||
        scope->global_count!=(c->globals?c->globals->count:0)) return -1;
    MessiahActorVariables locals={table,count*8,count,count*8};
    ParticleVectors vectors={&locals,c->state};
    return vector_operation_resolved(op,size,&locals,c->globals,scope->parameters,
        scope->parameter_count,c->position,particle_vector_payload,&vectors);
}
