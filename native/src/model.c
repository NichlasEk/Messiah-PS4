#include "messiah_model.h"
#ifdef __FAST_MATH__
#error "ModelAmbient requires original floating-point comparisons"
#endif
static long double add1000(int32_t value) {
    uint32_t bits=(uint32_t)value+1000u;
    return bits<UINT32_C(0x80000000)?(long double)bits:(long double)bits-4294967296.0L;
}
int messiah_model_ambient(MessiahModelState *model,int32_t red,int32_t green,int32_t blue) {
    if (!model) return -1;
    const int32_t input[3]={red,green,blue};
    if (red>0) {
        const float factor=1.0f/255.0f;
        for (unsigned i=0;i<3;++i) model->ambient[i]=(float)((long double)input[i]*factor);
    } else {
        for (unsigned i=0;i<3;++i) if (0.3 >= (double)model->ambient[i]) return 0;
        const float factor=0.001f;
        for (unsigned i=0;i<3;++i)
            model->ambient[i]=(float)(((long double)model->ambient[i]*factor)*add1000(input[i]));
    }
    return 0;
}

#include "messiah_collision.h"
#include <string.h>
int messiah_model_rotations_scale(MessiahModelRotations *r,const uint8_t *op,
    size_t size,const MessiahScalarScope *scope,size_t budget) {
    if (!r || !op || size!=32 || op[0]!=22 || r->count>r->capacity || (r->count && !r->entries)) return -1;
    if (!r->count) return 0;
    unsigned raw=op[2]|(unsigned)op[3]<<8;double node;
    if (messiah_scalar_resolve(scope,op[1],2,(float)(raw<32768?(int)raw:(int)raw-65536),&node)) return -1;
    uint64_t bits;memcpy(&bits,&node,8);uint32_t hi=(uint32_t)(bits>>32),lo=(uint32_t)bits,id=0;
    unsigned exponent=(hi>>20)&0x7ff;
    if (exponent>0x3fe) {
        id=((hi<<11)|(lo>>21)|UINT32_C(0x80000000))>>((0x41e - exponent)&31);
        if (hi&UINT32_C(0x80000000)) id=0-id;
    }
    for (size_t i=0;i<r->count;++i) {
        if (!budget--) return -2;
        if (r->entries[i].node!=id) continue;
        float raw_factor;memcpy(&raw_factor,op+4,4);double factor;
        if (messiah_scalar_resolve(scope,op[1],1,raw_factor,&factor)) return -1;
        MessiahModelRotation next=r->entries[i];
        for (unsigned j=0;j<3;++j) next.angles[j]=(float)((long double)next.angles[j]*factor);
        if (messiah_collision_rotation(next.angles,next.matrix)) return -1;
        if (next.angles[0]<1 && next.angles[1]<1 && next.angles[2]<1 &&
            next.angles[0]>-1 && next.angles[1]>-1 && next.angles[2]>-1) {
            memmove(r->entries+i,r->entries+i+1,(r->count-i-1)*sizeof *r->entries);--r->count;
        } else r->entries[i]=next;
        return 0;
    }
    return 0;
}

int messiah_model_effect23(uint16_t *flags,float *value,const uint8_t *op,
    size_t size,const MessiahScalarScope *scope) {
    if (!flags || !value || !op || size!=32 || op[0]!=4 || op[4]!=23 || op[5] || op[6] || op[7]) return -1;
    *flags=0x84d2;
    unsigned raw=op[8]|(unsigned)op[9]<<8;
    int32_t input=raw<32768?(int32_t)raw:(int32_t)raw-65536;double resolved;
    if (messiah_scalar_resolve(scope,op[1],1,(float)input,&resolved)) return -1;
    *value=(float)resolved;return 0;
}
