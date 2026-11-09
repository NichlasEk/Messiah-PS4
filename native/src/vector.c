#include "messiah_vector.h"
#include <string.h>
static unsigned word(const uint8_t *p) { return p[0]|(unsigned)p[1]<<8; }
static float real(const uint8_t *p) {
    uint32_t bits=p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
    float f;memcpy(&f,&bits,4);return f;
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
int messiah_vector_operation(const uint8_t *op,size_t size,
    MessiahActorVariables *locals,MessiahActorVariables *globals,
    const uint8_t *parameters,size_t count,const MessiahActorPosition *position) {
    if (!op || size!=32 || op[0]!=18 || op[1]==255) return -1;
    unsigned code=word(op+10);
    if (code!=15 && (code<25 || code>27)) return -1;
    MessiahActorVariables *source;size_t index;uint8_t *vector;
    if (resolve(locals,globals,parameters,count,op[1],1,word(op+8),&source,&index) ||
        messiah_actor_variable_vector(source,index,&vector)) return -1;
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
