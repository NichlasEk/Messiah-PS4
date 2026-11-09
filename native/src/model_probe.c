/* Host resource integration check; no actor instance, pose or rendering. */
#include "messiah_dcr_model.h"
#include "messiah_model_instance.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void *read_blob(const char *path,size_t *size) {
    FILE *f=fopen(path,"rb");if (!f) return NULL;
    if (fseek(f,0,SEEK_END)) {fclose(f);return NULL;}
    long length=ftell(f);
    if (length<=0 || length>256*1024*1024) {fclose(f);return NULL;}
    rewind(f);void *bytes=malloc((size_t)length);
    if (!bytes || fread(bytes,1,(size_t)length,f)!=(size_t)length) {free(bytes);fclose(f);return NULL;}
    fclose(f);*size=(size_t)length;return bytes;
}
int main(int argc,char **argv) {
    if (argc!=3) {fprintf(stderr,"usage: %s MODEL.dcr MATERIAL.000max\n",argv[0]);return 2;}
    size_t model_size=0,cache_size=0;void *model_bytes=read_blob(argv[1],&model_size),*cache=read_blob(argv[2],&cache_size);
    MessiahModel *model=NULL;
    int status=messiah_model_create_cached(model_bytes,model_size,cache,cache_size,1,8,0x40,0,1000000,&model);
    if (model_bytes) memset(model_bytes,0xa5,model_size);
    if (cache) memset(cache,0x5a,cache_size);
    free(model_bytes);free(cache);
    if (status) {fprintf(stderr,"model resource failed: %d\n",status);return 1;}
    const MessiahModelView *v=messiah_model_get(model);
    uint64_t checksum=UINT64_C(14695981039346656037);
    for (size_t i=0;i<v->geometry_size;++i) checksum=(checksum^v->geometry[i])*UINT64_C(1099511628211);
    for (size_t i=0;i<v->cache_size;++i) checksum=(checksum^v->cache[i])*UINT64_C(1099511628211);
    printf("owned model: parts=%zu nodes=%zu groups=%zu records=%zu vertices=%zu textures=%zu checksum=%016llx\n",
        v->part_count,v->node_count,v->spans.group_count,v->spans.record_count,v->spans.vertex_count,v->texture_count,(unsigned long long)checksum);
    MessiahModelInstance *instance=NULL;
    status=messiah_model_instance_create(model,0,0,4*1024*1024,&instance);
    if (status) {fprintf(stderr,"instance resource failed: %d\n",status);messiah_model_destroy(model);return 1;}
    MessiahModelInstanceView *state=messiah_model_instance_get(instance);
    printf("private instance: records=%zu vectors=%zu indices=%zu (default capacities; no pose or draw)\n",
        state->record_capacity,state->vector_capacity,state->index_capacity);
    messiah_model_instance_destroy(instance);messiah_model_destroy(model);return 0;
}
