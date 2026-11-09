#include "messiah_interaction.h"
#include <math.h>
int messiah_interaction_select(const MessiahInteractionCandidate *candidates,size_t count,
    uint64_t observer,uint64_t excluded,const float position[3],const float matrix[12],
    uint32_t ai_class,uint8_t is_player,int16_t mask,size_t budget,
    MessiahInteractionSelection *out) {
    if (!out || !position || !matrix || (count && !candidates)) return -1;
    if (count>budget) return -2;
    for (unsigned i=0;i<3;++i) if (!isfinite(position[i])) return -1;
    for (unsigned i=0;i<9;++i) if (!isfinite(matrix[i])) return -1;
    long double height=mask==160?100:50;
    MessiahInteractionSelection result={0};result.selected=SIZE_MAX;result.distance_squared=14400;
    for (unsigned i=0;i<2;++i)
        result.point[i]=(double)(((long double)position[i]-20.0L*matrix[i*3])-65.0L*matrix[i*3+1]+height*matrix[i*3+2]);
    result.point[2]=(double)((20.0L*matrix[6]+65.0L*matrix[7])+(long double)position[2]-height*matrix[8]);
    for (size_t i=0;i<count;++i) {
        const MessiahInteractionCandidate *c=candidates+i;
        if (c->handle==observer || ((int32_t)c->type&(int32_t)mask)!=(int32_t)mask ||
            !c->scene_present || !c->scene_enabled ||
            (!is_player && c->has_ai && c->ai_mask && !(c->ai_mask&ai_class))) continue;
        long double d[3];
        for (unsigned j=0;j<3;++j) {
            if (!isfinite(c->position[j])) return -1;
            d[j]=(long double)result.point[j]-c->position[j];
        }
        double distance=(double)((d[2]*d[2]+d[1]*d[1])+d[0]*d[0]);uint8_t raised=0;
        if ((mask&0x10) || mask==160) {
            long double y=65.0L+result.point[1]-(long double)c->position[1];
            long double x=(double)d[0],z=(double)d[2];
            long double other=(y*y+z*z)+x*x;
            if ((long double)distance>other) {distance=(double)other;raised=1;}
        }
        if (distance<result.distance_squared) {
            result.raised=raised;
            if (!excluded || c->handle!=excluded) {result.selected=i;result.distance_squared=distance;}
        }
    }
    *out=result;return 0;
}

int messiah_interaction_probe(const MessiahInteractionCandidate *candidates,size_t count,
    uint64_t observer,uint64_t excluded,const float position[3],const float matrix[12],
    uint32_t ai_class,uint8_t is_player,int16_t mask,size_t budget,
    uint64_t scene,MessiahInteractionRay ray,void *context,MessiahInteractionProbe *out) {
    if (!out) return -1;
    MessiahInteractionProbe result={0};
    int status=messiah_interaction_select(candidates,count,observer,excluded,position,matrix,
        ai_class,is_player,mask,budget,&result.selection);
    if (status) return status;
    if (result.selection.selected!=SIZE_MAX) {
        if (!ray) return -3;
        float start[3];for (unsigned j=0;j<3;++j) start[j]=(float)result.selection.point[j];
        if (result.selection.raised) start[1]=(float)(65.0L+(long double)start[1]);
        for (unsigned j=0;j<3;++j) if (!isfinite(start[j])) return -1;
        status=ray(context,scene,1,start,candidates[result.selection.selected].position,&result.collision_flags);
        if (status) return status;
        result.ready=result.collision_flags==0;
    }
    *out=result;return 0;
}
