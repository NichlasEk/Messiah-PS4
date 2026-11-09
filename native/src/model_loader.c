#include "messiah_model_loader.h"
#include <stdlib.h>
int messiah_actor_model_load(const uint8_t *cmp,size_t size,int32_t id,
    unsigned depth,unsigned options,size_t budget,MessiahModelRead read,
    MessiahModelRelease release,void *context,MessiahModel **out) {
    if (!out || !read || !release || (depth!=8 && depth!=16) || (options&0x80)) return -1;
    size_t count=0;
    int rc=messiah_actor_model_chain(cmp,size,id,NULL,0,&count);
    if (rc!=-2 || !count) return -1;
    if (count>budget/sizeof(MessiahHeaderModelSpec)) return -2;
    MessiahHeaderModelSpec *plan=malloc(count*sizeof *plan);
    if (!plan) return -3;
    rc=messiah_actor_model_chain(cmp,size,id,plan,count,&count);
    MessiahModel *source=NULL;
    if (rc) goto done;
    for (size_t i=count;i-->0;) {
        const uint8_t *geometry=NULL,*cache=NULL;size_t geometry_size=0,cache_size=0;
        MessiahModel *next=NULL;
        if (read(context,plan+i,0,&geometry,&geometry_size)) {rc=-1;goto done;}
        if (!geometry || !geometry_size) {release(context,geometry);rc=-1;goto done;}
        if (source) {
            rc=messiah_model_create_shared(geometry,geometry_size,source,
                plan[i].resource_scale,options,budget,&next);
        } else if (read(context,plan+i,1,&cache,&cache_size)) rc=-1;
        else {
            rc=messiah_model_create_cached(geometry,geometry_size,cache,cache_size,
                plan[i].resource_scale,depth,options,plan[i].material_flags,budget,&next);
            release(context,cache);
        }
        release(context,geometry);
        if (rc) goto done;
        messiah_model_destroy(source);source=next;
    }
    *out=source;source=NULL;
done:
    messiah_model_destroy(source);free(plan);return rc;
}
