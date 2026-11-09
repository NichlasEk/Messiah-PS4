#include "messiah_3dx.h"
#include "messiah_collision.h"
#include <float.h>
#include <math.h>
#include <string.h>
static uint32_t read32(const uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static float read_float(const uint8_t *p) {
    uint32_t bits=read32(p); float value;
    memcpy(&value,&bits,4); return value;
}
int messiah_3dx_collision_prepare(const Messiah3dx *view,uint32_t mesh,uint16_t leaf,
                                 Messiah3dxCollisionPolygon *out) {
    Messiah3dxCollisionPolygon polygon;
    const uint8_t *object;
    size_t offset;
    if (!out || messiah_3dx_collision_polygon(view,mesh,leaf,&polygon)) return -1;
    offset=view->meshes[mesh].object_offset;
    if (offset>view->size || view->size-offset<248) return -1;
    object=view->data+offset;
    if (read32(object+204)&UINT32_C(0x200000)) {
        for (unsigned j=0;j<3;++j) {
            float translation=read_float(object+16+j*4);
            if (!isfinite(translation)) return -1;
            for (unsigned i=0;i<polygon.corners;++i) {
                long double value=(long double)translation+polygon.vertices[i][j];
                if (fabsl(value)>FLT_MAX) return -1;
                polygon.vertices[i][j]=(float)value;
            }
        }
    } else {
        float matrix[12];
        for (unsigned i=0;i<12;++i) matrix[i]=read_float(object+48+i*4);
        for (unsigned i=0;i<polygon.corners;++i)
            if (messiah_collision_transform(polygon.vertices[i],matrix,1,polygon.vertices[i])) return -1;
        if (messiah_collision_transform(polygon.normal,matrix,0,polygon.normal)) return -1;
    }
    *out=polygon;
    return 0;
}
