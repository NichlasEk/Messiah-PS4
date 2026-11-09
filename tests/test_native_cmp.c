#include "messiah_cmp.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int events(void *context,unsigned kind,size_t offset,size_t length,uint32_t count) {
    size_t *seen=context;
    assert(kind>=1 && kind<=3); assert(offset>=72); assert(length>=32);
    if (kind==1) { assert(offset==72 && count==1); }
    if (kind==2) { assert(offset==72 && count==1); }
    if (kind==3) { assert(offset==104 && count==0); }
    ++*seen; return 0;
}
static int abort_event(void *context,unsigned kind,size_t offset,size_t length,uint32_t count) {
    (void)context;(void)kind;(void)offset;(void)length;(void)count; return 1;
}
int main(int argc,char **argv) {
    uint8_t data[137]={0}; MessiahCmpStats stats;
    assert(messiah_cmp_scan(data,72,&stats,NULL,NULL)==0);
    assert(stats.programs==1 && stats.commands==0 && stats.operations==0);
    data[56]=1; data[88]=1; /* one global command, one operation */
    size_t seen=0;
    assert(messiah_cmp_scan(data,136,&stats,events,&seen)==0 && seen==3);
    assert(stats.commands==1 && stats.operations==1);
    assert(messiah_cmp_scan(data,136,&stats,abort_event,NULL)==-1);
    for (size_t n=0;n<136;++n) assert(messiah_cmp_scan(data,n,&stats,NULL,NULL)==-1);
    assert(messiah_cmp_scan(data,137,&stats,NULL,NULL)==-1);
    assert(messiah_cmp_scan(NULL,136,&stats,NULL,NULL)==-1);
    assert(messiah_cmp_scan(data,136,NULL,NULL,NULL)==-1);
    /* Mutated counts, flags and kinds may be valid; must never escape bounds. */
    for (size_t i=0;i<136;++i) for (unsigned bit=0;bit<8;++bit) {
        data[i]^=(uint8_t)(1u<<bit);
        (void)messiah_cmp_scan(data,136,&stats,NULL,NULL);
        data[i]^=(uint8_t)(1u<<bit);
    }
    if (argc==2) {
        FILE *f=fopen(argv[1],"rb"); assert(f);
        assert(fseek(f,0,SEEK_END)==0); long n=ftell(f); assert(n>=0);
        rewind(f); uint8_t *bytes=malloc((size_t)n); assert(bytes);
        assert(fread(bytes,1,(size_t)n,f)==(size_t)n); fclose(f);
        assert(messiah_cmp_scan(bytes,(size_t)n,&stats,NULL,NULL)==0);
        printf("programs=%zu commands=%zu operations=%zu\n",stats.programs,stats.commands,stats.operations);
        free(bytes);
    }
    return 0;
}
