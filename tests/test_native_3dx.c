#include "messiah_3dx.h"
#include <assert.h>
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
static void put16(uint8_t *p,unsigned n) { p[0]=(uint8_t)n; p[1]=(uint8_t)(n>>8); }
static void put32(uint8_t *p,uint32_t n) { for(unsigned i=0;i<4;++i)p[i]=(uint8_t)(n>>(i*8)); }
static void putf(uint8_t *p,float f) { uint32_t n; memcpy(&n,&f,4); put32(p,n); }
static void corpus_file(const char *path) {
    FILE *f=fopen(path,"rb"); assert(f);
    assert(fseek(f,0,SEEK_END)==0);long n=ftell(f);assert(n>=128 && n<=1073741824);
    assert(fseek(f,0,SEEK_SET)==0);uint8_t *data=malloc((size_t)n);assert(data);
    assert(fread(data,1,(size_t)n,f)==(size_t)n);assert(fclose(f)==0);
    unsigned nm=data[2]|(unsigned)data[3]<<8,nt=data[16]|(unsigned)data[17]<<8;
    MessiahMesh *meshes=calloc(nm?nm:1,sizeof(*meshes));
    MessiahTexture *textures=calloc(nt?nt:1,sizeof(*textures));Messiah3dx view;
    assert(meshes && textures);
    assert(messiah_3dx_open(&view,data,(size_t)n,meshes,nm,textures,nt)==0);
    for(unsigned i=0;i<nm;++i) {
        float local[3],uv[8];double world[3];uint16_t ids[4];int32_t material;
        for(unsigned j=0;j<meshes[i].vertices;++j)assert(messiah_3dx_vertex(&view,i,j,local,world)==0);
        for(int q=0;q<2;++q)for(unsigned j=0;j<(q?meshes[i].quads:meshes[i].triangles);++j)
            assert(messiah_3dx_polygon(&view,i,q,j,ids,uv,&material)==0);
    }
    free(textures);free(meshes);free(data);
}
int main(int argc,char **argv) {
    uint8_t data[1343]={0}, saved[1343];
    Messiah3dx v; MessiahMesh m[1]; MessiahTexture t[1];
    float local[3],uv[8]; double world[3]; uint16_t indices[4]; int32_t material;
    put16(data+2,1); put32(data+4,3); put32(data+8,1);
    put16(data+16,1); put16(data+18,1); put32(data+48,4);
    memcpy(data+128,"fixture",7);
    for(unsigned i=0;i<3;++i) {putf(data+128+16+i*4,(float)(i+1));putf(data+128+48+i*16,1);}
    put32(data+376,3); put32(data+380,1);
    putf(data+416+12,1); putf(data+416+28,1);
    put16(data+452+2,1); put16(data+452+4,2);
    put16(data+507+20,2); put16(data+507+22,2); put16(data+507+24,8);
    memcpy(saved,data,sizeof(data));
    assert(messiah_3dx_open(&v,data,sizeof(data),m,1,t,1)==0);
    assert(v.geometry_end==507 && v.palette_offset==571);
    assert(messiah_3dx_vertex(&v,0,0,local,world)==0);
    assert(world[0]==1 && world[1]==2 && world[2]==3);
    assert(messiah_3dx_vertex(&v,1,0,local,world)==-1);
    assert(messiah_3dx_vertex(&v,0,3,local,world)==-1);
    assert(messiah_3dx_polygon(&v,0,0,0,indices,uv,&material)==0);
    assert(indices[0]==0 && indices[1]==1 && indices[2]==2 && material==0);
    assert(messiah_3dx_polygon(&v,0,1,0,indices,uv,&material)==-1);
    for(size_t n=0;n<sizeof(data);++n)
        assert(messiah_3dx_open(&v,data,n,m,1,t,1)==-1);
    assert(messiah_3dx_open(&v,data,sizeof(data),m,0,t,1)==-1);
    assert(messiah_3dx_open(&v,data,sizeof(data),m,1,NULL,1)==-1);
    putf(data+416,NAN);
    assert(messiah_3dx_open(&v,data,sizeof(data),m,1,t,1)==-1);
    memcpy(data,saved,sizeof(data)); put16(data+452,3);
    assert(messiah_3dx_open(&v,data,sizeof(data),m,1,t,1)==-1);
    memcpy(data,saved,sizeof(data)); put16(data+507+34,1);
    assert(messiah_3dx_open(&v,data,sizeof(data),m,1,t,1)==-1);
    /* Exercise malformed sizes, counts, dimensions, indices and floating fields
       under sanitizers; successful mutations must still be safe to traverse. */
    for(size_t i=0;i<sizeof(data);++i) for(unsigned bit=0;bit<8;++bit) {
        memcpy(data,saved,sizeof(data)); data[i]^=(uint8_t)(1u<<bit);
        if(messiah_3dx_open(&v,data,sizeof(data),m,1,t,1)==0) {
            for(uint32_t j=0;j<m[0].vertices;++j)
                assert(messiah_3dx_vertex(&v,0,j,local,world)==0);
        }
    }
    for(int i=1;i<argc;++i)corpus_file(argv[i]);
    printf("native 3DX: synthetic checks and %d corpus files passed\n",argc-1);
    return 0;
}
