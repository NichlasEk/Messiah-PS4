#include "messiah_collision.h"
#include <float.h>
#include <math.h>
#include <string.h>

int messiah_collision_face(MessiahCollisionSweep *sweep,MessiahCollisionFace *face,
    uint32_t object,int has_special_state,const uint8_t metadata[68],
    const float vertices[4][3],unsigned corners,const float normal[3]) {
    MessiahCollisionSweep updated;
    MessiahCollisionFace contact;
    MessiahCollisionCandidate candidate;
    float distances[2]; double edges[4]; int result;
    if (!sweep || !face || !metadata || !vertices || !normal ||
        (corners!=3 && corners!=4)) return -1;
    if ((metadata[6]==255 && metadata[7]==255)!=(corners==3)) return -1;
    result=messiah_collision_plane_gate(sweep->start,sweep->end,vertices[0],normal,
                                       sweep->radius,distances);
    if (result!=1) return result;
    result=messiah_collision_candidate(distances,sweep->radius,sweep->lower,sweep->upper,
        sweep->scale,sweep->start,sweep->direction,normal,&candidate);
    if (result!=1) return result;
    result=messiah_collision_contains(vertices,corners,normal,candidate.point,edges);
    if (result!=1) return result;
    if (fabs(candidate.fraction)>FLT_MAX) return -1;
    updated=*sweep; contact=*face;
    updated.upper=(float)candidate.fraction;
    updated.response_marker=0;
    for (unsigned i=0;i<3;++i) updated.normal[i]=normal[i];
    for (unsigned i=0;i<corners;++i) {
        if (!isfinite(edges[i]) || fabs(edges[i])>FLT_MAX) return -1;
        contact.edges[i]=(float)edges[i];
    }
    contact.object=object;
    if (has_special_state) contact.special_object=object;
    contact.corners=corners;
    memcpy(contact.metadata,metadata,68);
    *sweep=updated; *face=contact;
    return 1;
}

int messiah_collision_polygon_contact(MessiahCollisionSweep *sweep,
    MessiahCollisionFace *face,MessiahCollisionAssociation *association,
    const MessiahCollisionAssociation *candidate,int special,uint8_t mode,
    const uint8_t metadata[68],const float vertices[4][3],unsigned corners,
    const float normal[3],const float center[3],float sphere_radius,float response_scale) {
    MessiahCollisionSweep tentative;
    MessiahCollisionFace contact;
    MessiahCollisionAssociation tokens;
    int hit,result;
    if (!sweep || !face || !association || !candidate) return -1;
    tentative=*sweep;contact=*face;tokens=*candidate;
    hit=messiah_collision_face(&tentative,&contact,tokens.object,special,metadata,vertices,corners,normal);
    if (hit<0) return hit;
    if (mode) {
        result=messiah_collision_boundary(&tentative,&contact,tokens.object,special,
            vertices,corners,normal,center,sphere_radius,response_scale);
        if (result<0) return result;
        hit|=result;
    }
    if (hit) { *sweep=tentative;*face=contact;*association=tokens; }
    return hit;
}
