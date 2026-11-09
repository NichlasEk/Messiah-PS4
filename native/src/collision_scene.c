#include "messiah_scene_collision.h"
#include <string.h>

int messiah_scene_material_face(const Messiah3dx *view,uint32_t mesh,uint16_t leaf,
    uint32_t object,int32_t query_kind,uint8_t mode,
    MessiahCollisionSweep *sweep,MessiahCollisionFace *face) {
    Messiah3dxCollisionPolygon polygon;
    if (!sweep || !face || messiah_3dx_collision_polygon(view,mesh,leaf,&polygon) ||
        !view->textures || polygon.material<0 || (uint32_t)polygon.material>=view->texture_count) return -1;
    if (!messiah_collision_material_allows(view->textures[polygon.material].properties,query_kind,mode)) return 0;
    return messiah_scene_face(view,mesh,leaf,object,sweep,face);
}

int messiah_scene_face(const Messiah3dx *view,uint32_t mesh,uint16_t leaf,
    uint32_t object,MessiahCollisionSweep *sweep,MessiahCollisionFace *face) {
    Messiah3dxCollisionPolygon polygon;
    const MessiahMesh *m;
    uint8_t metadata[68]={0};
    const uint8_t *record,*special;
    if (!sweep || !face || messiah_3dx_collision_prepare(view,mesh,leaf,&polygon)) return -1;
    m=&view->meshes[mesh];
    /* prepare validated object and selected polygon spans. */
    if (polygon.corners==4) {
        record=view->data+m->quad_offset+((size_t)leaf-m->triangles)*68;
        memcpy(metadata,record,68);
    } else {
        record=view->data+m->triangle_offset+(size_t)leaf*55;
        memcpy(metadata,record,6);
        metadata[6]=metadata[7]=255;
        memcpy(metadata+56,record+43,12);
    }
    special=view->data+m->object_offset+0xe4;
    return messiah_collision_face(sweep,face,object,
        special[0] || special[1] || special[2] || special[3],metadata,
        polygon.vertices,polygon.corners,polygon.normal);
}
