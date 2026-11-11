#include "play_render.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
void play_render_destroy(PlayRender *r) {
  if (!r) return;
  messiah_model_mesh_destroy(r->previous);
  messiah_model_mesh_destroy(r->current);
  messiah_model_mesh_destroy(r->sample);
  memset(r,0,sizeof *r);
}
int play_render_capture(PlayRender *r,PlayModel *model,unsigned resets) {
  if (!r || !model) return -1;
  MessiahModelMesh *next=NULL;
  if (play_model_mesh(model,&next)) return -1;
  int snap=!r->current || resets!=r->resets ||
      next->point_count!=r->current->point_count || next->triangle_count!=r->current->triangle_count;
  if (!r->sample || snap) {
    MessiahModelMesh *sample=calloc(1,sizeof *sample);
    if (sample) {
      sample->point_count=next->point_count;sample->triangle_count=next->triangle_count;
      sample->points=malloc(next->point_count*sizeof *sample->points);
      sample->triangles=malloc(next->triangle_count*sizeof *sample->triangles);
    }
    if (!sample || !sample->points || !sample->triangles) {
      messiah_model_mesh_destroy(sample);messiah_model_mesh_destroy(next);return -1;
    }
    memcpy(sample->points,next->points,next->point_count*sizeof *sample->points);
    memcpy(sample->triangles,next->triangles,next->triangle_count*sizeof *sample->triangles);
    messiah_model_mesh_destroy(r->sample);r->sample=sample;
  }
  messiah_model_mesh_destroy(r->previous);
  r->previous=r->current;r->current=next;r->resets=resets;
  if (snap) {messiah_model_mesh_destroy(r->previous);r->previous=NULL;}
  return 0;
}
int play_render_sample(PlayRender *r,double alpha,const MessiahModelMesh **mesh) {
  if (!r || !mesh || !r->current || !r->sample || !isfinite(alpha) || alpha<0 || alpha>1) return -1;
  const MessiahModelMesh *previous=r->previous?r->previous:r->current;
  for (size_t i=0;i<r->current->point_count;++i) {
    r->sample->points[i]=r->current->points[i];
    for (unsigned k=0;k<3;++k)
      r->sample->points[i].position[k]=(float)((1-alpha)*previous->points[i].position[k]+alpha*r->current->points[i].position[k]);
  }
  *mesh=r->sample;return 0;
}
