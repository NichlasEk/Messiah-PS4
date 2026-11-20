#ifndef PLAY_WALL_BULB_H
#define PLAY_WALL_BULB_H
#include "messiah_3dx.h"
#include <string.h>

/* 483670 compares both the object and its vertices against the expanded radius.
 * Vertex distance is measured before the object's rotation is applied. */
static inline float wall_mesh_radius(const Messiah3dx *scene,const MessiahMesh *mesh) {
    float radius;
    memcpy(&radius,scene->data+mesh->object_offset+44,sizeof radius);
    return radius;
}

static inline int wall_bulb_vertex(const float bulb[4],const Messiah3dx *scene,
                                   unsigned mesh_id,unsigned vertex,float position[3]) {
    const MessiahMesh *mesh=scene->meshes+mesh_id;
    double radius=bulb[3]+wall_mesh_radius(scene,mesh);
    double delta[3],origin2=0,distance2=0;
    float local[3];
    memcpy(local,scene->data+mesh->vertex_offset+12*(size_t)vertex,sizeof local);
    for (unsigned j=0;j<3;++j) {
        double origin=(double)mesh->position[j]-bulb[j];
        origin2+=origin*origin;
        delta[j]=origin+local[j];
        distance2+=delta[j]*delta[j];
    }
    if (origin2>radius*radius || distance2>=radius*radius || distance2==0) return 0;
    double scale=15.0*bulb[3]/distance2;
    for (unsigned j=0;j<3;++j)
        position[j]+=(float)(scale*(delta[0]*mesh->matrix[j]+delta[1]*mesh->matrix[3+j]+delta[2]*mesh->matrix[6+j]));
    return 1;
}
#endif
