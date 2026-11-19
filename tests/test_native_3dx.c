#include "messiah_model_loader.h"
#include "messiah_world_actor.h"
#include "messiah_trigger_scene.h"
#include "messiah_object_queue.h"
#include "messiah_3dx.h"
#include "messiah_scn.h"
#include "messiah_dcr.h"
#include "messiah_dcr_model.h"
#include "messiah_model_instance.h"
#include "messiah_pose.h"
#include "messiah_skin.h"
#include "messiah_topology.h"
#include "messiah_model_mesh.h"
#include "messiah_light.h"
#include "messiah_collision.h"
#include "messiah_scene_collision.h"
#include <assert.h>
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
static void put16(uint8_t *p,unsigned n) { p[0]=(uint8_t)n; p[1]=(uint8_t)(n>>8); }
static void put32(uint8_t *p,uint32_t n) { for(unsigned i=0;i<4;++i)p[i]=(uint8_t)(n>>(i*8)); }
static void putf(uint8_t *p,float f) { uint32_t n; memcpy(&n,&f,4); put32(p,n); }
static void camera_sequence_boundaries(void) {
    uint8_t data[432]={0};put16(data+28,2);put16(data+30,3);
    memcpy(data+128,"scene",5);put32(data+144,2);put32(data+148,0xdeadbeef);
    putf(data+152,0);putf(data+156,10);putf(data+196,99);
    put32(data+256,1);put32(data+260,123);
    for (unsigned i=0;i<3;++i) {put32(data+288+i*48,i*10);putf(data+300+i*48,i*100);}
    Messiah3dx view;assert(!messiah_3dx_open(&view,data,sizeof data,NULL,0,NULL,0));
    MessiahCameraSequence sequences[2];MessiahCameraKey keys[3];size_t ns=99,nk=99;
    assert(!messiah_3dx_camera_sequences(&view,sequences,2,keys,3,&ns,&nk,5));
    assert(ns==2 && nk==3 && sequences[0].tracks.position_keys==keys && sequences[1].tracks.target_keys==keys+2);
    assert(sequences[0].tracks.fixed.target[0]==99 && !memcmp(sequences[0].name,"scene",5));
    float sample[3];assert(!messiah_camera_path_sample(sequences[0].tracks.position_keys,2,5,sample) && sample[0]==50);
    size_t selected=1;uint8_t matched=99;
    assert(!messiah_camera_sequence_select(sequences,ns,(const uint8_t *)"SCENE",6,2,&selected,&matched));
    assert(selected==0 && matched==1);
    MessiahCameraTimeline timeline;MessiahCameraMotion motion={0},desired={0};
    assert(!messiah_camera_timeline_begin(sequences[selected].position_bounds,sequences[selected].target_bounds,&motion,&timeline));
    timeline.time=5;
    assert(!messiah_camera_timeline_step(&timeline,&sequences[selected].tracks,&motion,&desired));
    assert(desired.position[0]==50 && desired.target[0]==99 && timeline.time==6);
    selected=1;matched=99;
    assert(!messiah_camera_sequence_select(sequences,ns,(const uint8_t *)"missing",8,2,&selected,&matched));
    assert(selected==1 && matched==0);
    matched=99;
    assert(messiah_camera_sequence_select(sequences,ns,(const uint8_t *)"missing",8,1,&selected,&matched)==-2);
    assert(selected==1 && matched==99);
    assert(messiah_camera_sequence_select(sequences,ns,(const uint8_t *)"SCENE",5,2,&selected,&matched)==-1);
    assert(selected==1 && matched==99);
    selected=2;
    assert(messiah_camera_sequence_select(sequences,ns,NULL,0,0,&selected,&matched)==-1);
    assert(selected==2 && matched==99);
    MessiahCameraSequence saved[2];MessiahCameraKey saved_keys[3];memcpy(saved,sequences,sizeof saved);memcpy(saved_keys,keys,sizeof keys);
    ns=nk=99;put32(data+256,2);
    assert(messiah_3dx_camera_sequences(&view,sequences,2,keys,3,&ns,&nk,5)==-1);
    assert(ns==99 && nk==99 && !memcmp(saved,sequences,sizeof saved) && !memcmp(saved_keys,keys,sizeof keys));
    put32(data+256,1);put32(data+148,0);
    assert(messiah_3dx_camera_sequences(&view,sequences,2,keys,3,&ns,&nk,5)==-1);
    put32(data+148,1);
    assert(messiah_3dx_camera_sequences(&view,sequences,2,keys,3,&ns,&nk,4)==-2);
    view.size--;
    assert(messiah_3dx_camera_sequences(&view,sequences,2,keys,3,&ns,&nk,5)==-1);
}
static void dcr_boundaries(void) {
    uint8_t data[328]={2,127};put16(data+28,2);put32(data+32,48);putf(data+8,3);
    for (unsigned i=0;i<2;++i) {
        putf(data+48+i*140,5);put32(data+48+i*140+12,0x12345678);
        putf(data+48+i*140+136,4);
    }
    MessiahDcr view={0};assert(!messiah_dcr_open(data,sizeof data,&view));
    MessiahDcrNode nodes[2];float header=99;
    memset(nodes,0xa5,sizeof nodes);
    assert(!messiah_dcr_prepare(&view,2,nodes,2,&header) && header==60);
    float value;memcpy(&value,nodes[0].record,4);assert(value==10);
    memcpy(&value,nodes[0].record+136,4);assert(value==4);
    assert(!memcmp(nodes[0].record+12,data+60,4));
    MessiahDcrNode before[2];memcpy(before,nodes,sizeof nodes);header=99;
    assert(messiah_dcr_prepare(&view,2,nodes,1,&header)==-2);
    putf(data+48+140+136,-1);
    assert(messiah_dcr_prepare(&view,2,nodes,2,&header)==-1);
    assert(header==99 && !memcmp(nodes,before,sizeof nodes));
    putf(data+48+140+136,4);putf(data+48+140+16,NAN);
    assert(messiah_dcr_prepare(&view,2,nodes,2,&header)==-1);
    assert(header==99 && !memcmp(nodes,before,sizeof nodes));
    putf(data+48+140+16,0);
    assert(messiah_dcr_prepare(&view,2,(MessiahDcrNode *)(void *)(data+48),2,&header)==-1);
    assert(messiah_dcr_prepare(&view,2,nodes,2,(float *)(void *)nodes)==-1);
    MessiahDcr saved=view;
    assert(messiah_dcr_open(data,sizeof data-1,&view)==-1 && !memcmp(&saved,&view,sizeof view));
    put32(data+32,40);
    assert(messiah_dcr_open(data,sizeof data,&view)==-1 && !memcmp(&saved,&view,sizeof view));
}
static void dcr_geometry_boundaries(void) {
    uint8_t data[512]={2};
    put32(data+40,48);put32(data+44,88);
    data[48]=1;data[49]=3;put32(data+84,128);
    data[88]=1;data[89]=1;put16(data+90,1);put32(data+124,136);
    put32(data+132,144);put32(data+140,174);
    /* First part enables swapping; second keeps it despite flags!=0. */
    MessiahDcr view;assert(!messiah_dcr_open(data,sizeof data,&view));
    MessiahDcrGeometry result={0};MessiahDcrGroup group={0};
    assert(!messiah_dcr_geometry(&view,4,&result));
    assert(result.group_count==2 && result.record_count==4 && !result.vertex_count);
    assert(!messiah_dcr_group(&view,1,0,2,&group));
    assert(group.swapped_count && group.record_count==1 && group.records_offset==174);
    MessiahDcrGeometry saved=result;MessiahDcrGroup saved_group=group;
    assert(messiah_dcr_geometry(&view,3,&result)==-2 && !memcmp(&saved,&result,sizeof result));
    assert(messiah_dcr_group(&view,1,0,1,&group)==-2 && !memcmp(&saved_group,&group,sizeof group));
    put32(data+140,510);
    assert(messiah_dcr_geometry(&view,100,&result)==-1 && !memcmp(&saved,&result,sizeof result));
    assert(messiah_dcr_group(&view,1,0,2,&group)==-1 && !memcmp(&saved_group,&group,sizeof group));
    put32(data+140,174);put16(data+28,1);put32(data+32,192);put32(data+36,336);
    put16(data+144,5);put16(data+146,0xffff);put16(data+148,0x8000);
    assert(!messiah_dcr_open(data,sizeof data,&view));
    assert(!messiah_dcr_geometry(&view,8,&result) && result.vertex_count==6);
    saved=result;
    assert(messiah_dcr_geometry(&view,7,&result)==-2 && !memcmp(&saved,&result,sizeof result));
    put16(data+174,11);
    assert(messiah_dcr_geometry(&view,8,&result)==-1 && !memcmp(&saved,&result,sizeof result));
    put16(data+174,0);put32(data+76,508);
    assert(messiah_dcr_geometry(&view,8,&result)==-1);
    put32(data+76,0);
    assert(messiah_dcr_geometry(&view,8,(MessiahDcrGeometry *)(void *)data)==-1);
    assert(messiah_dcr_group(&view,0,0,2,(MessiahDcrGroup *)(void *)data)==-1);
}
static void dcr_geometry_prepare_boundaries(void) {
    uint8_t data[512]={1},out[512],saved[512];
    put32(data+40,44);data[44]=1;put16(data+46,1);put16(data+64,0x80);
    put32(data+72,96);put32(data+80,84);data[84]=3;put32(data+88,128);
    put16(data+98,2);put16(data+104,1);put16(data+112,0);put16(data+114,1);
    put16(data+28,1);put32(data+32,160);put32(data+36,320);
    /* Three occurrences flip vertex0 three times, including signed16 minimum. */
    put16(data+330,123);put16(data+332,0x8000);put16(data+334,0xfffb);
    MessiahDcr view;assert(!messiah_dcr_open(data,sizeof data,&view));
    assert(!messiah_dcr_geometry_prepare(&view,20,out,sizeof out));
    assert(out[64]==0x80 && out[65]==2);
    assert(!memcmp(out+104,data+112,8) && !memcmp(out+112,data+104,8));
    assert(out[330]==0x85 && out[331]==0xff && out[332]==0 && out[333]==0x80);
    assert(out[334]==5 && out[335]==0);
    assert(data[330]==123 && data[104]==1);
    memcpy(saved,out,sizeof out);
    assert(messiah_dcr_geometry_prepare(&view,0,out,sizeof out)==-2);
    assert(!memcmp(out,saved,sizeof out));
    assert(messiah_dcr_geometry_prepare(&view,20,out,sizeof out-1)==-2);
    assert(!memcmp(out,saved,sizeof out));
    assert(messiah_dcr_geometry_prepare(&view,20,data,sizeof data)==-1);
    /* Fail late after staged rotation and two flips; destination stays intact. */
    put16(data+148,0xfffe);
    assert(messiah_dcr_geometry_prepare(&view,20,out,sizeof out)==-1);
    assert(!memcmp(out,saved,sizeof out));
    put16(data+148,0xffff);
    assert(!messiah_dcr_geometry_prepare(&view,20,out,sizeof out));
    assert(!memcmp(out+330,data+330,6));
    /* Missing shared match remains unchanged; do not follow original overread. */
    put16(data+112,2);
    assert(!messiah_dcr_geometry_prepare(&view,20,out,sizeof out));
    assert(!memcmp(out+104,data+104,16) && out[65]==0);
    put16(data+98,0);
    assert(!messiah_dcr_geometry_prepare(&view,20,out,sizeof out));
    assert(!out[72] && !out[73] && !out[74] && !out[75]);
}
static void dcr_vertex_boundaries(void) {
    uint8_t data[32]={0};put16(data,2);put16(data+2,0xfffd);
    put16(data+6,0xffff);put16(data+8,16384);put16(data+10,32767);
    put16(data+12,0x8000);put16(data+14,0xffff);
    MessiahDcrVertex out[2],saved[2];
    assert(sizeof(MessiahDcrVertex)==32);
    assert(!messiah_dcr_vertices(data,sizeof data,0,2,0.5f,out,2));
    assert(out[0].position[0]==1 && out[0].position[1]==-1.5f);
    assert(out[0].weight==1 && out[0].node==-1 && out[0].normal[0]==1);
    assert(out[0].normal[1]==-1.000030517578125f && out[0].normal[2]==-0x1.0002p-15f);
    memcpy(saved,out,sizeof out);
    assert(messiah_dcr_vertices(data,sizeof data,0,2,NAN,out,2)==-1);
    assert(messiah_dcr_vertices(data,sizeof data,1,2,1,out,2)==-1);
    assert(messiah_dcr_vertices(data,sizeof data,0,2,1,out,1)==-2);
    assert(messiah_dcr_vertices(data,sizeof data,0,2,1,(MessiahDcrVertex *)(void *)data,2)==-1);
    assert(!memcmp(saved,out,sizeof out));
    memset(data,0,16);put16(data+16,2);
    assert(messiah_dcr_vertices(data,sizeof data,0,2,0x1p127f,out,2)==-1);
    assert(!memcmp(saved,out,sizeof out));
}
static void dcr_material_boundaries(void) {
    uint8_t data[812]={0};put16(data,1);put16(data+2,1);put16(data+4,2);
    put16(data+6,3);put16(data+8,4);put16(data+12,5);put16(data+14,6);
    put16(data+16,2);put16(data+18,1);put16(data+20,24);
    memset(data+24,0xff,16);data[40]=12;data[808]=1;data[809]=2;
    MessiahDcrMaterialPart part={0},saved_part;
    MessiahDcrMaterialTexture texture={0},saved_texture;
    assert(messiah_dcr_material_cache(data,810,1,8,&part,1,&texture,1)==1);
    assert(part.x==1 && part.y==2 && part.width==3 && part.height==4 &&
        part.texture==0 && part.source_width==5 && part.source_height==6);
    assert(texture.width==2 && texture.height==1 && texture.palette_offset==40 && texture.pixel_offset==808);
    saved_part=part;saved_texture=texture;
    assert(messiah_dcr_material_cache(data,809,1,8,&part,1,&texture,1)==-1);
    assert(messiah_dcr_material_cache(data,811,1,8,&part,1,&texture,1)==-1);
    assert(messiah_dcr_material_cache(data,810,1,24,&part,1,&texture,1)==-1);
    assert(messiah_dcr_material_cache(data,810,1,8,&part,0,&texture,1)==-2);
    put16(data+10,1);
    assert(messiah_dcr_material_cache(data,810,1,8,&part,1,&texture,1)==-1);
    put16(data+10,0);
    assert(messiah_dcr_material_cache(data,810,1,8,(MessiahDcrMaterialPart *)(void *)data,1,&texture,1)==-1);
    assert(!memcmp(&part,&saved_part,sizeof part) && !memcmp(&texture,&saved_texture,sizeof texture));
    assert(messiah_dcr_material_cache(data,44,1,16,&part,1,&texture,1)==1);
    assert(texture.palette_offset==SIZE_MAX && texture.pixel_offset==40);
    put16(data+16,0);
    assert(messiah_dcr_material_cache(data,44,1,16,&part,1,&texture,1)==-1);
    put16(data,0);
    assert(messiah_dcr_material_cache(data,2,0,8,NULL,0,NULL,0)==0);
}
static void dcr_image_boundaries(void) {
    uint8_t data[790]={0},pixels[12],saved[12];uint16_t palette[256],old_palette[256];
    put16(data+12,2);put16(data+14,2);data[16]=24;
    for (unsigned i=0;i<12;++i) data[18+i]=(uint8_t)i;
    MessiahDcrImage view;assert(!messiah_dcr_image_open(data,30,&view));
    assert(!messiah_dcr_image_decode(&view,pixels,sizeof pixels,NULL,0));
    const uint8_t expected[]={8,7,6,11,10,9,2,1,0,5,4,3};
    assert(!memcmp(pixels,expected,12));memcpy(saved,pixels,12);
    assert(messiah_dcr_image_decode(&view,pixels,11,NULL,0)==-2);
    assert(messiah_dcr_image_decode(&view,data,12,NULL,0)==-1);
    assert(!memcmp(saved,pixels,12));
    MessiahDcrImage previous=view;
    assert(messiah_dcr_image_open(data,29,&view)==-1 && !memcmp(&view,&previous,sizeof view));
    data[16]=8;data[18]=255;data[19]=128;data[20]=8;
    data[786]=1;data[787]=2;data[788]=3;data[789]=4;
    assert(!messiah_dcr_image_open(data,sizeof data,&view));
    assert(!messiah_dcr_image_decode(&view,pixels,4,palette,256));
    assert(pixels[0]==3 && pixels[1]==4 && pixels[2]==1 && pixels[3]==2);
    assert(palette[0]==(1024+512+31));
    memcpy(saved,pixels,12);memcpy(old_palette,palette,sizeof palette);
    assert(messiah_dcr_image_decode(&view,pixels,4,palette,255)==-2);
    assert(messiah_dcr_image_decode(&view,(uint8_t *)(void *)palette,4,palette,256)==-1);
    view.pixel_offset++;
    assert(messiah_dcr_image_decode(&view,pixels,4,palette,256)==-1);
    assert(!memcmp(saved,pixels,12) && !memcmp(old_palette,palette,sizeof palette));
    data[16]=32;assert(messiah_dcr_image_open(data,sizeof data,&view)==-1);
    data[16]=24;put16(data+12,0);assert(messiah_dcr_image_open(data,sizeof data,&view)==-1);
}
static void dcr_uv_boundaries(void) {
    uint8_t data[160]={1},out[160],saved[160];
    put32(data+40,44);data[44]=1;put16(data+46,1);put32(data+80,84);
    data[84]=2;put32(data+88,96);data[102]=128;data[103]=100;
    data[112]=255;data[113]=0;
    put32(data+72,120);put16(data+122,1);put32(data+124,128);
    data[134]=128;data[135]=100;
    MessiahDcrMaterialPart part={3,5,128,100,0,256,201};
    assert(!messiah_dcr_uv_prepare(data,sizeof data,&part,1,0,5,out,sizeof out));
    assert(out[102]==67 && out[103]==54 && out[112]==130 && out[113]==5);
    assert(out[86]==131 && out[87]==0 && out[121]==130);
    assert(out[134]==67 && out[135]==55);
    memcpy(saved,out,sizeof out);
    assert(messiah_dcr_uv_prepare(data,sizeof data,&part,1,0,4,out,sizeof out)==-2);
    assert(!memcmp(saved,out,sizeof out));
    put32(data+124,159);
    assert(messiah_dcr_uv_prepare(data,sizeof data,&part,1,0,5,out,sizeof out)==-1);
    assert(!memcmp(saved,out,sizeof out));put32(data+124,128);
    assert(messiah_dcr_uv_prepare(data,sizeof data,&part,1,0,5,data,sizeof data)==-1);
    part.height=0;
    assert(messiah_dcr_uv_prepare(data,sizeof data,&part,1,0,5,out,sizeof out)==-1);
    assert(!memcmp(saved,out,sizeof out));part.height=100;
    assert(!messiah_dcr_uv_prepare(data,sizeof data,&part,1,0x400,5,out,sizeof out));
    assert(out[102]==131 && out[103]==132 && out[134]==131 && out[135]==105);
    put16(data+46,0);
    assert(!messiah_dcr_uv_prepare(data,sizeof data,&part,1,0,5,out,sizeof out));
    assert(out[103]==104 && out[113]==104);
}
typedef struct {
    const uint8_t *geometry,*cache;size_t geometry_size,cache_size;
    unsigned calls,releases,active,fail;
} LoaderFiles;
static int loader_read(void *context,const MessiahHeaderModelSpec *spec,unsigned kind,
    const uint8_t **bytes,size_t *size) {
    LoaderFiles *f=context;++f->calls;
    assert(spec->header_id==(f->calls==3?10:20));
    assert(kind==(f->calls==2?1:0));
    if (f->calls==f->fail) return -1;
    *size=kind?f->cache_size:f->geometry_size;
    uint8_t *copy=malloc(*size);assert(copy);
    memcpy(copy,kind?f->cache:f->geometry,*size);*bytes=copy;++f->active;return 0;
}
static void loader_release(void *context,const uint8_t *bytes) {
    LoaderFiles *f=context;assert(f->active);--f->active;++f->releases;free((void *)bytes);
}
static void loader_lifecycle(const uint8_t *geometry,size_t geometry_size,const uint8_t *cache,size_t cache_size) {
    uint8_t cmp[44+2*546+56]={0};size_t a=44,b=a+546,program=b+546;
    cmp[12]=2;cmp[20]=1;cmp[a]=cmp[b]=4;cmp[a+4]=10;cmp[b+4]=20;
    cmp[a+0x34]=20;cmp[b+0x34]=cmp[b+0x35]=255;cmp[b+0x104]=0x10;
    putf(cmp+a+0x30,2);putf(cmp+b+0x30,3);
    memcpy(cmp+a+542,"A.X",4);memcpy(cmp+b+542,"B.X",4);
    cmp[program+4]=10;cmp[program+6]=7;
    for (unsigned fail=0;fail<4;++fail) {
        LoaderFiles files={geometry,cache,geometry_size,cache_size,0,0,0,fail};
        MessiahModel *out=NULL;
        int rc=messiah_actor_model_load(cmp,sizeof cmp,7,8,0x40,10000,
            loader_read,loader_release,&files,&out);
        assert(!files.active && files.releases==files.calls-(fail?1:0));
        if (fail) assert(rc==-1 && !out);
        else {
            assert(!rc && out && files.calls==3);
            const MessiahModelView *v=messiah_model_get(out);
            assert(v->material_flags==0x80 && v->texture_count==1 && v->flags==0xc0);
            assert(v->vertices[0].position[0]==20); /* child's scale2, not source3 */
            assert(v->cache[808]==123); /* all provider buffers already freed */
            messiah_model_destroy(out);
        }
    }
    LoaderFiles files={geometry,cache,geometry_size,cache_size,0};MessiahModel *out=NULL;
    assert(messiah_actor_model_load(cmp,sizeof cmp,7,8,0x40,0,
        loader_read,loader_release,&files,&out)==-2 && !files.calls && !out);
    {
        cmp[a+0x3c]=100; /* Small explicit instance capacity, not the 19000-vector default. */
        MessiahWorldActors *world=NULL;uint64_t handle=999;
        float position[3]={1,2,3},angles[3]={4,5,6};
        assert(!messiah_world_actors_create(1,100000,&world));
        assert(messiah_world_actor_load(world,cmp,sizeof cmp,7,0,1,1,position,0,NULL,angles,
            8,0x40,10000,0,loader_read,loader_release,&files,&handle)==-2);
        assert(handle==999 && !messiah_world_actor_count(world) && !files.active && files.releases==3);
        files.calls=files.releases=0;
        assert(!messiah_world_actor_load(world,cmp,sizeof cmp,7,0,1,1,position,0,NULL,angles,
            8,0x40,10000,100000,loader_read,loader_release,&files,&handle));
        assert(files.calls==3 && files.releases==3 && !files.active);
        MessiahWorldActor *actor=messiah_world_actor_get(world,handle);
        assert(actor && !memcmp(actor->rotation_delta,angles,sizeof angles));
        const MessiahModelInstanceView *instance=messiah_model_instance_get(actor->model_instance);
        const MessiahModelView *view=messiah_model_get(instance->model);
        assert(view->cache[808]==123 && view->vertices[0].position[0]==20);
        {
            uint16_t flags=0;uint8_t op[32]={4};op[4]=23;op[8]=40;
            assert(!messiah_model_instance_effect23(actor->model_instance,op,sizeof op,NULL));
            assert(messiah_model_instance_get(actor->model_instance)->effect_value==40);
            assert(!messiah_model_material_get(instance->model,0,&flags) && flags==0x84d2);
            assert(!messiah_model_material_set(instance->model,0,17));
            op[1]=1;op[8]=255;op[9]=255;
            assert(messiah_model_instance_effect23(actor->model_instance,op,sizeof op,NULL)==-1);
            assert(!messiah_model_material_get(instance->model,0,&flags) && flags==0x84d2);
            assert(messiah_model_instance_get(actor->model_instance)->effect_value==40);
        }

        uint64_t unchanged=999;
        assert(messiah_world_actor_load(world,cmp,sizeof cmp,7,0,1,1,position,0,NULL,NULL,
            8,0x40,10000,100000,loader_read,loader_release,&files,&unchanged)==-2);
        assert(unchanged==999 && files.calls==3 && messiah_world_actor_count(world)==1);
        assert(!messiah_world_actor_remove(world,handle));
        files.calls=files.releases=0;
        uint64_t replacement=0;
        assert(!messiah_world_actor_load(world,cmp,sizeof cmp,7,0,1,2,position,0,NULL,NULL,
            8,0x40,10000,100000,loader_read,loader_release,&files,&replacement));
        assert(replacement!=handle && !messiah_world_actor_get(world,handle));
        messiah_world_actors_destroy(world);
    }
    files.calls=files.releases=0;
    files.geometry_size=1;
    assert(messiah_actor_model_load(cmp,sizeof cmp,7,8,0x40,10000,
        loader_read,loader_release,&files,&out)==-1 && !out);
    assert(files.calls==2 && files.releases==2 && !files.active);
}
static void dcr_model_lifecycle(void) {
    uint8_t data[400]={1},cache[810]={0};
    putf(data+8,3);put16(data+28,1);put32(data+32,160);put32(data+36,320);
    put32(data+40,44);data[44]=1;put16(data+46,1);put32(data+80,84);
    data[84]=2;put32(data+88,96);data[102]=128;data[103]=100;
    put32(data+68,116);put16(data+118,1);
    put32(data+72,124);put16(data+126,2);put16(data+136,1);data[138]=128;
    /* Shared entries (part0,row0,record1), then (part0,row0,record0). */
    put16(data+320,10);putf(data+160,7);putf(data+296,4);
    put16(cache,1);put16(cache+2,3);put16(cache+4,5);put16(cache+6,128);
    put16(cache+8,100);put16(cache+12,256);put16(cache+14,201);
    put16(cache+16,2);put16(cache+18,1);cache[808]=123;
    loader_lifecycle(data,sizeof data,cache,sizeof cache);
    MessiahModel *model=NULL;
    assert(!messiah_model_create_cached(data,sizeof data,cache,sizeof cache,2,8,0x40,17,100,&model));
    const MessiahModelView *v=messiah_model_get(model);
    assert(v && v->node_count==1 && v->spans.vertex_count==1 && v->vertices[0].position[0]==20);
    assert(v->part_count==1 && v->texture_count==1 && v->material_flags==17);
    uint8_t part_high=v->geometry[65];
    assert(!messiah_model_part_chroma(model,1,0x80) && v->geometry[65]==(part_high|4));
    assert(!messiah_model_part_chroma(model,2,0) && v->geometry[65]==(part_high|4));
    assert(!messiah_model_part_chroma(model,0,0x100) && v->geometry[65]==(part_high&~4));
    assert(v->geometry[64]==data[64] && messiah_model_part_chroma(model,UINT32_MAX,0)==-1);
    assert(v->geometry[102]==67 && v->geometry[103]==54);
    assert(v->groups[0].records_offset==96 && v->groups[0].record_count==2);
    float value;memcpy(&value,v->geometry+160,4);assert(value==14);
    memcpy(&value,v->geometry+8,4);assert(value==60);
    float pose[12]={1,0,0,0,1,0,0,0,1,3,0,0};
    /* This reference-only fixture has a self-peer table, not a valid seam.
     * Verify rejection, then use a separate seam-free model for mesh checks. */
    MessiahModelMesh *mesh=NULL;
    assert(messiah_model_mesh_create(model,pose,1,0,10000,&mesh)==-1 && !mesh);
    put32(data+72,0);MessiahModel *meshmodel=NULL;
    assert(!messiah_model_create_cached(data,sizeof data,cache,sizeof cache,2,8,0x40,17,100,&meshmodel));
    uint8_t rigid_bytes[sizeof data];
    memcpy(rigid_bytes,data,sizeof data);
    put16(rigid_bytes+28,0);
    put16(rigid_bytes+96,(uint16_t)-50);put16(rigid_bytes+98,20);put16(rigid_bytes+100,10);
    MessiahModel *rigid=NULL;
    assert(!messiah_model_create_cached(rigid_bytes,sizeof rigid_bytes,cache,sizeof cache,1,8,0,17,100,&rigid));
    MessiahModelMesh *object=NULL;
    assert(!messiah_model_mesh_create(rigid,NULL,0,0,10000,&object));
    assert(object->point_count==2 && object->triangle_count==1);
    const MessiahSkinPoint *first=object->points;
    assert(first->position[0]==-5 && first->position[1]==2 && first->position[2]==1);
    assert(first->uv[0]==67 && first->uv[1]==54);
    messiah_model_mesh_destroy(object);messiah_model_destroy(rigid);
    put32(data+72,124);
    assert(!messiah_model_mesh_create(meshmodel,pose,1,0,10000,&mesh));
    messiah_model_destroy(meshmodel);
    assert(mesh->point_count==2 && mesh->triangle_count==1);
    assert(mesh->points[0].position[0]==23 && mesh->points[0].uv[0]==67);
    assert(mesh->triangles[0].index[1]==1 && mesh->triangles[0].part==0);
    MessiahModelMesh *kept=mesh;
    assert(messiah_model_mesh_create(model,pose,1,0,0,&mesh)==-1 && mesh==kept);
    pose[0]=NAN;
    assert(messiah_model_mesh_create(model,pose,1,0,10000,&mesh)==-1 && mesh==kept);
    pose[0]=1;
    MessiahModelSeamReference ref;
    assert(!messiah_model_seam_reference(model,0,0,-1,&ref));
    assert(ref.part==0 && ref.group==0 && ref.record==1 && ref.record_offset==106);
    assert(ref.u==67 && ref.v==5);
    MessiahModelSeamReference oldref=ref;
    assert(messiah_model_seam_reference(model,0,0,1,&ref)==-1);
    assert(messiah_model_seam_reference(model,0,2,-1,&ref)==-1);
    assert(messiah_model_seam_reference(model,1,0,-1,&ref)==-1);
    assert(messiah_model_seam_reference(model,0,0,-2,&ref)==-1);
    assert(!memcmp(&oldref,&ref,sizeof ref));
    assert(!messiah_model_seam_reference(model,0,1,0,&ref) && ref.record_offset==96);
    MessiahModel *before=model;
    assert(messiah_model_create_cached(data,sizeof data,cache,sizeof cache-1,2,8,0x40,17,100,&model)==-1 && model==before);
    assert(messiah_model_create_cached(data,sizeof data,cache,sizeof cache,2,8,0x40,17,0,&model)==-2 && model==before);
    assert(messiah_model_create_cached(data,sizeof data,cache,sizeof cache,NAN,8,0x40,17,100,&model)==-1 && model==before);
    MessiahModel *shared=NULL;
    assert(!messiah_model_create_shared(data,sizeof data,model,2,0x40,100,&shared));
    const MessiahModelView *sv=messiah_model_get(shared);
    assert(sv->flags==0xc0 && sv->texture_count==1 && sv->material_flags==17);
    assert(sv->parts[0].x==0 && sv->parts[0].y==0 && sv->parts[0].texture==0);
    assert(sv->parts[0].width==2 && sv->parts[0].height==1);
    assert(sv->parts[0].source_width==256 && sv->parts[0].source_height==256);
    assert(sv->cache!=v->cache && !memcmp(sv->cache,v->cache,v->cache_size));
    MessiahModel *shared_before=shared;
    assert(messiah_model_create_shared(data,sizeof data,NULL,2,0x40,100,&shared)==-1 && shared==shared_before);
    assert(messiah_model_create_shared(data,sizeof data,model,2,0x40,0,&shared)==-2 && shared==shared_before);
    {
        uint16_t flags=999;
        assert(!messiah_model_material_get(shared,0,&flags) && flags==17);
        assert(!messiah_model_material_set(shared,0,0x84d2));
        assert(!messiah_model_material_get(model,0,&flags) && flags==0x84d2);
        MessiahModel *sibling=NULL;
        assert(!messiah_model_create_shared(data,sizeof data,model,2,0x40,100,&sibling));
        assert(!messiah_model_material_get(sibling,0,&flags) && flags==0x84d2);
        assert(!messiah_model_material_set(model,0,17));
        assert(!messiah_model_material_get(sibling,0,&flags) && flags==17);
        flags=999;
        assert(messiah_model_material_get(shared,1,&flags)==-1 && flags==999);
        assert(messiah_model_material_set(shared,1,0)==-1);
        messiah_model_destroy(sibling);
    }
    messiah_model_destroy(shared);
    MessiahModel *second=NULL;
    assert(!messiah_model_create_cached(data,sizeof data,cache,sizeof cache,0.5f,8,0x400,0,100,&second));
    const MessiahModelView *other=messiah_model_get(second);
    assert(other->geometry!=v->geometry && other->cache!=v->cache && !other->vertices);
    assert(other->geometry[102]==131 && other->geometry[103]==132);
    messiah_model_destroy(second);
    /* One cyclic row with both cap flags exercises closing UV and winding. */
    put16(data+46,0);put16(data+64,3);put32(data+72,0);
    MessiahModel *capped=NULL;MessiahModelMesh *capmesh=NULL;
    assert(!messiah_model_create_cached(data,sizeof data,cache,sizeof cache,1,8,0x40,0,100,&capped));
    assert(!messiah_model_mesh_create(capped,pose,1,0,10000,&capmesh));
    assert(capmesh->point_count==3 && capmesh->triangle_count==2);
    assert(capmesh->points[2].uv[0]==131 && capmesh->points[2].uv[1]==capmesh->points[0].uv[1]);
    assert(!memcmp(capmesh->points[0].position,capmesh->points[2].position,12));
    assert(capmesh->triangles[0].index[1]==1 && capmesh->triangles[0].index[2]==2);
    assert(capmesh->triangles[1].index[1]==2 && capmesh->triangles[1].index[2]==1);
    messiah_model_destroy(capped);messiah_model_mesh_destroy(capmesh);
    memset(data,0,sizeof data);memset(cache,0,sizeof cache);
    assert(v->geometry[102]==67 && v->cache[808]==123 && v->vertices[0].position[0]==20);
    messiah_model_destroy(model);messiah_model_destroy(NULL);assert(!messiah_model_get(NULL));
    assert(mesh->points[0].position[0]==23 && mesh->triangles[0].index[1]==1);
    messiah_model_mesh_destroy(mesh);messiah_model_mesh_destroy(NULL);
}
static void model_instance_lifecycle(void) {
    uint8_t data[200]={0},cache[2]={0};put32(data+32,44);put32(data+36,184);
    MessiahModel *model=NULL;
    assert(!messiah_model_create_cached(data,sizeof data,cache,sizeof cache,1,8,0,0,100,&model));
    MessiahModelInstance *first=NULL,*second=NULL;
    assert(!messiah_model_instance_create(model,0,0,4*1024*1024,&first));
    MessiahModelInstanceView *v=messiah_model_instance_get(first);
    assert(v->model==model && v->flags==0x25 && v->channel_mask==65535 && v->opacity==255);
    assert(v->record_capacity==15200 && v->vector_capacity==19000 && v->index_capacity==11400);
    assert(v->records && v->vectors && v->indices && v->pairs && v->factors[3]==1);
    memset(v->vectors,0x5a,v->vector_capacity*12);
    MessiahModelInstance *before=first;
    assert(messiah_model_instance_create(model,0,0,0,&first)==-2 && first==before);
    assert(messiah_model_instance_create(NULL,0,0,SIZE_MAX,&first)==-1 && first==before);
    assert(!messiah_model_instance_create(model,0x20,65535,4096,&second));
    MessiahModelInstanceView *s=messiah_model_instance_get(second);
    assert(!s->records && !s->vectors && !s->indices && !s->pairs && !s->vector_capacity);
    messiah_model_instance_destroy(second);
    assert(!messiah_model_instance_create(model,0,100,100000,&second));
    s=messiah_model_instance_get(second);
    assert(s->vector_capacity==120 && s->record_capacity==96 && s->index_capacity==72);
    assert(s->records!=v->records && s->vectors!=v->vectors);
    messiah_model_instance_destroy(second);
    assert(((uint8_t *)v->vectors)[v->vector_capacity*12-1]==0x5a);
    MessiahActorInstance actor={0};MessiahActorModelSpec spec={0};
    spec.instance_capacity[0]=100;spec.instance_capacity[1]=200;spec.instance_capacity[2]=300;
    for (unsigned q=0;q<3;++q) {
        assert(!messiah_model_instance_create_for_actor(model,&spec,&actor,q,100000,&second));
        assert(messiah_model_instance_get(second)->vector_capacity==120*(q+1));
        messiah_model_instance_destroy(second);
    }
    assert(messiah_model_instance_create_for_actor(model,&spec,&actor,3,SIZE_MAX,&first)==-1 && first==before);
    actor.definition.actor_id=1;
    assert(messiah_model_instance_create_for_actor(model,&spec,&actor,0,SIZE_MAX,&first)==-1 && first==before);
    actor.definition=spec.definition;actor.actor_flags=0x20;
    assert(!messiah_model_instance_create_for_actor(model,&spec,&actor,0,4096,&second));
    assert(!messiah_model_instance_get(second)->vectors);
    messiah_model_instance_destroy(second);
    messiah_model_instance_destroy(first);messiah_model_instance_destroy(NULL);
    messiah_model_destroy(model);assert(!messiah_model_instance_get(NULL));
}
static void topology_join_boundaries(void) {
    uint8_t a[40]={0},b[50]={0};
    for (unsigned i=0;i<3;++i) {a[i*10+6]=(uint8_t)(i*80);put16(a+i*10+8,256);}
    for (unsigned i=0;i<4;++i) {b[i*10+6]=(uint8_t)(i*60);put16(b+i*10+8,256);}
    MessiahPackedTriangle out[9],saved[9];memset(out,0xa5,sizeof out);
    size_t written=99;
    assert(!messiah_topology_join(a,sizeof a,3,b,sizeof b,4,123,sizeof out,out,9,&written));
    assert(written==7);
    for (size_t i=0;i<written;++i) {
        assert(out[i].material==123 && (out[i].flags&0x4000));
        for (unsigned j=0;j<3;++j) assert(out[i].index[j]<9);
    }
    memcpy(saved,out,sizeof out);size_t old=written;
    assert(messiah_topology_join(a,30,3,b,sizeof b,4,123,sizeof out,out,9,&written)==-1);
    assert(messiah_topology_join(a,sizeof a,3,b,sizeof b,4,123,sizeof out-1,out,9,&written)==-1);
    assert(messiah_topology_join(a,sizeof a,3,b,sizeof b,4,123,sizeof out,out,8,&written)==-1);
    for (unsigned i=0;i<3;++i) put16(a+i*10+8,0);
    assert(messiah_topology_join(a,sizeof a,3,b,sizeof b,4,123,sizeof out,out,9,&written)==-1);
    assert(written==old && !memcmp(out,saved,sizeof out));
}
static void topology_row_boundaries(void) {
    uint8_t flags[6]={2,2,3,2,2,2};uint32_t out=99;
    assert(!messiah_topology_next_row(0,0x48000,0x60000,0,flags,6,&out));
    assert(out==0x20000 && flags[1]==0 && flags[2]==3 && flags[3]==2);
    assert(!messiah_topology_next_row(0,0x48000,0x60000,0x100,NULL,0,&out));
    assert(out==0x48000);
    flags[1]=2;uint8_t saved[6];memcpy(saved,flags,6);out=99;
    assert(messiah_topology_next_row(0,0x48000,0x60000,0,flags,3,&out)==-1);
    assert(out==99 && !memcmp(saved,flags,6));
    assert(messiah_topology_next_row(INT32_MAX,1,0,0,flags,6,&out)==-1);
    assert(messiah_topology_next_row(0,0,0,0,flags,6,&out)==-1);
    assert(out==99 && !memcmp(saved,flags,6));
    assert(!messiah_topology_next_row(0,0x48000,0x18000,0,flags,6,&out));
    assert(out==0x48000 && !memcmp(saved,flags,6));
}
static void topology_boundaries(void) {
    MessiahTriangle triangles[6],saved[6];
    assert(!messiah_topology_rows(3,triangles,6));
    const uint32_t expected[18]={0,3,2,3,5,2,0,1,3,3,1,4,1,2,4,4,2,5};
    assert(!memcmp(triangles,expected,sizeof expected));
    memcpy(saved,triangles,sizeof saved);
    assert(messiah_topology_rows(3,triangles,5)==-1);
    assert(messiah_topology_rows(0,triangles,6)==-1);
    assert(messiah_topology_rows((size_t)UINT32_MAX,triangles,SIZE_MAX)==-1);
    assert(!memcmp(triangles,saved,sizeof saved));
    uint8_t table[12]={0};put16(table+2,2);put16(table+4,1);
    put16(table+6,1);put16(table+8,2);put16(table+10,3);
    assert(messiah_topology_indexed(table,12,2,3,triangles,6)==-1);
    assert(!memcmp(triangles,saved,sizeof saved));
    assert(messiah_topology_indexed(table,11,2,4,triangles,6)==-1);
    assert(messiah_topology_indexed(table,12,2,4,triangles,1)==-1);
    assert(!memcmp(triangles,saved,sizeof saved));
    assert(!messiah_topology_indexed(table,12,2,4,triangles,6));
    assert(triangles[0].index[1]==2 && triangles[0].index[2]==1 && triangles[1].index[2]==3);
    assert(!messiah_topology_indexed(NULL,0,0,0,NULL,0));
}
static void skin_boundaries(void) {
    uint8_t record[10]={0};put16(record+2,1);put16(record+4,65535);record[6]=255;record[7]=73;
    MessiahDcrVertex vertices[2]={{{2,4,6},0.25f,0,{0}},{{4,8,12},0.75f,1,{0}}};
    float poses[24]={1,0,0,0,1,0,0,0,1,8,0,0,1,0,0,0,1,0,0,0,1,0,4,0};
    MessiahSkinPoint point;
    assert(!messiah_skin_record(record,10,vertices,2,poses,2,1,&point));
    assert(point.position[0]==5.5f && point.position[1]==10 && point.position[2]==10.5f);
    assert(point.uv[0]==255 && point.uv[1]==73);
    assert(!messiah_skin_record(record,10,vertices,2,poses,2,0,&point));
    assert(point.position[0]==10 && point.position[1]==4 && point.position[2]==6);
    MessiahSkinPoint saved=point;
    put16(record+2,65534);
    assert(messiah_skin_record(record,10,vertices,2,poses,2,1,&point)==-1);
    assert(!memcmp(&point,&saved,sizeof point));
    /* Unweighted intentionally ignores extra references and weight. */
    vertices[0].weight=NAN;
    assert(!messiah_skin_record(record,10,vertices,2,poses,2,0,&point));
    assert(messiah_skin_record(record,10,vertices,2,poses,2,1,&point)==-1);
    assert(!memcmp(&point,&saved,sizeof point));
    vertices[0].weight=1;vertices[0].node=2;
    assert(messiah_skin_record(record,10,vertices,2,poses,2,0,&point)==-1);
    vertices[0].node=0;poses[0]=INFINITY;
    assert(messiah_skin_record(record,10,vertices,2,poses,2,0,&point)==-1);
    assert(messiah_skin_record(record,9,vertices,2,poses,2,0,&point)==-1);
    assert(!memcmp(&point,&saved,sizeof point));
}
static void pose_math_boundaries(void) {
    const float basis[12]={1,0,0,0,1,0,0,0,1,100,200,300};
    float effective[12],turn[12]={0,0,-1,0,1,0,1,0,0,0,0,0};
    assert(!messiah_pose_action_transform(0,basis,NULL,effective));
    assert(!memcmp(effective,basis,sizeof effective));
    assert(!messiah_pose_action_transform(1,basis,turn,turn));
    assert(turn[2]==-1 && turn[6]==1 && turn[9]==100 && turn[10]==200 && turn[11]==300);
    turn[0]=NAN;
    assert(messiah_pose_action_transform(1,basis,turn,effective)==-1);
    assert(!memcmp(effective,basis,sizeof effective));
    const int16_t motion[3]={10,20,-30};const float velocity[3]={1,2,3};
    MessiahRootMotion movement={{4,5,6},{10,20,30}};
    assert(!messiah_pose_root_motion(0,0,motion,velocity,basis,&movement));
    assert(movement.delta[1]==0 && movement.position[0]==16 && movement.position[1]==24 && movement.position[2]==36);
    movement=(MessiahRootMotion){{4,5,6},{10,20,30}};
    assert(!messiah_pose_root_motion(0x80,0,motion,velocity,basis,&movement));
    assert(movement.position[1]==29 && movement.delta[1]==5);
    assert(!messiah_pose_root_motion(4,0x4000,motion,velocity,NULL,&movement));
    assert(movement.delta[0]==0 && movement.delta[1]==0 && movement.delta[2]==0 && movement.position[1]==29);
    MessiahRootMotion saved_motion=movement;float bad_velocity[3]={1,NAN,3};
    assert(messiah_pose_root_motion(0,0,motion,bad_velocity,basis,&movement)==-1);
    assert(!memcmp(&movement,&saved_motion,sizeof movement));

    float orientation[12]={1,0,0,0,1,0,0,0,1,10,20,30},rotation[12];
    for (unsigned i=0;i<12;++i) rotation[i]=(float)i;
    float old_rotation[12];memcpy(old_rotation,rotation,sizeof rotation);
    assert(!messiah_pose_end_rotation(0,orientation,rotation));
    assert(!memcmp(rotation,old_rotation,sizeof rotation));
    assert(!messiah_pose_end_rotation(90,orientation,rotation));
    assert(fabsf(orientation[0])<1e-6f && orientation[2]==-1 && orientation[6]==1);
    assert(orientation[9]==10 && orientation[10]==20 && orientation[11]==30);
    float old_orientation[12];memcpy(old_orientation,orientation,sizeof orientation);
    assert(messiah_pose_end_rotation(90,orientation,orientation)==-1);
    assert(!memcmp(orientation,old_orientation,sizeof orientation));
    orientation[0]=NAN;memcpy(old_orientation,orientation,sizeof orientation);
    memcpy(old_rotation,rotation,sizeof rotation);
    assert(messiah_pose_end_rotation(90,orientation,rotation)==-1);
    assert(!memcmp(orientation,old_orientation,sizeof orientation) && !memcmp(rotation,old_rotation,sizeof rotation));

    MessiahAnimationSequence scale_sequence={0};float height=4,scale=99;
    memcpy(&scale_sequence.field4,&height,4);
    assert(!messiah_pose_animation_scale(2,&scale_sequence,&scale) && scale==0.5f);
    height=0;memcpy(&scale_sequence.field4,&height,4);
    assert(messiah_pose_animation_scale(2,&scale_sequence,&scale)==-1 && scale==0.5f);
    height=1e-6f;memcpy(&scale_sequence.field4,&height,4);
    assert(messiah_pose_animation_scale(2,&scale_sequence,&scale)==-1 && scale==0.5f);
    height=INFINITY;memcpy(&scale_sequence.field4,&height,4);
    assert(messiah_pose_animation_scale(2,&scale_sequence,&scale)==-1 && scale==0.5f);
    height=-4;memcpy(&scale_sequence.field4,&height,4);
    assert(!messiah_pose_animation_scale(2,&scale_sequence,&scale) && scale==-0.5f);
    assert(messiah_pose_animation_scale(NAN,&scale_sequence,&scale)==-1 && scale==-0.5f);

    float identity[12]={1,0,0,0,1,0,0,0,1,0,0,0};
    float q[4]={0,0,0,2},out[12],saved[12];
    assert(!messiah_pose_quaternion(q,out) && !memcmp(out,identity,sizeof out));
    q[2]=1;q[3]=1;assert(!messiah_pose_quaternion(q,out));
    assert(out[0]==0 && out[1]==-1 && out[3]==1 && out[4]==0 && out[8]==1);
    out[9]=10;out[10]=20;out[11]=30;identity[9]=1;
    float result[12];assert(!messiah_pose_compose(identity,out,result));
    assert(result[9]==10 && result[10]==19 && result[11]==30);
    memcpy(saved,result,sizeof saved);
    assert(!messiah_pose_compose(identity,out,identity) && !memcmp(identity,saved,sizeof saved));
    q[0]=q[1]=q[2]=q[3]=0;
    assert(messiah_pose_quaternion(q,result)==-1 && !memcmp(result,saved,sizeof saved));
    q[3]=NAN;assert(messiah_pose_quaternion(q,result)==-1 && !memcmp(result,saved,sizeof saved));
    q[3]=1;memcpy(result,q,sizeof q);
    assert(!messiah_pose_quaternion(result,result));
    assert(result[0]==1 && result[4]==1 && result[8]==1);
    memcpy(saved,result,sizeof saved);out[11]=INFINITY;
    assert(messiah_pose_compose(identity,out,result)==-1 && !memcmp(result,saved,sizeof saved));
    out[11]=0;identity[0]=0x1p127f;out[0]=4;
    assert(messiah_pose_compose(identity,out,result)==-1 && !memcmp(result,saved,sizeof saved));
}
static void pose_frame_boundaries(void) {
    /* Two individually valid single-row resources exercise a part boundary. */
    uint8_t bytes[2][32]={{0}};
    MessiahAnimation parts[2]; MessiahAnimationSequence seq;
    for (unsigned n=0;n<2;++n) {
        put16(bytes[n],1);put16(bytes[n]+2,1);put16(bytes[n]+8,1);
        put16(bytes[n]+14,n*100);put16(bytes[n]+16,n*200);
        put16(bytes[n]+18,n*300);put32(bytes[n]+20,24);
        assert(!messiah_animation_open(parts+n,bytes[n],sizeof bytes[n]));
    }
    assert(!messiah_animation_sequence_open(&seq,parts,2));
    MessiahPoseFrame out;
    assert(!messiah_pose_frame(&seq,0x8000,&out));
    assert(out.row==0 && out.fraction==0.5f && out.packed_frame==0x8000);
    assert(out.root[0]==5 && out.root[1]==10 && out.root[2]==15);
    assert(!messiah_pose_frame(&seq,0x18000,&out));
    assert(out.row==1 && out.root[0]==15 && out.root[1]==30 && out.root[2]==45);
    assert(!messiah_pose_frame(&seq,0xffff8000,&out));
    assert(out.row==1 && out.packed_frame==0x10000 && out.fraction==0.5f);
    assert(out.root[0]==15 && out.root[1]==30 && out.root[2]==45);
    assert(!messiah_pose_frame(&seq,out.packed_frame,&out));
    assert(out.fraction==0 && out.root[0]==10);
    MessiahPoseFrame saved=out;
    assert(messiah_pose_frame(NULL,0,&out)==-1 && !memcmp(&out,&saved,sizeof out));
    assert(messiah_pose_frame(&seq,0,NULL)==-1);
    seq.field0=0;
    assert(messiah_pose_frame(&seq,0,&out)==-1 && !memcmp(&out,&saved,sizeof out));
    seq.field0=3;
    assert(messiah_pose_frame(&seq,0,&out)==-1 && !memcmp(&out,&saved,sizeof out));
    assert(!messiah_animation_sequence_open(&seq,parts,1));
    assert(messiah_pose_frame(&seq,0,&out)==-1 && !memcmp(&out,&saved,sizeof out));
    assert(!messiah_animation_sequence_open(&seq,parts,2));
    parts[1].size=12; /* Later row fails without partially replacing output. */
    assert(messiah_pose_frame(&seq,0x8000,&out)==-1 && !memcmp(&out,&saved,sizeof out));
}
static void pose_evaluation_boundaries(void) {
    uint8_t animation[52]={0},nodes[280]={0};
    put16(animation,2);put16(animation+2,2);put16(animation+8,2);
    put32(animation+20,36);put32(animation+32,36);
    put16(animation+42,16384);put16(animation+50,16384);
    put16(animation+30,100); /* Row1 root z=10. */
    put16(nodes+12,65535);putf(nodes+144,2);
    MessiahAnimation part;MessiahAnimationSequence seq;
    assert(!messiah_animation_open(&part,animation,sizeof animation));
    assert(!messiah_animation_sequence_open(&seq,&part,1));
    MessiahPoseState state={0};state.flags=1|4;
    state.world[0]=state.world[4]=state.world[8]=1;state.world[9]=7;
    state.delta[0]=123;state.packed_frame=0x8000;
    float view[12]={1,0,0,0,1,0,0,0,1,0,0,3},poses[24],vp[24];
    assert(!messiah_pose_evaluate(nodes,sizeof nodes,2,&seq,0,1,NULL,0,1,
        view,192,&state,poses,24,vp,24));
    assert(state.flags==4 && state.delta[0]==123 && state.previous_root[2]==5);
    assert(poses[9]==7 && poses[22]==2 && vp[23]==3);
    state.packed_frame=0x10000;
    assert(!messiah_pose_evaluate(nodes,sizeof nodes,2,&seq,0,1,NULL,0,1,
        view,192,&state,poses,24,vp,24));
    assert(state.delta[2]==5);
    MessiahPoseState saved=state;float before[24],beforeview[24];
    memcpy(before,poses,sizeof poses);memcpy(beforeview,vp,sizeof vp);
    for (unsigned failure=0;failure<6;++failure) {
        size_t limit=192;const float *v=view;size_t capacity=24;
        if (failure==0) limit=191;
        if (failure==1) put16(nodes+152,1); /* Self-parent. */
        if (failure==2) put16(animation+50,0); /* Invalid second node, after root. */
        if (failure==3) v=NULL;
        if (failure==4) capacity=23;
        if (failure==5) state.flags|=0x10000;
        MessiahPoseState input=state;
        assert(messiah_pose_evaluate(nodes,sizeof nodes,2,&seq,0,1,NULL,0,1,
            v,limit,&state,poses,capacity,vp,24)==-1);
        assert(!memcmp(&state,&input,sizeof state));
        assert(!memcmp(poses,before,sizeof poses) && !memcmp(vp,beforeview,sizeof vp));
        state=saved;put16(nodes+152,0);put16(animation+50,16384);
    }
}
static void pose_interpolation_boundaries(void) {
    float a[4]={0,0,0,1},b[4]={0,0,0,-1},out[4],saved[4];
    assert(!messiah_pose_interpolate(a,b,0.5f,out));
    assert(out[0]==0 && out[1]==0 && out[2]==0 && out[3]==1);
    b[2]=1;b[3]=0;
    assert(!messiah_pose_interpolate(a,b,0.5f,out));
    assert(fabsf(out[2]-0.70710678f)<1e-7f && fabsf(out[3]-0.70710678f)<1e-7f);
    memcpy(saved,out,sizeof out);
    assert(!messiah_pose_interpolate(a,b,0.5f,a) && !memcmp(a,saved,sizeof a));
    assert(messiah_pose_interpolate(a,b,NAN,out)==-1 && !memcmp(out,saved,sizeof out));
    b[0]=INFINITY;
    assert(messiah_pose_interpolate(a,b,0.5f,out)==-1 && !memcmp(out,saved,sizeof out));
    memset(a,0,sizeof a);memset(b,0,sizeof b);
    assert(!messiah_pose_interpolate(a,b,0.5f,out));
    assert(!memcmp(out,a,sizeof out));
    a[3]=2;b[3]=4;
    assert(!messiah_pose_interpolate(a,b,2,out) && out[3]==6);
}
static int load_advance(void *context,const MessiahScnInitial *state,int32_t budget,int32_t *used,int *ready) {
    (void)context;(void)state;assert(budget==9);*used=7;*ready=1;return 0;
}
static int load_finish(void *context,const MessiahScnInitial *state) {
    assert(!state->loaded && !state->entry.enabled);return *(int *)context;
}
static int load_restore(void *context,MessiahScnInitial *state) {
    (void)context;assert(state->loaded && !state->entry.enabled);state->entry.enabled=42;return 0;
}
static void scn_lookup(void) {
    MessiahScnInitial entries[3]={0};
    strcpy(entries[0].entry.filename,"ROOM.3dx");entries[0].next=SIZE_MAX;
    strcpy(entries[1].entry.filename,"ROOM.other");entries[1].next=0;
    strcpy(entries[2].entry.filename,"room.3dx");entries[2].next=1;
    MessiahScnRegistry registry={entries,3,2,3};uint32_t token=99;
    assert(!messiah_scn_lookup(&registry,(const uint8_t *)"ROOM",4,&token) && token==2);
    assert(!messiah_scn_lookup(&registry,(const uint8_t *)"room.any",8,&token) && token==3);
    assert(!messiah_scn_lookup(&registry,(const uint8_t *)"Room",4,&token) && token==0);
    assert(!messiah_scn_lookup(&registry,NULL,0,&token) && token==0);
    token=99;registry.budget=1;
    assert(messiah_scn_lookup(&registry,(const uint8_t *)"ROOM",4,&token)==-2 && token==99);
    registry.budget=3;entries[2].next=5;
    assert(messiah_scn_lookup(&registry,(const uint8_t *)"ROOM",4,&token)==-1 && token==99);
    entries[2].next=2;
    assert(messiah_scn_lookup(&registry,(const uint8_t *)"ROOM",4,&token)==-2 && token==99);
    entries[2].next=1;memset(entries[2].entry.filename,'x',16);
    assert(messiah_scn_lookup(&registry,(const uint8_t *)"ROOM",4,&token)==-1 && token==99);
    assert(messiah_scn_lookup(&registry,(const uint8_t *)"A\0B",3,&token)==-1 && token==99);
}
static void scn_boundaries(void) {
    uint8_t data[44]={0};put16(data,1);put16(data+2,127);
    put16(data+8,99);put16(data+10,0x8001);memcpy(data+12,"room.3dx",9);
    data[28]=1;data[29]=1;data[31]=7;data[32]=13;
    put32(data+36,0xdeadbeef);put32(data+40,0x12345678);
    MessiahScn view={0};MessiahScnEntry entry;MessiahScnInitial initial;
    assert(!messiah_scn_open(data,sizeof data,&view));
    size_t start=99;
    assert(!messiah_scn_spawn_index(&view,&start) && start==0);
    data[28]=0;start=99;
    assert(messiah_scn_spawn_index(&view,&start)==1 && start==99);
    data[28]=1;
    assert(!messiah_scn_entry(&view,0,&entry));
    assert(entry.id==99 && entry.owner_flags==0x8001 && entry.serialized_model==0xdeadbeef);
    assert(!messiah_scn_initial(&view,0,SIZE_MAX,&initial));
    assert(initial.next==SIZE_MAX && !initial.loaded && initial.entry.serialized_loaded==7);
    assert(initial.entry.opaque[0]==13 && initial.entry.opaque[1]==255 && data[33]==0);
    {
        int fail=1;int32_t used=99;MessiahScnInitial saved=initial;
        MessiahScnLoadServices services={&fail,load_advance,load_finish,load_restore};
        assert(messiah_scn_load(&initial,9,&services,&used)==-1);
        assert(used==99 && !memcmp(&initial,&saved,sizeof initial));
        fail=0;assert(!messiah_scn_load(&initial,9,&services,&used));
        assert(used==7 && initial.loaded==1 && initial.entry.enabled==42);
        initial=saved;
    }
    MessiahScnInitial prior=initial;
    assert(messiah_scn_initial(&view,0,1,&initial)==-1 && !memcmp(&initial,&prior,sizeof prior));
    MessiahScn saved=view;
    assert(messiah_scn_open(data,sizeof data-1,&view)==-1 && !memcmp(&view,&saved,sizeof view));
    memset(data+12,'x',16);
    assert(messiah_scn_open(data,sizeof data,&view)==-1 && !memcmp(&view,&saved,sizeof view));
    assert(messiah_scn_entry(&view,0,&entry)==-1);
}
static void object_queue_ownership(void) {
    MessiahObjectQueueEntry entries[2]={0};MessiahObjectQueue q={entries,0,2};
    float position[3]={1,2,3};
    assert(!messiah_object_queue_add(&q,7,8,NULL,9));
    assert(!q.entries[0].position_known);
    assert(!messiah_object_queue_add(&q,17,8,position,19) && q.count==1);
    assert(q.entries[0].owner==7 && q.entries[0].flags==9 && !q.entries[0].position_known);
    assert(!messiah_object_queue_add(&q,17,18,position,19));position[0]=44;
    assert(q.entries[1].position_known && q.entries[1].position[0]==1);
    MessiahObjectQueueEntry saved[2];memcpy(saved,entries,sizeof entries);
    assert(messiah_object_queue_add(&q,0,28,NULL,0)==-2 && q.count==2);
    assert(!memcmp(saved,entries,sizeof entries));
    assert(!messiah_object_queue_add(&q,0,8,NULL,0) && q.count==2);
    messiah_object_queue_clear(&q);assert(!q.count);
    assert(!messiah_object_queue_add(&q,27,8,position,29) && q.count==1);
    assert(q.entries[0].owner==27 && q.entries[0].position[0]==44);
}
static void test_object_segment(void) {
    MessiahTriggerNode nodes[]={{.next=1},{.next=2,.flags=2},{.next=3,.flags=2},{.next=SIZE_MAX}};
    MessiahTriggerAnimationLink links[]={{0,1},{SIZE_MAX,1},{1,1},{2,1}};
    Messiah3dxObjectAnimation tracks[3]={0};
    MessiahTriggerScene scene={.nodes=nodes,.links=links,.resources=tracks,.count=4,.mesh_count=3};
    assert(!messiah_trigger_scene_segment(&scene,0,8,40));
    for (size_t i=0;i<2;++i) assert(tracks[i].first_segment==8 && tracks[i].last_segment==40);
    assert(!tracks[2].first_segment && !tracks[2].last_segment);
    assert(!messiah_trigger_scene_segment(&scene,1,2,5));
    assert(tracks[1].first_segment==8 && tracks[1].last_segment==40);
    assert(messiah_trigger_scene_segment(&scene,4,2,5)==-1);
}
static void test_object_phase(void) {
    uint8_t data[44+3*44]={0};
    data[12]=255;put16(data+22,65535);
    put16(data+44+12,364);put16(data+88+12,200);
    put32(data+88+20,UINT32_MAX);
    Messiah3dxObjectAnimation resource={.frames_offset=44,.last_keyframe=2};
    MessiahTriggerAnimation live={1,1,255};
    struct MessiahObjectClock clock={0,0,1};
    MessiahTriggerScene scene={.mesh_count=1,.resources=&resource,.animations=&live,.clocks=&clock,
        .source={.data=data,.size=sizeof data}};
    messiah_trigger_scene_tick_clocks(&scene);assert(clock.phase==0 && clock.known);
    scene.process_keyframes=1;clock.flags=0x40;
    messiah_trigger_scene_tick_clocks(&scene);assert(!clock.flags && clock.phase==0);
    for (unsigned tick=0;tick<180;++tick) messiah_trigger_scene_tick_clocks(&scene);
    assert(clock.phase==65520 && clock.known);
    messiah_trigger_scene_tick_clocks(&scene);assert(clock.phase==65536 && clock.known);
    messiah_trigger_scene_tick_clocks(&scene);assert(clock.phase==65736 && clock.known);
    scene.process_keyframes=0;
    messiah_trigger_scene_tick_clocks(&scene);assert(clock.phase==65736);
}
static void trigger_scene_ownership(void) {
    uint8_t data[1024]={0},original[1024];MessiahMesh mesh={0};mesh.object_offset=512;
    Messiah3dx view={0};view.data=data;view.size=sizeof data;view.geometry_end=128;view.meshes=&mesh;view.mesh_count=1;
    put16(data+2,1);put16(data+20,2);put16(data+26,1);put32(data+40,100);
    put16(data+512+208,7);put32(data+512+228,1);put16(data+152,65535);
    put16(data+164,1);put16(data+166,1);put32(data+192,UINT32_MAX);put16(data+218,1);
    data[128]=7;data[130]=8;put16(data+144,9);
    put16(data+228+42,8);put16(data+228+44,7);
    put16(data+296+42,2);put16(data+296+44,7);put32(data+364,0x3f800000);
    memcpy(original,data,sizeof data);
    MessiahTriggerScene *scene=NULL,*second=NULL;
    assert(!messiah_trigger_scene_create(&view,100,100000,&scene));
    assert(scene->count==2 && scene->mesh_count==1 && scene->camera_count==1 && scene->cameras[0].position[0]==1);
    assert(scene->animation_present[0] && scene->links[0].animation==0 && scene->links[1].animation==0);
    assert(scene->animations[0].state==7 && scene->animations[0].frame==9);
    assert(!messiah_trigger_scene_activate(scene,1,55,2,1,1));
    assert(scene->animations[0].state==1 && scene->animations[0].mode==2 && scene->animations[0].frame==55);
    MessiahTriggerActor actor={0};actor.body_radius=1;actor.actor_flags=0x2006;
    MessiahTriggerPass pass={0,1,SIZE_MAX,4,5};MessiahTriggerCameraControls controls={0};
    float target[3]={7,8,9};MessiahTriggerSceneReport report;
    scene->nodes[0].flags=0x808;
    assert(!messiah_trigger_scene_check(scene,&actor,&pass,&controls,target,100,&report));
    assert(report.visited==1 && report.hits==1 && report.stopped_index==SIZE_MAX && !actor.actor_flags);
    assert(scene->nodes[0].state&0x8000); /* live running animation suppresses actor188 update */
    scene->animations[0].state=0;
    assert(!messiah_trigger_scene_check(scene,&actor,&pass,&controls,target,100,&report) && actor.actor_flags==2);
    scene->nodes[0].flags=0x40;
    assert(!messiah_trigger_scene_check(scene,&actor,&pass,&controls,target,100,&report));
    assert(controls.locked && target[0]==1 && target[1]==0 && target[2]==0);
    scene->nodes[0].flags=0x801;scene->nodes[0].saved_distance=-7;
    scene->animations[0].state=0;
    scene->links[1].has_mesh=0;
    assert(messiah_trigger_scene_check(scene,&actor,&pass,&controls,target,100,&report)==-1);
    assert(scene->animations[0].state==0 && scene->animations[0].frame==55);
    scene->links[1].has_mesh=1;
    assert(!messiah_trigger_scene_check(scene,&actor,&pass,&controls,target,100,&report));
    assert(actor.actor_flags==2 && (scene->nodes[0].state&0x8000));
    assert(scene->animations[0].state==1 && scene->animations[0].mode==1 && scene->animations[0].frame==65529);
    /* No chain: mismatching direct ID leaves animation untouched. */
    scene->nodes[1].flags=0;scene->animations[0].state=0;scene->animations[0].frame=23;
    scene->resources[0].animation_id=123;
    assert(!messiah_trigger_scene_check(scene,&actor,&pass,&controls,target,100,&report));
    assert(scene->animations[0].state==0 && scene->animations[0].frame==23);
    scene->resources[0].animation_id=0;
    assert(!messiah_trigger_scene_check(scene,&actor,&pass,&controls,target,100,&report));
    assert(scene->animations[0].state==1 && scene->animations[0].frame==65529);
    scene->nodes[0].flags=4;actor.core_flags|=0x4000;actor.facing[0]=1;scene->contacts[0].direction[0]=1;
    assert(messiah_trigger_scene_check(scene,&actor,&pass,&controls,target,100,&report)==-3);
    assert(report.visited==1 && report.stopped_index==0 && !(scene->nodes[0].state&0x8000));
    MessiahObjectQueueEntry queued[1]={0};MessiahObjectQueue queue={queued,0,1};
    uint64_t objects[1]={123};MessiahTriggerObjectBindings bindings={&queue,456,objects,1};
    assert(!messiah_trigger_scene_check_objects(scene,&actor,&pass,&controls,target,100,&report,&bindings));
    assert(!(actor.core_flags&0x4000) && (actor.core_flags&0x2000000));
    assert(scene->nodes[0].state&0x8000);
    assert(queue.count==1 && queued[0].owner==456 && queued[0].object==123 && !queued[0].position_known);
    actor.core_flags|=0x4000;
    assert(!messiah_trigger_scene_check_objects(scene,&actor,&pass,&controls,target,100,&report,&bindings));
    assert(queue.count==1 && !(actor.core_flags&0x4000));
    /* Facing rejection keeps use bit; matching activation requires real queue capacity. */
    actor.core_flags|=0x4000;actor.facing[0]=0;scene->animations[0].state=0;
    assert(!messiah_trigger_scene_check_objects(scene,&actor,&pass,&controls,target,100,&report,&bindings));
    assert((actor.core_flags&0x4000) && !(scene->nodes[0].state&0x8000) && !scene->animations[0].state);
    actor.facing[0]=1;queue.count=0;queue.capacity=0;
    assert(messiah_trigger_scene_check_objects(scene,&actor,&pass,&controls,target,100,&report,&bindings)==-2);
    assert(!queue.count && (actor.core_flags&0x4000) && !scene->animations[0].state);
    /* ID mismatch still activates following flag2 nodes, without consuming use. */
    scene->resources[0].animation_id=123;scene->nodes[1].flags=2;
    assert(!messiah_trigger_scene_check_objects(scene,&actor,&pass,&controls,target,100,&report,&bindings));
    assert(!queue.count && (actor.core_flags&0x4000) && scene->animations[0].state==1);
    assert(!(scene->nodes[0].state&0x8000) && scene->animations[0].mode==1);
    assert(!messiah_trigger_scene_create(&view,100,scene->allocated_bytes,&second));
    assert(second->animations[0].state==7 && second->animations[0].frame==9 && !memcmp(original,data,sizeof data));
    MessiahTriggerScene *unchanged=second;
    assert(messiah_trigger_scene_create(&view,100,scene->allocated_bytes-1,&unchanged)==-2 && unchanged==second);
    assert(messiah_trigger_scene_create(&view,0,100000,&unchanged)==-2 && unchanged==second);
    messiah_trigger_scene_destroy(scene);messiah_trigger_scene_destroy(second);messiah_trigger_scene_destroy(NULL);
}
static void object_animation_boundaries(void) {
    uint8_t data[1024]={0};MessiahMesh mesh={0};mesh.object_offset=512;
    Messiah3dx view={0};view.data=data;view.size=sizeof data;view.geometry_end=128;view.meshes=&mesh;view.mesh_count=1;
    put32(data+40,100);put32(data+512+228,1);put16(data+128+24,65535);
    put16(data+128+36,1);put16(data+128+38,1);put16(data+128+30,7);
    data[128]=128;data[130]=255;put16(data+144,65535);
    put32(data+172+20,UINT32_MAX);put16(data+216+2,1);
    Messiah3dxObjectAnimation out;
    assert(!messiah_3dx_object_animation(&view,0,3,&out));
    assert(out.record_offset==128 && out.record_size==100 && out.frames_offset==172 && out.channels_offset==216);
    assert(out.linked_mesh==SIZE_MAX && out.state==128 && out.mode==255 && out.frame==65535 && out.animation_id==7 && !out.last_keyframe);
    Messiah3dxObjectAnimation before=out;
    assert(messiah_3dx_object_animation(&view,0,2,&out)==-2 && !memcmp(&before,&out,sizeof out));
    put32(data+192,1);
    assert(messiah_3dx_object_animation(&view,0,3,&out)==-1 && !memcmp(&before,&out,sizeof out));
    put32(data+192,UINT32_MAX);put32(data+40,99);
    assert(messiah_3dx_object_animation(&view,0,3,&out)==-1 && !memcmp(&before,&out,sizeof out));
    put32(data+512+228,0);
    assert(messiah_3dx_object_animation(&view,0,3,&out)==1 && !memcmp(&before,&out,sizeof out));
}
static void camera_points_boundaries(void) {
    uint8_t data[512]={0};Messiah3dx view={0};view.data=data;view.size=sizeof data;view.geometry_end=128;
    put16(data+24,1);put16(data+26,2);put32(data+192,0x3f800000);put32(data+208+4,0xc0000000);
    MessiahTriggerCameraPoint points[2]={0};size_t count=77;
    assert(!messiah_3dx_camera_points(&view,points,2,&count,2) && count==2);
    assert(points[0].position[0]==1 && points[1].position[1]==-2 && points[0].next==1 && points[1].next==SIZE_MAX);
    MessiahTriggerCameraPoint before[2];memcpy(before,points,sizeof before);count=77;
    assert(messiah_3dx_camera_points(&view,points,1,&count,2)==-2 && count==77 && !memcmp(before,points,sizeof before));
    assert(messiah_3dx_camera_points(&view,points,2,&count,1)==-2 && count==77 && !memcmp(before,points,sizeof before));
    put32(data+208,0x7f800000);
    assert(messiah_3dx_camera_points(&view,points,2,&count,2)==-1 && count==77 && !memcmp(before,points,sizeof before));
    view.size=223;
    assert(messiah_3dx_camera_points(&view,points,2,&count,2)==-1 && count==77);
    put16(data+26,0);
    assert(!messiah_3dx_camera_points(&view,NULL,0,&count,0) && !count);
}
static void trigger_boundaries(void) {
    uint8_t data[1024]={0};MessiahMesh mesh={0};Messiah3dx view={0};
    view.data=data;view.size=sizeof data;view.geometry_end=128;view.mesh_count=1;view.meshes=&mesh;
    mesh.object_offset=700;put16(data+908,7);put16(data+20,2);
    put16(data+128+42,0x220);put16(data+128+44,7);
    put32(data+128+36,1);put32(data+128+60,3);
    put16(data+196+42,0x40);put16(data+196+44,99);
    Messiah3dxTrigger out;
    assert(!messiah_3dx_trigger(&view,0,2,&out));
    assert(out.active && out.mesh==0 && out.next==1);
    assert(out.auxiliary_offset==264 && out.payload_offset==416 && out.payload_size==3);
    Messiah3dxTriggerGeometry geometry;
    put32(data+264+0x3c,0x3f800000);
    assert(!messiah_3dx_trigger_geometry(&view,0,2,&geometry) && geometry.kind==2 && geometry.planes[0][0]==1);
    Messiah3dxTriggerGeometry before=geometry;
    put32(data+264+0x3c,0x7f800000);
    assert(messiah_3dx_trigger_geometry(&view,0,2,&geometry)==-1 && !memcmp(&before,&geometry,sizeof geometry));
    put32(data+264+0x3c,0x3f800000);
    assert(messiah_3dx_trigger_geometry(&view,0,1,&geometry)==-2 && !memcmp(&before,&geometry,sizeof geometry));
    assert(!messiah_3dx_trigger_geometry(&view,1,2,&geometry) && geometry.kind==1 && !geometry.radius);
    put32(data+196+36,0xc0400000);
    assert(!messiah_3dx_trigger_geometry(&view,1,2,&geometry) && geometry.radius==-3);
    put32(data+128+36,0);
    assert(!messiah_3dx_trigger_geometry(&view,0,2,&geometry) && geometry.kind==0);
    before=geometry;put32(data+128+36,1);put16(data+128+42,0x60);
    assert(messiah_3dx_trigger_geometry(&view,0,2,&geometry)==-1 && !memcmp(&before,&geometry,sizeof geometry));
    put16(data+128+42,0x220);
    Messiah3dxTrigger saved=out;
    assert(messiah_3dx_trigger(&view,0,1,&out)==-2 && !memcmp(&out,&saved,sizeof out));
    put16(data+128+44,8);
    assert(messiah_3dx_trigger(&view,0,2,&out)==-1 && !memcmp(&out,&saved,sizeof out));
    put16(data+128+44,0xffff);
    assert(!messiah_3dx_trigger(&view,0,1,&out) && out.mesh==SIZE_MAX);
    assert(!messiah_3dx_trigger(&view,1,2,&out) && !out.active && out.mesh==SIZE_MAX && out.next==SIZE_MAX);
    saved=out;view.size=418;
    assert(messiah_3dx_trigger(&view,0,2,&out)==-1 && !memcmp(&out,&saved,sizeof out));
}
static void binding_boundaries(void) {
    uint8_t data[1024]={0};MessiahMesh mesh[2]={{0}};Messiah3dx view={0};
    view.data=data;view.size=sizeof data;view.mesh_count=2;view.meshes=mesh;
    mesh[0].object_offset=500;mesh[1].object_offset=748;
    put16(data+22,1);put16(data+268,1);put16(data+270,7);put32(data+272,0xdeadbeef);
    put16(data+708,1);put16(data+956,7);Messiah3dxBinding out;
    assert(!messiah_3dx_binding(&view,0,3,&out) && out.lookup && out.mesh==1 && out.next==SIZE_MAX);
    Messiah3dxBinding saved=out;
    assert(messiah_3dx_binding(&view,0,2,&out)==-2 && !memcmp(&out,&saved,sizeof out));
    put16(data+708,7);assert(!messiah_3dx_binding(&view,0,3,&out) && out.mesh==0);
    put16(data+270,8);assert(!messiah_3dx_binding(&view,0,3,&out) && out.lookup && out.mesh==SIZE_MAX);
    put16(data+268,65535);assert(!messiah_3dx_binding(&view,0,1,&out) && !out.lookup);
    assert(out.serialized_reference==0xdeadbeef && out.mesh==SIZE_MAX);
    saved=out;view.size=279;
    assert(messiah_3dx_binding(&view,0,3,&out)==-1 && !memcmp(&out,&saved,sizeof out));
}
static void group_boundaries(void) {
    uint8_t data[224]={0};Messiah3dx view={0};view.data=data;view.size=sizeof data;
    put16(data+36,2);put16(data+38,2);put16(data+128,1);put16(data+144,1);
    data[160+18]=1;data[192+18]=1;put32(data+188,1);put32(data+220,0);
    Messiah3dxGroup groups[2],old_groups[2];Messiah3dxGroupNode nodes[3],old_nodes[3];
    memset(groups,0xa5,sizeof groups);memset(nodes,0xa5,sizeof nodes);
    assert(!messiah_3dx_groups(&view,groups,2,nodes,3,12));
    assert(groups[1].first==1 && nodes[0].record_offset==160 && nodes[1].record_offset==192);
    size_t target=99;
    assert(!messiah_3dx_group_link(&view,&nodes[0],0,&target) && target==1);
    assert(!messiah_3dx_group_link(&view,&nodes[1],0,&target) && target==0);
    memcpy(old_groups,groups,sizeof groups);memcpy(old_nodes,nodes,sizeof nodes);
    assert(messiah_3dx_groups(&view,groups,2,nodes,3,11)==-2);
    assert(!memcmp(groups,old_groups,sizeof groups) && !memcmp(nodes,old_nodes,sizeof nodes));
    put32(data+220,2);
    assert(messiah_3dx_groups(&view,groups,2,nodes,3,12)==-1);
    assert(!memcmp(groups,old_groups,sizeof groups) && !memcmp(nodes,old_nodes,sizeof nodes));
    target=99;assert(messiah_3dx_group_link(&view,&nodes[1],0,&target)==-1 && target==99);
    put32(data+220,0);put16(data+38,3);
    assert(messiah_3dx_groups(&view,groups,2,nodes,3,12)==-1);
    assert(!memcmp(groups,old_groups,sizeof groups) && !memcmp(nodes,old_nodes,sizeof nodes));
    assert(messiah_3dx_groups(&view,groups,1,nodes,3,12)==-2);
}
static void light_selection(void) {
    {
        uint8_t record[103]={0};record[0]=8;putf(record+8,1);
        MessiahLightEntry entry;MessiahLightRegistry registry={&entry,0,1,{1,2,3}};
        float actor[3]={1,2,3},vector[3]={4,5,6},bones[24]={0},color[4]={10,20,30,1};
        bones[21]=7;bones[22]=8;bones[23]=9;
        assert(messiah_light_spawn(&registry,record,103,0,1,7,1,0,actor,vector,NULL,0,color,NULL,10,10)==1);
        assert(!registry.count);
        assert(messiah_light_spawn(&registry,record,103,0,1,7,2,0,actor,vector,bones,2,color,NULL,10,10)==-1);
        assert(!registry.count);
        record[102]=1;
        assert(messiah_light_spawn(&registry,record,103,0,1,7,0,1,actor,vector,bones,2,color,NULL,10,10)==1);
        assert(!registry.count);
        assert(!messiah_light_spawn(&registry,record,103,0,1,7,1,0,actor,vector,bones,2,color,NULL,10,10));
        assert(registry.count==1 && entry.runtime.light.position[0]==7 && entry.runtime.light.position[2]==9);
    }
    {
        uint8_t record[103]={0};record[0]=8;record[94]=2;putf(record+8,1);
        MessiahLightEntry entries[3],scratch[3];
        MessiahLightRegistry registry={entries,0,3,{1,2,3}};
        float point[3]={0},color[4]={10,20,30,1};
        assert(!messiah_light_insert(&registry,record,103,0,1,1,point,color,NULL,10,10));
        assert(!messiah_light_insert(&registry,record,103,0,2,9,point,color,NULL,10,10));
        assert(!messiah_light_insert(&registry,record,103,0,3,0,point,color,NULL,10,10));
        assert(entries[0].id==3 && entries[1].id==2 && entries[2].id==1);
        MessiahLightEntry saved[3];memcpy(saved,entries,sizeof saved);
        uint32_t saved_random[3];memcpy(saved_random,registry.random,sizeof saved_random);
        MessiahLightTick stats={99,99,99};MessiahLightOwner owners[2]={{1,1,1},{9,0,1}};
        assert(messiah_light_tick(&registry,record,103,owners,1,scratch,3,100,&stats)==-1);
        assert(!memcmp(saved,entries,sizeof saved) && registry.count==3 && stats.visited==99);
        assert(!memcmp(saved_random,registry.random,sizeof saved_random));
        assert(messiah_light_tick(&registry,record,103,owners,2,scratch,3,1,&stats)==-2);
        assert(!memcmp(saved,entries,sizeof saved) && stats.visited==99);
        assert(messiah_light_insert(&registry,record,103,0,4,0,point,color,NULL,10,10)==-2);
        assert(!memcmp(saved,entries,sizeof saved));
        assert(!messiah_light_tick(&registry,record,103,owners,2,scratch,3,100,&stats));
        assert(stats.visited==3 && stats.eligible==2 && stats.removed==0);
        assert(entries[1].runtime.remaining==1 && entries[1].runtime.light.prepared.color[0]==0);
        {
            MessiahLight packed[3];MessiahPreparedLight prepared[3];size_t indices[3];
            MessiahLightWorkspace workspace={prepared,indices,3,{{0},{0},0}};
            float matrix[12]={1,0,0,0,1,0,0,0,1,0,0,0},query[3]={0,0,1},out[3]={0};
            MessiahLightRegistryRefreshContext context={&registry,matrix,128,100,packed,3,&workspace};
            memcpy(saved_random,registry.random,sizeof saved_random);
            assert(!messiah_light_registry_refresh(&context,query,0,out));
            assert(out[0]>0 && entries[0].id==3 && entries[2].id==1);
            assert(entries[0].runtime.remaining==1 && !memcmp(saved_random,registry.random,sizeof saved_random));
            entries[2].runtime.light.prepared.color[0]=NAN;
            memcpy(saved,entries,sizeof saved);float old[3];memcpy(old,out,sizeof old);
            MessiahLightProjection old_point=workspace.point;
            assert(messiah_light_registry_refresh(&context,query,0,out)==-1);
            assert(!memcmp(saved,entries,sizeof saved) && !memcmp(old,out,sizeof old));
            assert(!memcmp(&old_point,&workspace.point,sizeof old_point));
            context.capacity=2;
            assert(messiah_light_registry_refresh(&context,query,0,out)==-2);
            assert(!memcmp(saved,entries,sizeof saved) && !memcmp(old,out,sizeof old));
        }
        assert(!messiah_light_tick(&registry,record,103,owners,2,scratch,3,100,&stats));
        assert(stats.visited==3 && stats.eligible==2 && stats.removed==3 && registry.count==0);
    }
    {
        uint8_t record[103]={0};record[0]=8;record[93]=1;record[94]=2;
        putf(record+8,1);putf(record+98,30);
        float point[3]={1,2,3},color[4]={10,20,30,40};MessiahLightRuntime runtime;
        assert(!messiah_light_init(record,103,7,point,color,NULL,10,&runtime));
        assert(!runtime.light.owner && runtime.light.prepared.flags==8 && runtime.remaining==2);
        assert(runtime.light.prepared.color[0]==0 && runtime.base_color[0]==10);
        assert(runtime.rotation[0]==1 && runtime.rotation[4]==1 && runtime.rotation[8]==1);
        assert(runtime.light.direction[0]==0 && runtime.light.prepared.radius_squared==100);
        uint32_t random[3]={1,2,3};int expired;
        assert(!messiah_light_update(&runtime,record,103,1,random,&expired));
        assert(!expired && runtime.remaining==1 && runtime.light.prepared.color[0]==10);
        MessiahLightRuntime saved=runtime;
        assert(messiah_light_init(record,102,7,point,color,NULL,10,&runtime)==-1);
        assert(!memcmp(&runtime,&saved,sizeof runtime));
        assert(messiah_light_init(record,103,7,point,color,NULL,0,&runtime)==-1);
        assert(!memcmp(&runtime,&saved,sizeof runtime));
        putf(record+80,NAN);
        assert(messiah_light_init(record,103,7,point,color,NULL,10,&runtime)==-1);
        assert(!memcmp(&runtime,&saved,sizeof runtime));
    }
    {
        uint8_t record[103]={0};MessiahLightRuntime runtime={0};
        runtime.base_radius=10;runtime.remaining=50;runtime.total=100;
        runtime.base_position[0]=3;runtime.base_color[0]=7;
        uint32_t random[3]={1,2,3};int expired=99;
        assert(!messiah_light_update(&runtime,record,sizeof record,1,random,&expired));
        assert(!expired && runtime.remaining==49 && runtime.light.prepared.radius==5);
        assert(runtime.light.position[0]==3 && runtime.light.prepared.color[0]==7);
        runtime.remaining=1;uint32_t old_random[3];memcpy(old_random,random,sizeof random);
        assert(!messiah_light_update(&runtime,NULL,0,0,random,&expired));
        assert(expired && !runtime.remaining && !memcmp(random,old_random,sizeof random));
        assert(!messiah_light_update(&runtime,NULL,0,0,random,&expired) && !expired);
        runtime.factor=1;runtime.base_radius=0;MessiahLightRuntime saved=runtime;
        expired=99;
        assert(messiah_light_update(&runtime,record,sizeof record,1,random,&expired)==-1);
        assert(!memcmp(&runtime,&saved,sizeof runtime) && !memcmp(random,old_random,sizeof random) && expired==99);
        assert(messiah_light_update(&runtime,record,102,1,random,&expired)==-1);
    }
    {
        MessiahLight light={0};light.owner=1;light.position[2]=1;
        light.prepared.flags=8;light.prepared.radius=10;light.prepared.radius_squared=100;
        light.prepared.inverse_squared=.01f;light.prepared.color[0]=100;
        light.prepared.color[1]=-10;light.prepared.color[2]=400;
        MessiahPreparedLight scratch;size_t index;
        MessiahLightWorkspace workspace={&scratch,&index,1,{{0},{0},0}};
        float matrix[12]={1,0,0,0,1,0,0,0,1,0,0,0},point[3]={0,0,1},out[3]={-1,-1,-1};
        assert(!messiah_light_evaluate(&light,1,1,point,0,matrix,10,1,&workspace,out));
        assert(out[0]==100 && out[1]==0 && out[2]==255 && index==0);
        assert(light.prepared.projected.scale==10 && workspace.point.position[2]==1);
        {
            uint8_t cells[32]={0};Messiah3dx view={0};view.data=cells;view.size=32;
            Messiah3dxGrid grid={0};grid.count=8;grid.parameter=10;
            grid.dimensions[0]=grid.dimensions[1]=grid.dimensions[2]=2;
            Messiah3dxLightState state={{1,1,1},{0},0,0};
            MessiahLightRefreshContext context={&light,1,matrix,10,1,&workspace};
            assert(!messiah_3dx_grid_light(&view,&grid,point,0,1,messiah_light_refresh,&context,&state,out));
            assert(out[0]==100 && out[1]==0 && out[2]==255 && state.contribution[0]==100);
            light.prepared.color[0]=NAN;
            assert(!messiah_3dx_grid_light(&view,&grid,point,0,0,messiah_light_refresh,&context,&state,out));
            assert(out[0]==100 && out[2]==255); /* Cached path never evaluates invalid lights. */
            Messiah3dxLightState saved_state=state;float old[3];memcpy(old,out,sizeof old);
            assert(messiah_3dx_grid_light(&view,&grid,point,0,1,messiah_light_refresh,&context,&state,out)==-1);
            assert(!memcmp(&state,&saved_state,sizeof state) && !memcmp(out,old,sizeof old));
            light.prepared.color[0]=100;
        }
        light.prepared.color[1]=NAN;
        MessiahLight saved=light;MessiahLightProjection saved_point=workspace.point;
        float saved_out[3];memcpy(saved_out,out,sizeof out);
        assert(messiah_light_evaluate(&light,1,1,point,0,matrix,20,1,&workspace,out)==-1);
        assert(!memcmp(&light,&saved,sizeof light) && !memcmp(out,saved_out,sizeof out));
        assert(!memcmp(&workspace.point,&saved_point,sizeof saved_point));
        workspace.capacity=0;
        assert(messiah_light_evaluate(&light,1,1,point,0,matrix,20,1,&workspace,out)==-2);
        assert(!memcmp(&light,&saved,sizeof light) && !memcmp(out,saved_out,sizeof out));
        assert(!messiah_light_evaluate(NULL,0,1,point,0,matrix,10,0,&workspace,out));
        assert(out[0]==0 && out[1]==0 && out[2]==0);
    }
    {
        float matrix[12]={1,0,0,0,1,0,0,0,1,999,999,999},direction[3]={0,0,1};
        MessiahPreparedLight light={0};light.extent=10;light.projected.position[2]=3;
        light.flags=18;light.color[0]=17;
        assert(!messiah_light_spotlight(direction,matrix,&light));
        assert(light.planes[0][2]==1 && light.planes[0][3]==-13);
        assert(light.planes[1][2]==-1 && light.planes[1][3]==-7);
        assert(light.flags==18 && light.color[0]==17 && light.extent==10);
        MessiahPreparedLight saved=light;direction[1]=NAN;
        assert(messiah_light_spotlight(direction,matrix,&light)==-1 && !memcmp(&light,&saved,sizeof light));
        direction[1]=0;direction[2]=2; /* Original does not normalize direction. */
        assert(!messiah_light_spotlight(direction,matrix,&light));
        assert(light.planes[0][2]==2 && light.planes[0][3]==-46);
        assert(light.planes[1][2]==-2 && light.planes[1][3]==-34);
    }
    {
        MessiahLightProjection point={{0},{0},0};
        MessiahPreparedLight light={0};light.flags=8;light.radius_squared=100;
        light.inverse_squared=.01f;light.color[0]=400;light.color[1]=-20;light.color[2]=10;
        float out[2][3]={{1,2,3},{4,5,6}},saved[2][3];memcpy(saved,out,sizeof out);
        assert(!messiah_light_accumulate(NULL,0,&point,0,out) && !memcmp(out,saved,sizeof out));
        assert(!messiah_light_accumulate(&light,1,&point,1,out));
        assert(out[0][0]==400 && out[0][1]==-20 && out[0][2]==10 && out[1][0]==0);
        light.flags=10;
        assert(!messiah_light_accumulate(&light,1,&point,1,out));
        assert(out[0][0]==0 && out[1][0]==400);
        light.projected.position[0]=10; /* Equal radius: excluded. */
        assert(!messiah_light_accumulate(&light,1,&point,1,out));
        assert(out[0][0]==0 && out[1][0]==0);
        light.projected.position[0]=0;light.flags=16;light.extent=10;
        light.planes[0][3]=-1;light.planes[1][3]=-5;
        assert(!messiah_light_accumulate(&light,1,&point,1,out) && out[0][0]==200);
        memcpy(saved,out,sizeof out);light.extent=0;
        assert(messiah_light_accumulate(&light,1,&point,1,out)==-1 && !memcmp(out,saved,sizeof out));
        assert(messiah_light_accumulate(&light,1,&point,0,out)==-2 && !memcmp(out,saved,sizeof out));
        light.extent=10;light.color[1]=NAN;
        assert(messiah_light_accumulate(&light,1,&point,1,out)==-1 && !memcmp(out,saved,sizeof out));
    }
    {
        float matrix[12]={1,0,0,0,1,0,0,0,1,0,0,0};
        float point[3]={2,3,4};MessiahLightProjection out={{0},{17,19},23};
        assert(!messiah_light_project(point,matrix,8,&out));
        assert(out.position[0]==2 && out.position[1]==3 && out.position[2]==4);
        assert(out.screen[0]==-4 && out.screen[1]==6 && out.scale==2);
        point[2]=0;
        assert(!messiah_light_project(point,matrix,8,&out));
        assert(out.position[2]==0 && out.screen[0]==-4 && out.screen[1]==6 && out.scale==2);
        MessiahLightProjection saved=out;matrix[5]=NAN;
        assert(messiah_light_project(point,matrix,8,&out)==-1 && !memcmp(&saved,&out,sizeof out));
        matrix[5]=0;point[2]=0x1p-149f;
        assert(messiah_light_project(point,matrix,8,&out)==-1 && !memcmp(&saved,&out,sizeof out));
    }
    MessiahLightBounds lights[4]={{1,{0,0,0},10},{2,{0,0,0},10},
        {0,{10,0,0},10},{0,{9,0,0},10}};
    float point[3]={0};size_t indices[4]={99,99,99,99},n=99;
    assert(!messiah_light_select(lights,4,1,point,0,4,indices,4,&n));
    assert(n==2 && indices[0]==0 && indices[1]==3);
    assert(!messiah_light_select(lights,4,0,point,0,4,indices,4,&n));
    assert(n==3 && indices[0]==0 && indices[1]==1 && indices[2]==3);
    size_t old[4];memcpy(old,indices,sizeof old);size_t saved=n;
    assert(messiah_light_select(lights,4,0,point,0,3,indices,4,&n)==-2);
    assert(!memcmp(old,indices,sizeof old) && n==saved);
    assert(messiah_light_select(lights,4,0,point,0,4,indices,2,&n)==-2);
    assert(!memcmp(old,indices,sizeof old) && n==saved);
    lights[3].radius=NAN;
    assert(messiah_light_select(lights,4,0,point,0,4,indices,4,&n)==-1);
    assert(!memcmp(old,indices,sizeof old) && n==saved);
    assert(!messiah_light_select(NULL,0,0,point,0,0,NULL,0,&n) && n==0);
}
static int light_refresh(void *context,const float point[3],float radius,float out[3]) {
    assert(point[0]==0 && radius==17);
    out[0]=1;out[1]=2;out[2]=3;
    return *(int *)context;
}
static void grid_boundaries(void) {
    {
        uint8_t cells[32]={0};Messiah3dx view={0};view.data=cells;view.size=sizeof cells;
        Messiah3dxGrid grid={0};grid.parameter=256;grid.count=8;
        grid.dimensions[0]=grid.dimensions[1]=grid.dimensions[2]=2;
        float point[3]={0},out[3]={0};
        Messiah3dxLightState state={{1,1,1},{300,10,20},100,-17};
        assert(!messiah_3dx_grid_light(&view,&grid,point,17,0,NULL,NULL,&state,out));
        assert(out[0]==255 && out[1]==-35 && out[2]==-25);
        assert(state.maximum==100 && state.last_below_maximum==0);
        Messiah3dxLightState saved=state;float old[3];memcpy(old,out,sizeof old);
        int failure=1;
        assert(messiah_3dx_grid_light(&view,&grid,point,17,1,light_refresh,&failure,&state,out)==-1);
        assert(!memcmp(&state,&saved,sizeof state) && !memcmp(out,old,sizeof old));
        assert(messiah_3dx_grid_light(&view,&grid,point,17,1,NULL,NULL,&state,out)==-1);
        assert(!memcmp(&state,&saved,sizeof state) && !memcmp(out,old,sizeof old));
        failure=0;
        assert(!messiah_3dx_grid_light(&view,&grid,point,17,1,light_refresh,&failure,&state,out));
        assert(out[0]==1 && out[1]==2 && out[2]==3 && state.contribution[2]==3);
    }
    {
        Messiah3dxGrid grid={0};grid.parameter=256;grid.count=8;
        grid.dimensions[0]=grid.dimensions[1]=grid.dimensions[2]=2;
        float point[3]={128,64,192};Messiah3dxGridPosition out;
        assert(!messiah_3dx_grid_position(&grid,point,&out));
        assert(out.base==0 && out.fraction[0]==.5L && out.fraction[1]==.25L && out.fraction[2]==.75L);
        uint8_t cells[32];
        for (unsigned i=0;i<8;++i) {
            cells[i*4]=(uint8_t)((i&1)+(i/4));cells[i*4+1]=255;
            cells[i*4+2]=0;cells[i*4+3]=173;
        }
        Messiah3dx samples={0};samples.data=cells;samples.size=sizeof cells;
        float color[3]={-1,-1,-1};
        assert(!messiah_3dx_grid_sample(&samples,&grid,point,color));
        /* XY truncation happens before Z: ordinary trilinear would give1.25. */
        assert(color[0]==.75f && color[1]==255 && color[2]==0);
        float saved_color[3];memcpy(saved_color,color,sizeof color);
        samples.size--;
        assert(messiah_3dx_grid_sample(&samples,&grid,point,color)==-1);
        assert(!memcmp(color,saved_color,sizeof color));
        samples.size++;grid.cells_offset=SIZE_MAX;
        assert(messiah_3dx_grid_sample(&samples,&grid,point,color)==-1);
        assert(!memcmp(color,saved_color,sizeof color));grid.cells_offset=0;
        point[0]=512;point[1]=-1;point[2]=256;
        assert(!messiah_3dx_grid_sample(&samples,&grid,point,color));
        assert(color[0]==0 && color[1]==255 && color[2]==0);
        assert(!messiah_3dx_grid_position(&grid,point,&out));
        assert(!out.fraction[0] && !out.fraction[1] && !out.fraction[2]);
        Messiah3dxGridPosition saved=out;grid.dimensions[0]=1;
        assert(messiah_3dx_grid_position(&grid,point,&out)==-1 && !memcmp(&out,&saved,sizeof out));
        grid.dimensions[0]=2;grid.parameter=0;
        assert(messiah_3dx_grid_position(&grid,point,&out)==-1 && !memcmp(&out,&saved,sizeof out));
        grid.parameter=256;point[0]=NAN;
        assert(messiah_3dx_grid_position(&grid,point,&out)==-1 && !memcmp(&out,&saved,sizeof out));
    }
    uint8_t data[168]={0};Messiah3dx view={0};view.data=data;view.size=sizeof data;
    put32(data+84,1);put32(data+140,256);put32(data+144,1);put32(data+148,2);put32(data+152,1);
    put32(data+160,0xdeadbeef);put32(data+164,17);
    Messiah3dxGrid grid;assert(!messiah_3dx_grid(&view,0,&grid));
    assert(grid.count==2 && grid.cells_offset==160 && grid.parameter==256);
    uint32_t value=0;assert(!messiah_3dx_grid_cell(&view,&grid,0,&value) && value==0xdeadbeef);
    assert(messiah_3dx_grid_cell(&view,&grid,2,&value)==-1 && value==0xdeadbeef);
    Messiah3dxGrid saved=grid;view.size=167;
    assert(messiah_3dx_grid(&view,0,&grid)==-1 && !memcmp(&grid,&saved,sizeof grid));
    view.size=sizeof data;put32(data+144,UINT32_MAX);put32(data+148,UINT32_MAX);put32(data+152,UINT32_MAX);
    assert(messiah_3dx_grid(&view,0,&grid)==-1 && !memcmp(&grid,&saved,sizeof grid));
    put32(data+84,0);
    assert(messiah_3dx_grid(&view,0,&grid)==1 && !memcmp(&grid,&saved,sizeof grid));
}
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
    for(unsigned i=0;i<=nm;++i) {
        const uint8_t *tree; size_t bytes,count,consumed;
        assert(!messiah_3dx_collision_tree(&view,i,&tree,&bytes));
        int result=messiah_collision_tree_load(tree,bytes,NULL,0,&count,&consumed);
        assert((result==0 || result==-2) && consumed==bytes);
    }
    for(unsigned i=0;i<nm;++i) {
        float local[3],uv[8];double world[3];uint16_t ids[4];int32_t material;
        for(unsigned j=0;j<meshes[i].vertices;++j)assert(messiah_3dx_vertex(&view,i,j,local,world)==0);
        for(int q=0;q<2;++q)for(unsigned j=0;j<(q?meshes[i].quads:meshes[i].triangles);++j) {
            assert(messiah_3dx_polygon(&view,i,q,j,ids,uv,&material)==0);
            Messiah3dxCollisionPolygon polygon;
            unsigned leaf=j+(q?meshes[i].triangles:0);
            assert(leaf<=UINT16_MAX);
            assert(!messiah_3dx_collision_polygon(&view,i,(uint16_t)leaf,&polygon));
            assert(polygon.corners==(q?4u:3u) && polygon.material==material);
            assert(!memcmp(polygon.indices,ids,polygon.corners*sizeof(*ids)));
            assert(!messiah_3dx_collision_prepare(&view,i,(uint16_t)leaf,&polygon));
            MessiahCollisionSweep sweep={0}; MessiahCollisionFace face={0};
            sweep.scale=1; sweep.upper=1; sweep.radius=.25f;
            for (unsigned k=0;k<3;++k) {
                double center=0;
                for (unsigned corner=0;corner<polygon.corners;++corner) center+=polygon.vertices[corner][k];
                center/=polygon.corners;
                sweep.start[k]=(float)(center+3*polygon.normal[k]);
                sweep.end[k]=(float)(center-3*polygon.normal[k]);
                sweep.direction[k]=sweep.end[k]-sweep.start[k];
            }
            int hit=messiah_scene_face(&view,i,(uint16_t)leaf,i+1,&sweep,&face);
            assert(hit==0 || hit==1);
        }
    }
    free(textures);free(meshes);free(data);
}
static void local_sphere_test(void) {
    uint8_t object[248]={0}; MessiahMesh mesh={0}; Messiah3dx view={0};
    float world[3]={12,23,34},local[3]={7,8,9},radius=99;
    view.data=object;view.size=sizeof object;view.meshes=&mesh;view.mesh_count=1;
    putf(object+16,10);putf(object+20,20);putf(object+24,30);
    putf(object+52,1);putf(object+60,-1);putf(object+80,1);
    assert(!messiah_3dx_collision_local_sphere(&view,0,world,5,local,&radius));
    assert(local[0]==3 && local[1]==-2 && local[2]==4 && radius==5);
    put32(object+204,0x200000);
    assert(!messiah_3dx_collision_local_sphere(&view,0,world,5,local,&radius));
    assert(local[0]==2 && local[1]==3 && local[2]==4 && radius==5);
    putf(object+24,NAN);
    assert(messiah_3dx_collision_local_sphere(&view,0,world,5,local,&radius)==-1);
    assert(local[0]==2 && local[1]==3 && local[2]==4 && radius==5);
    putf(object+24,30);
    assert(messiah_3dx_collision_local_sphere(&view,1,world,5,local,&radius)==-1);
    assert(messiah_3dx_collision_local_sphere(&view,0,world,-1,local,&radius)==-1);
    view.size=247;
    assert(messiah_3dx_collision_local_sphere(&view,0,world,5,local,&radius)==-1);
    assert(local[0]==2 && radius==5);
}

static void test_spawn_point(void) {
    uint8_t header[128]={0};float out[3]={9,8,7};
    assert(!messiah_3dx_spawn_point(header,sizeof header,out));
    assert(out[0]==0 && out[1]==0 && out[2]==0);
    float minus_one=-1;memcpy(header+112,&minus_one,4);out[0]=9;
    assert(messiah_3dx_spawn_point(header,sizeof header,out)==1 && out[0]==9);
    for(size_t n=0;n<128;++n) assert(messiah_3dx_spawn_point(header,n,out)==-1 && out[0]==9);
    uint32_t nan_bits=0x7fc00000;memcpy(header+112,&nan_bits,4);
    assert(messiah_3dx_spawn_point(header,sizeof header,out)==-1 && out[0]==9);
    memset(header+112,0,4);memcpy(header+116,&nan_bits,4);
    assert(messiah_3dx_spawn_point(header,sizeof header,out)==-1 && out[0]==9);
}
static void topology_seam_boundaries(void) {
    uint8_t entries[32]={0};put16(entries,1);put16(entries+8,9);
    put16(entries+16,0);put16(entries+24,1);
    MessiahSeamVertex vertices[5];MessiahTriangle triangles[3];
    size_t nv=99,nt=99;memset(vertices,0xa5,sizeof vertices);memset(triangles,0xa5,sizeof triangles);
    uint8_t oldv[sizeof vertices],oldt[sizeof triangles];
    memcpy(oldv,vertices,sizeof vertices);memcpy(oldt,triangles,sizeof triangles);
    assert(messiah_topology_seam(entries,32,4,1,0,vertices,4,triangles,3,&nv,&nt)==-1);
    assert(messiah_topology_seam(entries,31,4,1,0,vertices,5,triangles,3,&nv,&nt)==-1);
    assert(messiah_topology_seam(entries,32,4,1,2,vertices,5,triangles,3,&nv,&nt)==-1);
    assert(nv==99 && nt==99 && !memcmp(oldv,vertices,sizeof vertices) && !memcmp(oldt,triangles,sizeof triangles));
    assert(!messiah_topology_seam(entries,32,4,1,0,vertices,5,triangles,3,&nv,&nt));
    assert(nv==5 && nt==3);
    assert(vertices[0].entry==0 && vertices[1].entry==2 && vertices[2].entry==3);
    assert(vertices[3].entry==2 && vertices[3].closing && vertices[3].owner_entry==3);
    assert(vertices[4].entry==0 && vertices[4].closing);
    assert(triangles[0].index[0]==2 && triangles[0].index[1]==1 && triangles[0].index[2]==0);
}
static void dcr_palette_boundaries(void) {
    assert(messiah_model_material_flags_from_class(0x102010)==0x80);
    assert(messiah_model_material_flags_from_class(0xffffffef)==0);
    assert(messiah_model_color_key_enabled(0x80,0));
    assert(!messiah_model_color_key_enabled(0,0));
    assert(!messiah_model_color_key_enabled(0xffff,-1));
    assert(messiah_dcr_argb_rgb555(0xff070707)==0);
    assert(messiah_dcr_argb_rgb555(0x00080000)==0x400);
    assert(messiah_dcr_argb_rgb555(0xff000800)==0x20);
    assert(messiah_dcr_argb_rgb555(0xff000008)==1);
    assert(messiah_dcr_argb_rgb555(0xffffffff)==0x7fff);
    uint8_t input[768]={0};uint32_t out[256],saved[256];
    memset(out,0xa5,sizeof out);memcpy(saved,out,sizeof out);
    assert(messiah_dcr_palette_argb(input,767,24,out,256)==-1);
    assert(messiah_dcr_palette_argb(input,768,8,out,256)==-1);
    assert(messiah_dcr_palette_argb(input,768,24,out,255)==-2);
    assert(messiah_dcr_palette_argb(out,sizeof out,24,out,256)==-1);
    assert(!memcmp(out,saved,sizeof out));
    input[3]=1;input[4]=128;input[5]=255;
    assert(!messiah_dcr_palette_argb(input,768,24,out,256));
    assert(out[0]==0xff000000u && out[1]==0xff0180ffu);
    put16(input,0xffff);put16(input+2,0x8000);put16(input+4,0x7c00);
    assert(!messiah_dcr_palette_argb(input,512,16,out,256));
    assert(out[0]==0xfff8f8f8u && out[1]==0xff000000u && out[2]==0xfff80000u);
}
int main(int argc,char **argv) {
    test_object_segment();
    {
        uint8_t object[208]={0}; MessiahMesh mesh={0};
        Messiah3dx view={0};view.data=object;view.size=sizeof object;
        view.meshes=&mesh;view.mesh_count=1;
        assert(messiah_3dx_mesh_drawable(&view,0)==1);
        put32(object+204,0x208420);
        assert(messiah_3dx_mesh_drawable(&view,0)==0);
        assert(object[205]==0x84); /* Query never rewrites collision flags. */
        put32(object+204,0x200008);
        assert(messiah_3dx_mesh_drawable(&view,0)==0);
        put32(object+204,0x204020);
        assert(messiah_3dx_mesh_drawable(&view,0)==1);
        assert(messiah_3dx_mesh_drawable(&view,1)==-1);
        mesh.object_offset=SIZE_MAX;
        assert(messiah_3dx_mesh_drawable(&view,0)==-1);
        mesh.object_offset=1;
        assert(messiah_3dx_mesh_drawable(&view,0)==-1);
    }
    {
        const float origin[3]={0,0,0},facing[3]={0,0,1};
        float point[3]={0,0,-10};
        MessiahSceneObjectAim aim={0,100,SIZE_MAX};
        assert(!messiah_scn_object_rank(point,origin,facing,0,1,&aim)); /* Strict distance. */
        assert(aim.selected==SIZE_MAX);
        aim.distance_squared_limit=101;
        assert(messiah_scn_object_rank(point,origin,facing,0,1,&aim)==1 && aim.selected==1);
        point[2]=-9;
        assert(messiah_scn_object_rank(point,origin,facing,0,2,&aim)==1);
        point[2]=-10;
        assert(messiah_scn_object_rank(point,origin,facing,0,3,&aim)==1 && aim.selected==3);
        assert(aim.distance_squared_limit==101 && aim.angle_limit==0); /* Farther tie can win. */
        point[1]=NAN;MessiahSceneObjectAim before=aim;
        assert(messiah_scn_object_rank(point,origin,facing,0,4,&aim)==-1);
        assert(!memcmp(&aim,&before,sizeof aim));
        assert(messiah_scn_object_rank(point,origin,facing,-1,4,&aim)==1 && aim.selected==4);
        aim.angle_limit=181;point[0]=point[1]=point[2]=0;
        assert(messiah_scn_object_rank(point,origin,facing,0,5,&aim)==1);
        assert(aim.angle_limit>=180 && aim.angle_limit<181);
        MessiahSceneObjectRegistry registry={0};
        registry.object[0]=20;registry.scene[0]=3;registry.object[5]=10;registry.scene[5]=3;
        MessiahSceneObjectRegistration objects[2]={{10,0x800,0},{20,0x800,0}};
        const float positions[2][3]={{0,0,-10},{0,0,-9}};
        MessiahSceneObjectSnapshot scene={3,1,1,objects,2,positions};
        aim=(MessiahSceneObjectAim){0,101,SIZE_MAX};before=aim;
        assert(messiah_scn_object_select(&registry,&scene,1,-1,origin,facing,0,1000,3,&aim)==-2);
        assert(!memcmp(&aim,&before,sizeof aim));
        assert(!messiah_scn_object_select(&registry,&scene,1,-1,origin,facing,0,1000,10,&aim));
        assert(aim.selected==5); /* Slot order, not descriptor order or nearest. */
    }

    {
        MessiahSceneObjectRegistry registry={0};
        MessiahSceneObjectRegistration objects[3]={{1,4,9},{2,0,8},{3,0x1000,7}};
        size_t added=99;
        assert(!messiah_scn_objects_register(&registry,17,objects,3,6,&added));
        assert(added==2 && registry.object[0]==1 && registry.object[1]==3);
        assert(registry.scene[0]==17 && !objects[0].state && objects[1].state==8 && !objects[2].state);
        MessiahSceneObjectRegistry before=registry;objects[0].state=9;objects[2].state=7;added=99;
        assert(messiah_scn_objects_register(&registry,18,objects,3,5,&added)==-2);
        assert(!memcmp(&before,&registry,sizeof before) && objects[0].state==9 && objects[2].state==7 && added==99);
        for (unsigned i=0;i<128;++i) {registry.object[i]=i+10;registry.scene[i]=19;}
        registry.object[63]=0;
        assert(!messiah_scn_objects_register(&registry,18,objects,3,300,&added));
        assert(added==1 && registry.object[63]==1 && registry.scene[63]==18);
        assert(!objects[0].state && objects[2].state==7);
        assert(!messiah_scn_objects_remove(&registry,18) && !registry.object[63] && !registry.scene[63]);
        assert(registry.object[62]==72 && registry.scene[62]==19);
        assert(!messiah_scn_objects_remove(&registry,19));
        for (unsigned i=0;i<128;++i) assert(!registry.object[i] && !registry.scene[i]);
        registry.object[0]=1;registry.scene[0]=17;
        registry.object[1]=99;registry.scene[1]=18;
        registry.object[2]=3;registry.scene[2]=17;
        objects[0].flags=0x400;objects[2].flags=0x1000;
        MessiahSceneObjectSnapshot scenes[2]={{18,0,1,NULL,999},{17,1,1,objects,3}};
        uint8_t slots[128];memset(slots,77,sizeof slots);size_t count=99;
        assert(!messiah_scn_object_candidates(&registry,scenes,2,4,1000,slots,128,&count));
        assert(count==2 && slots[0]==0 && slots[1]==2);
        assert(!messiah_scn_object_candidates(&registry,scenes,2,2,1000,slots,128,&count) && !count);
        count=99;slots[0]=77;
        assert(messiah_scn_object_candidates(&registry,scenes,2,-1,1000,slots,128,&count)==-4);
        assert(count==99 && slots[0]==77);
        objects[0].flags=0x10c000;objects[2].flags=0x800;
        assert(!messiah_scn_object_candidates(&registry,scenes,2,-1,1000,slots,128,&count));
        assert(count==1 && slots[0]==2);
        count=99;slots[0]=77;
        assert(messiah_scn_object_candidates(&registry,scenes,2,4,1000,slots,0,&count)==-2);
        assert(count==99 && slots[0]==77);
        scenes[0].enabled=1;scenes[0].count=0;
        assert(messiah_scn_object_candidates(&registry,scenes,2,4,1000,slots,128,&count)==-4);
        assert(count==99 && slots[0]==77);

    }

    camera_sequence_boundaries();
    dcr_boundaries();
    dcr_geometry_boundaries();
    dcr_geometry_prepare_boundaries();
    dcr_vertex_boundaries();
    dcr_material_boundaries();
    dcr_image_boundaries();
    dcr_uv_boundaries();
    dcr_model_lifecycle();
    model_instance_lifecycle();
    dcr_palette_boundaries();
    topology_seam_boundaries();
    topology_join_boundaries();
    topology_row_boundaries();
    topology_boundaries();
    skin_boundaries();
    pose_math_boundaries();
    pose_interpolation_boundaries();
    pose_frame_boundaries();
    pose_evaluation_boundaries();
    scn_lookup();
    scn_boundaries();
    trigger_boundaries();
    camera_points_boundaries();
    object_animation_boundaries();
    object_queue_ownership();
    test_object_phase();
    trigger_scene_ownership();
    binding_boundaries();
    group_boundaries();
    light_selection();
    grid_boundaries();
    test_spawn_point();
    local_sphere_test();
    {
        uint8_t tree_data[160]={0};
        Messiah3dx tree_view={0};
        const uint8_t *span=NULL; size_t bytes=0;
        tree_view.data=tree_data; tree_view.size=sizeof tree_data;
        tree_view.geometry_end=128; tree_view.mesh_count=1;
        put32(tree_data+44,32); put32(tree_data+128,1);
        assert(!messiah_3dx_collision_tree(&tree_view,0,&span,&bytes));
        assert(span==tree_data+128 && bytes==28);
        assert(!messiah_3dx_collision_tree(&tree_view,1,&span,&bytes));
        assert(span==tree_data+156 && bytes==4);
        assert(messiah_3dx_collision_tree(&tree_view,2,&span,&bytes)==-1);
        put32(tree_data+156,UINT32_MAX);
        assert(messiah_3dx_collision_tree(&tree_view,1,&span,&bytes)==-1);
        assert(span==tree_data+156 && bytes==4);
        put32(tree_data+40,UINT32_MAX);
        assert(messiah_3dx_collision_tree(&tree_view,0,&span,&bytes)==-1);
    }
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
    {
        Messiah3dxCollisionPolygon polygon,unchanged;
        putf(data+452+43,1);
        assert(!messiah_3dx_collision_polygon(&v,0,0,&polygon));
        assert(polygon.corners==3 && polygon.normal[0]==1 && polygon.indices[2]==2);
        assert(polygon.vertices[1][0]==1 && polygon.vertices[2][1]==1);
        putf(data+128+84,4);putf(data+128+88,5);putf(data+128+92,6);
        assert(!messiah_3dx_collision_prepare(&v,0,0,&polygon));
        assert(polygon.vertices[0][0]==4 && polygon.vertices[0][1]==5 && polygon.vertices[0][2]==6);
        put32(data+128+204,0x200000);
        assert(!messiah_3dx_collision_prepare(&v,0,0,&polygon));
        assert(polygon.vertices[0][0]==1 && polygon.vertices[0][1]==2 && polygon.vertices[0][2]==3);
        assert(polygon.normal[0]==1);
        unchanged=polygon;
        assert(messiah_3dx_collision_polygon(&v,0,1,&polygon)==-1);
        assert(!memcmp(&polygon,&unchanged,sizeof polygon));
        putf(data+452+43,NAN);
        assert(messiah_3dx_collision_polygon(&v,0,0,&polygon)==-1);
        assert(!memcmp(&polygon,&unchanged,sizeof polygon));
        memcpy(data,saved,sizeof data);
    }
    {
        MessiahCollisionSweep sweep={{1.2f,2.2f,1},{1.2f,2.2f,5},{0,0,4},0,1,0,1,9,{0,0,0}},old_sweep;
        MessiahCollisionFace face={0},old_face;
        put32(data+128+204,0x200000);putf(data+452+43,0);putf(data+452+51,-1);
        put16(data+507+30,2);
        assert(!messiah_3dx_open(&v,data,sizeof data,m,1,t,1) && t[0].properties==2);
        old_sweep=sweep;old_face=face;
        assert(messiah_scene_material_face(&v,0,0,27,0,0,&sweep,&face)==0);
        assert(!memcmp(&old_sweep,&sweep,sizeof sweep) && !memcmp(&old_face,&face,sizeof face));
        assert(messiah_scene_material_face(&v,0,0,27,0,1,&sweep,&face)==1);
        sweep=old_sweep;face=old_face;
        assert(messiah_scene_material_face(&v,0,0,27,1,0,&sweep,&face)==1);
        sweep=old_sweep;face=old_face;
        assert(messiah_scene_face(&v,0,0,27,&sweep,&face)==1);
        assert(sweep.upper==.5f && face.object==27 && face.corners==3);
        assert(face.metadata[6]==255 && face.metadata[7]==255);
        old_sweep=sweep;old_face=face;
        assert(messiah_scene_face(&v,0,1,28,&sweep,&face)==-1);
        assert(!memcmp(&old_sweep,&sweep,sizeof sweep) && !memcmp(&old_face,&face,sizeof face));
        assert(messiah_scene_face(&v,0,0,28,&sweep,&face)==0);
        assert(!memcmp(&old_sweep,&sweep,sizeof sweep) && !memcmp(&old_face,&face,sizeof face));
        memcpy(data,saved,sizeof data);
    }
    {
        uint8_t with_tree[1375]={0};
        Messiah3dx tree_view; MessiahMesh tree_mesh[1]; MessiahTexture tree_texture[1];
        MessiahCollisionNode node[1];size_t stack[1];uint16_t candidates[1];
        MessiahCollisionWorkspace workspace={node,1,stack,1,candidates,1};
        MessiahCollisionSweep sweep={{1.2f,2.2f,1},{1.2f,2.2f,5},{0,0,4},0,1,0,1,9,{0,0,0}},before;
        MessiahCollisionFace face={0},old_face;
        float center[3]={0,0,0};
        memcpy(with_tree,data,507);memcpy(with_tree+539,data+507,sizeof data-507);
        put32(with_tree+44,32); /* Empty scene tree, then one object leaf. */
        put32(with_tree+511,1);putf(with_tree+515+12,10);
        put32(with_tree+128+204,0x200000);putf(with_tree+452+51,-1);
        assert(!messiah_3dx_open(&tree_view,with_tree,sizeof with_tree,tree_mesh,1,tree_texture,1));
        before=sweep;old_face=face;
        assert(messiah_scene_object_faces(&tree_view,0,27,center,2,0,0,&workspace,0,1,&sweep,&face)==-2);
        assert(messiah_scene_object_faces(&tree_view,0,27,center,2,0,0,&workspace,1,0,&sweep,&face)==-2);
        assert(!memcmp(&before,&sweep,sizeof sweep) && !memcmp(&old_face,&face,sizeof face));
        assert(messiah_scene_object_faces(&tree_view,0,27,center,2,0,0,&workspace,1,1,&sweep,&face)==1);
        assert(sweep.upper==.5f && face.object==27);
        before=sweep;old_face=face;
        assert(messiah_scene_object_faces(&tree_view,0,27,center,2,0,0,&workspace,1,1,&sweep,&face)==0);
        put32(with_tree+515+20,1); /* Invalid polygon reference. */
        assert(messiah_scene_object_faces(&tree_view,0,27,center,2,0,0,&workspace,1,1,&sweep,&face)==-1);
        assert(!memcmp(&before,&sweep,sizeof sweep) && !memcmp(&old_face,&face,sizeof face));
    }
    {
        uint8_t scene_data[1399]={0};
        Messiah3dx scene; MessiahMesh meshes[1]; MessiahTexture textures[1];
        MessiahCollisionNode nodes[2];size_t stacks[2];uint16_t ids[2];
        MessiahCollisionWorkspace a={nodes,1,stacks,1,ids,1},b={nodes+1,1,stacks+1,1,ids+1,1};
        MessiahCollisionSweep sweep={{1.2f,2.2f,1},{1.2f,2.2f,5},{0,0,4},0,1,0,1,9,{0,0,0}},before;
        MessiahCollisionFace face={0},old_face;
        float center[3]={1.2f,2.2f,3};
        memcpy(scene_data,data,507);memcpy(scene_data+563,data+507,sizeof data-507);
        put32(scene_data+44,56);
        put32(scene_data+507,1);putf(scene_data+511+12,10);
        put32(scene_data+535,1);putf(scene_data+539+12,10);
        put32(scene_data+128+204,0x200000);putf(scene_data+452+51,-1);
        assert(!messiah_3dx_open(&scene,scene_data,sizeof scene_data,meshes,1,textures,1));
        before=sweep;old_face=face;
        assert(messiah_scene_faces(&scene,center,2,0,0,&a,&b,1,0,1,&sweep,&face)==-2);
        assert(messiah_scene_faces(&scene,center,2,0,0,&a,&b,1,1,0,&sweep,&face)==-2);
        assert(!memcmp(&before,&sweep,sizeof sweep) && !memcmp(&old_face,&face,sizeof face));
        assert(messiah_scene_faces(&scene,center,2,0,0,&a,&b,1,1,1,&sweep,&face)==1);
        assert(face.object==1 && sweep.upper==.5f);
        sweep=before;face=old_face;
        put32(scene_data+128+204,0x204200);
        assert(messiah_scene_faces(&scene,center,2,0,0,&a,&b,1,1,1,&sweep,&face)==0);
        {
            MessiahSceneContactQuery query={{1.2f,1.8f,3},2.5f,4,77,0,1};
            MessiahCollisionAssociation association={7,8,9},saved=association;
            put32(scene_data+128+204,0x200000);
            sweep=before;face=old_face;sweep.start[1]=sweep.end[1]=1.8f;
            sweep.direction[2]=1;sweep.scale=4;sweep.radius=.5f;
            MessiahCollisionSweep prior=sweep;
            assert(messiah_scene_contacts(&scene,&query,&a,&b,1,0,1,&sweep,&face,&association)==-2);
            assert(!memcmp(&association,&saved,sizeof saved) && !memcmp(&sweep,&prior,sizeof prior));
            assert(messiah_scene_contacts(&scene,&query,&a,&b,1,1,1,&sweep,&face,&association)==1);
            assert(association.material==1 && association.object==1 && association.owner==77);
            assert(sweep.response_marker==1 && face.object==0);
            sweep=before;face=old_face;
        }
        {
            MessiahSceneMoveConfig config={77,3,0,1,3,1,1,1};
            MessiahCollisionMove movement={0},saved;
            movement.sweep=before;movement.sweep.radius=.5f;
            saved=movement;
            assert(!messiah_scene_move(&scene,&config,&a,&b,&movement));
            assert(movement.contacts==1 && movement.queries==2);
            assert(fabsf(movement.position[2]-.49f)<1e-6f && movement.material_flags==0x30000);
            movement=saved;config.iterations=2;
            assert(!messiah_scene_move(&scene,&config,&a,&b,&movement));
            assert(movement.contacts==1 && movement.queries==2 && movement.position[2]==1.5f);
            {
                MessiahCollisionMotion motion={{7,8,9},0,{7,8,9}},original=motion;
                movement=saved;movement.sweep.radius=0;
                MessiahCollisionMove point=movement;
                /* A zero-radius sweep must not enter edge/vertex division. */
                assert(messiah_scene_move_motion(&scene,&config,&a,&b,&movement,&motion)==-1);
                assert(!memcmp(&movement,&point,sizeof point) && !memcmp(&motion,&original,sizeof motion));
                config.mode=0;config.iterations=3;
                {
                    MessiahCollisionDirection initial={{0,0,1},0};
                    assert(!messiah_scene_move_prepared(&scene,&config,&a,&b,&movement,&motion,&initial));
                    assert(movement.queries==0 && movement.position[2]==point.sweep.start[2]);
                    assert(!memcmp(&motion,&original,sizeof motion));
                    movement=point;initial.scale=4;
                    assert(!messiah_scene_move_prepared(&scene,&config,&a,&b,&movement,&motion,&initial));
                    assert(movement.contacts==1 && fabsf(movement.position[2]-.99f)<1e-6f);
                    movement=point;motion=original;
                }
                assert(!messiah_scene_move_motion(&scene,&config,&a,&b,&movement,&motion));
                assert(movement.contacts==1 && movement.queries==2);
                assert(fabsf(movement.position[2]-.99f)<1e-6f);
                assert(motion.direction[2]==1 && motion.scale==4 && motion.projected[2]==0);
                movement=point;motion=original;config.object_budget=0;
                assert(messiah_scene_move_motion(&scene,&config,&a,&b,&movement,&motion)==-2);
                assert(!memcmp(&movement,&point,sizeof point) && !memcmp(&motion,&original,sizeof motion));
                config.mode=1;
            }
            movement=saved;config.object_budget=0;
            assert(messiah_scene_move(&scene,&config,&a,&b,&movement)==-2);
            assert(!memcmp(&movement,&saved,sizeof saved));
        }
        {
            /* A sphere must share the nearest contact across scenes BEFORE
             * response. Duplicate geometry must not cause duplicate responses. */
            MessiahSceneMoveConfig config={77,3,0,1,5,1,1,1};
            MessiahCollisionScene scenes[2]={{&scene,77,1,1,1},{&scene,78,2,1,1}};
            MessiahCollisionMove initial={0},world,single;
            initial.sweep=before;initial.sweep.radius=.5f;initial.flags=0x100;
            single=world=initial;
            assert(!messiah_scene_move(&scene,&config,&a,&b,&single));
            assert(!messiah_world_move(scenes,2,SIZE_MAX,7,&config,&a,&b,&world));
            assert(world.contacts==1 && world.queries==2);
            assert(!memcmp(world.position,single.position,sizeof world.position));
            assert(world.flags==single.flags && world.material_flags==0x30000);
            /* Budget expires during the second response query: no partial
             * position, flags or contact snapshot may escape. */
            world=initial;
            assert(messiah_world_move(scenes,2,SIZE_MAX,6,&config,&a,&b,&world)==-2);
            assert(!memcmp(&world,&initial,sizeof world));
            scenes[0].loaded=0;world=initial;
            assert(!messiah_world_move(scenes,2,SIZE_MAX,7,&config,&a,&b,&world));
            assert(world.association.owner==78 && world.material_flags==0x20000);
            world=initial;
            assert(!messiah_world_move(scenes,2,0,4,&config,&a,&b,&world));
            assert(world.contacts==0 && world.queries==1);
            assert(!memcmp(world.position,initial.sweep.end,sizeof world.position));
            world=initial;
            assert(!messiah_world_move(NULL,0,SIZE_MAX,0,&config,&a,&b,&world));
            assert(!memcmp(world.position,initial.sweep.end,sizeof world.position));
            world=initial;world.sweep.radius=0;initial=world;
            assert(messiah_world_move(scenes,2,SIZE_MAX,7,&config,&a,&b,&world)==-1);
            assert(!memcmp(&world,&initial,sizeof world));
        }
        {
            MessiahSceneMoveConfig config={77,0,1,0,1,1,1,1};
            MessiahCollisionMove movement={0},saved;int blocked=99;
            assert(!messiah_scene_sight_ray(&scene,&config,&a,&b,before.start,before.end,&movement,&blocked));
            assert(blocked==1 && movement.contacts==1 && movement.queries==1);
            {
                MessiahCollisionScene scenes[2]={{&scene,77,1,1,1},{&scene,78,2,1,1}};
                MessiahCollisionMove world;
                assert(!messiah_world_sight_ray(scenes,2,SIZE_MAX,5,&config,&a,&b,
                    before.start,before.end,&world,&blocked));
                assert(blocked && world.contacts==1 && world.queries==1);
                assert((world.material_flags&0xffff0000)==0x30000);
                assert(!memcmp(world.position,movement.position,sizeof world.position));
                scenes[0].enabled=0;
                assert(!messiah_world_sight_ray(scenes,2,0,5,&config,&a,&b,
                    before.start,before.end,&world,&blocked));
                assert(!blocked && !world.contacts);
                assert(!messiah_world_sight_ray(scenes,2,SIZE_MAX,5,&config,&a,&b,
                    before.start,before.end,&world,&blocked));
                assert(blocked && world.association.owner==78 && world.material_flags==0x20000);
                MessiahCollisionMove prior=world;blocked=99;
                assert(messiah_world_sight_ray(scenes,2,SIZE_MAX,4,&config,&a,&b,
                    before.start,before.end,&world,&blocked)==-2);
                assert(blocked==99 && !memcmp(&world,&prior,sizeof world));
                scenes[1].owner=77;
                assert(messiah_world_sight_ray(scenes,2,SIZE_MAX,5,&config,&a,&b,
                    before.start,before.end,&world,&blocked)==-1);
                assert(blocked==99 && !memcmp(&world,&prior,sizeof world));
                assert(!messiah_world_sight_ray(NULL,0,SIZE_MAX,0,&config,&a,&b,
                    before.start,before.end,&world,&blocked));
                assert(!blocked && !world.contacts);
            }
            {
                /* Rotate the fixture triangle into a horizontal floor and run
                 * the camera's two-ray sequence through real world collision. */
                uint8_t floor_data[sizeof scene_data];memcpy(floor_data,scene_data,sizeof floor_data);
                put32(floor_data+128+204,0); /* Use full transform, not translation-only flag. */
                for (unsigned i=0;i<3;++i) putf(floor_data+128+48+36+4*i,(float)(i+1));
                const float rotation[9]={1,0,0,0,0,1,0,-1,0};
                for (unsigned i=0;i<9;++i) putf(floor_data+128+48+4*i,rotation[i]);
                Messiah3dx floor;MessiahMesh floor_mesh[1];MessiahTexture floor_texture[1];
                assert(!messiah_3dx_open(&floor,floor_data,sizeof floor_data,floor_mesh,1,floor_texture,1));
                MessiahCollisionScene registry[1]={{&floor,77,0,1,1}};
                MessiahSceneMoveConfig camera_config=config;camera_config.kind=0;
                const float desired[3]={1.2f,4,3.2f};float corrected[3]={91,92,93};uint32_t flags=77;
                assert(!messiah_world_camera_clearance(registry,1,3,&camera_config,&a,&b,desired,4,0,corrected,&flags));
                assert(flags && corrected[0]==desired[0] && corrected[2]==desired[2] && corrected[1]<desired[1]);
                floor_texture[0].properties|=2;
                assert(!messiah_world_camera_clearance(registry,1,3,&camera_config,&a,&b,desired,4,0,corrected,&flags));
                assert(!flags && !memcmp(corrected,desired,sizeof desired));
                camera_config.kind=1;
                assert(!messiah_world_camera_clearance(registry,1,3,&camera_config,&a,&b,desired,4,0,corrected,&flags));
                assert(flags && corrected[1]<desired[1]);
                camera_config.kind=0;floor_texture[0].properties&=(uint16_t)~2u;
                registry[0].enabled=0;
                assert(!messiah_world_camera_clearance(registry,1,3,&camera_config,&a,&b,desired,4,0,corrected,&flags));
                assert(!flags && !memcmp(corrected,desired,sizeof desired));
                registry[0].enabled=1;flags=77;float prior[3];memcpy(prior,corrected,sizeof prior);
                assert(messiah_world_camera_clearance(registry,1,0,&camera_config,&a,&b,desired,4,0,corrected,&flags)==-2);
                assert(flags==77 && !memcmp(prior,corrected,sizeof prior));
                assert(!messiah_world_camera_clearance(registry,1,0,&camera_config,&a,&b,desired,0,1,corrected,&flags));
                assert(!flags && !memcmp(corrected,desired,sizeof desired));
                {
                    MessiahCameraGroundSource ground={.player_height=17,.reference={9,10,11},
                        .orientation={1,0,0,0,1,0,1,1,1}};
                    memcpy(ground.camera_position,desired,12);memcpy(ground.player_position,desired,12);
                    memcpy(ground.player_reference,desired,12);
                    MessiahCameraGroundWorld service={.scenes=registry,.count=1,.selected=0,.scene_budget=3,
                        .config=&camera_config,.scene_workspace=&a,.object_workspace=&b};
                    MessiahCameraFollow follow;float angle=99;
                    assert(!messiah_camera_ground_source(&ground,messiah_world_camera_ground_ray,&service,&follow,&angle));
                    assert(service.last.contacts==1 && service.last.flags && service.last.sweep.normal[1]==1);
                    /* Response advances start to one unit before the floor hit. */
                    assert(fabsf(service.last.sweep.start[1]-3)<0.00001f && service.last.sweep.scale==100);
                    assert(!memcmp(follow.position,desired,12) && !memcmp(follow.reference,ground.reference,12));
                    assert(follow.target[1]==4 && angle==20 && follow.ground_clearance==0);
                    ground.camera_position[0]=1000;
                    assert(!messiah_camera_ground_source(&ground,messiah_world_camera_ground_ray,&service,&follow,&angle));
                    assert(service.last.contacts==1 && fabsf(service.last.sweep.start[1]-3)<0.00001f); /* Actual second probe hits floor. */
                    ground.player_position[0]=1000;
                    assert(!messiah_camera_ground_source(&ground,messiah_world_camera_ground_ray,&service,&follow,&angle));
                    assert(!service.last.flags && !service.last.contacts && follow.target[1]==-6);
                    assert(service.last.sweep.normal[1]==1); /* Miss retains prior shared normal. */
                    MessiahCollisionMove previous=service.last;float normal[3]={7,8,9};uint32_t bits=77;
                    service.scene_budget=0;
                    assert(messiah_world_camera_ground_ray(&service,desired,ground.reference,&bits,normal)==-2);
                    assert(bits==77 && normal[0]==7 && !memcmp(&previous,&service.last,sizeof previous));
                }
                camera_config.mode=1;
                const float obstacle_end[3]={1.2f,-10,3.2f},reference[3]={1.2f,67,3.2f},zero[3]={0};
                float adjusted[3]={81,82,83};MessiahCollisionMove last={0};last.sweep.upper=.75f;
                assert(!messiah_world_camera_obstacle_clearance(registry,1,3,&camera_config,&a,&b,
                    obstacle_end,reference,zero,zero,0,1,&last,corrected,adjusted,&flags));
                assert(flags && last.contacts && last.sweep.radius==5 && corrected[1]>obstacle_end[1]);
                assert(!messiah_world_camera_obstacle_clearance(registry,1,3,&camera_config,&a,&b,
                    obstacle_end,reference,zero,zero,6,0,&last,corrected,adjusted,&flags));
                assert(flags && last.sweep.radius==0 && last.queries==1 && corrected[1]>obstacle_end[1]);
                assert(last.flags==0); /* Six units ends exactly on floor: ray misses. */
                assert(!messiah_world_camera_obstacle_clearance(registry,1,3,&camera_config,&a,&b,
                    obstacle_end,reference,zero,zero,7,0,&last,corrected,adjusted,&flags));
                assert(flags && last.sweep.radius==0 && last.queries==1);
                assert(last.sweep.end[1]>last.sweep.start[1]); /* Last ray is the upward return. */
                /* Zero-length sphere query preserves the explicitly supplied
                 * previous fraction/normal/marker and performs no scene query. */
                const float still[3]={1,2,3},still_reference[3]={1,57,3};
                last.sweep.upper=.125f;last.sweep.response_marker=123;last.sweep.normal[1]=.75f;
                assert(!messiah_world_camera_obstacle_clearance(NULL,0,0,&camera_config,&a,&b,
                    still,still_reference,zero,zero,0,1,&last,corrected,adjusted,&flags));
                assert(!flags && !last.queries && last.sweep.scale==0 && last.sweep.upper==.125f);
                assert(last.sweep.response_marker==123 && last.sweep.normal[1]==.75f);
                assert(!memcmp(corrected,still,sizeof still) && !memcmp(adjusted,zero,sizeof zero));
                /* First zero-length sweep succeeds; the later vertical ray
                 * exhausts its scene budget. Nothing may be published. */
                MessiahCollisionMove last_before=last;float corrected_before[3],adjusted_before[3];
                memcpy(corrected_before,corrected,sizeof corrected_before);memcpy(adjusted_before,adjusted,sizeof adjusted_before);flags=77;
                assert(messiah_world_camera_obstacle_clearance(registry,1,1,&camera_config,&a,&b,
                    still,still_reference,zero,zero,4,0,&last,corrected,adjusted,&flags)==-2);
                assert(flags==77 && !memcmp(&last,&last_before,sizeof last));
                assert(!memcmp(corrected,corrected_before,sizeof corrected_before) && !memcmp(adjusted,adjusted_before,sizeof adjusted_before));
                {
                    MessiahCameraUpdate camera={0};MessiahCameraUpdateControls control={0};
                    camera.properties.valid=31;camera.property_speed=1;camera.properties.distance=80;
                    camera.reference[0]=-10;camera.desired_position[0]=65;camera.desired_target[0]=65;
                    camera.translation_mode=1;camera.translation[0]=2;
                    control.motion.interpolate=1;control.skip_zero_clearance=1;
                    last.sweep.scale=100;last.sweep.upper=1;uint8_t snapped=99;
                    assert(!messiah_world_camera_step(NULL,0,0,&camera_config,&a,&b,
                        &camera,&control,&last,&flags,&snapped));
                    /* Controls threshold defaults0, actual prior query says100:
                     * divisor13 must apply, then translation2, not adaptive5. */
                    assert(!snapped && !flags && camera.motion.position[0]==7 && camera.motion.target[0]==7);
                    assert(camera.properties.current_distance==10);
                    MessiahCameraUpdate saved_camera=camera;last_before=last;flags=77;snapped=99;
                    camera.properties.valid=MESSIAH_CAMERA_GROUND_CLEARANCE;
                    saved_camera=camera;
                    assert(messiah_world_camera_step(NULL,0,0,&camera_config,&a,&b,
                        &camera,&control,&last,&flags,&snapped)==-1);
                    assert(!memcmp(&camera,&saved_camera,sizeof camera) && !memcmp(&last,&last_before,sizeof last));
                    assert(flags==77 && snapped==99);
                    /* Direct copy needs no known smoothing properties. The
                     * negative mode selects sphere collision unless bypassed. */
                    memset(&camera,0,sizeof camera);camera.properties.valid=MESSIAH_CAMERA_GROUND_CLEARANCE;
                    memcpy(camera.desired_position,obstacle_end,sizeof obstacle_end);
                    memcpy(camera.reference,reference,sizeof reference);
                    memset(&control,0,sizeof control);control.mode=-1;control.skip_zero_clearance=1;
                    last.sweep.upper=1;
                    assert(!messiah_world_camera_step(registry,1,3,&camera_config,&a,&b,
                        &camera,&control,&last,&flags,&snapped));
                    assert(snapped && flags && camera.motion.position[1]>obstacle_end[1]);
                    control.alternative_bypass=1;
                    assert(!messiah_world_camera_step(registry,1,0,&camera_config,&a,&b,
                        &camera,&control,&last,&flags,&snapped));
                    assert(snapped && !flags && !memcmp(camera.motion.position,obstacle_end,sizeof obstacle_end));
                    /* Last override is consumed by actual floor collision. */
                    float primary[3]={1000,4,1000};
                    control.primary_position=primary;control.secondary_position=desired;
                    camera.properties.ground_clearance=4;
                    assert(!messiah_world_camera_step(registry,1,3,&camera_config,&a,&b,
                        &camera,&control,&last,&flags,&snapped));
                    assert(flags && !memcmp(camera.desired_position,desired,12));
                    assert(camera.motion.position[1]<desired[1]);
                    saved_camera=camera;last_before=last;flags=77;snapped=99;
                    float invalid[3]={NAN,0,0};control.secondary_position=invalid;
                    assert(messiah_world_camera_step(registry,1,3,&camera_config,&a,&b,
                        &camera,&control,&last,&flags,&snapped)==-1);
                    assert(!memcmp(&camera,&saved_camera,sizeof camera) && !memcmp(&last,&last_before,sizeof last));
                    assert(flags==77 && snapped==99);
                    control.diagnostic=1;camera.properties.ground_clearance=0;
                    assert(!messiah_world_camera_step(NULL,0,0,&camera_config,&a,&b,
                        &camera,&control,&last,&flags,&snapped));
                    assert(!memcmp(camera.desired_position,desired,12));
                    control.primary_position=control.secondary_position=NULL;control.diagnostic=0;
                    MessiahWorldActors *owned_world=NULL;
                    assert(!messiah_world_actors_create(1,100000,&owned_world));
                    MessiahWorldCamera owned_camera={0};owned_camera.update=camera;
                    assert(!messiah_world_camera_restore(owned_world,&owned_camera));
                    control.alternative_bypass=0;
                    MessiahWorldCollisionCarry before_view=*messiah_world_collision_carry(owned_world);
                    float invalid_view_up[3]={NAN,1,0},view_up[3]={0,1,0};flags=77;snapped=99;
                    assert(messiah_world_camera_advance_view(owned_world,registry,1,3,&camera_config,&a,&b,
                        &control,invalid_view_up,&flags,&snapped)==-1);
                    assert(!memcmp(&owned_camera,messiah_world_camera(owned_world),sizeof owned_camera));
                    assert(!memcmp(&before_view,messiah_world_collision_carry(owned_world),sizeof before_view));
                    assert(flags==77 && snapped==99);
                    assert(!messiah_world_camera_advance_view(owned_world,registry,1,3,&camera_config,&a,&b,
                        &control,view_up,&flags,&snapped));
                    assert(messiah_world_camera(owned_world)->view_known);
                    assert(flags && snapped && messiah_world_camera(owned_world)->update.motion.position[1]>obstacle_end[1]);
                    MessiahWorldCollisionCarry shared=*messiah_world_collision_carry(owned_world);
                    assert(shared.scale>0 && shared.contacts>0);
                    /* No-query frame must retain ALL shared query data. */
                    control.alternative_bypass=1;
                    assert(!messiah_world_camera_advance(owned_world,registry,1,0,&camera_config,&a,&b,&control,&flags,&snapped));
                    assert(!flags && !memcmp(&shared,messiah_world_collision_carry(owned_world),sizeof shared));
                    owned_camera=*messiah_world_camera(owned_world);control.alternative_bypass=0;
                    flags=77;snapped=99;
                    assert(messiah_world_camera_advance(owned_world,registry,1,0,&camera_config,&a,&b,&control,&flags,&snapped)==-2);
                    assert(flags==77 && snapped==99 && !memcmp(&owned_camera,messiah_world_camera(owned_world),sizeof owned_camera));
                    assert(!memcmp(&shared,messiah_world_collision_carry(owned_world),sizeof shared));
                    /* Toggle captures post-motion, pre-translation position;
                     * owned lock then overrides later external snapshots. */
                    memset(&owned_camera,0,sizeof owned_camera);
                    owned_camera.update.properties.valid=31;owned_camera.update.property_speed=1;
                    owned_camera.script_controls.interpolate=1;
                    owned_camera.update.desired_position[0]=60;
                    owned_camera.update.desired_target[0]=120;
                    owned_camera.update.translation_mode=1;owned_camera.update.translation[0]=2;
                    assert(!messiah_world_camera_restore(owned_world,&owned_camera));
                    memset(&control,0,sizeof control);control.skip_zero_clearance=1;
                    control.debug_enabled=1;control.toggle_requested=1;control.motion.fixed_smoothing=1;
                    assert(!messiah_world_camera_advance(owned_world,NULL,0,0,&camera_config,&a,&b,&control,&flags,&snapped));
                    owned_camera=*messiah_world_camera(owned_world);
                    assert(owned_camera.update.position_lock_known && owned_camera.update.position_lock.enabled);
                    assert(owned_camera.update.toggle_consumed && owned_camera.update.position_lock.position[0]==10);
                    assert(!snapped && owned_camera.update.motion.position[0]==12);
                    owned_camera.script_controls.interpolate=0;
                    owned_camera.update.desired_position[0]=30;
                    assert(!messiah_world_camera_restore(owned_world,&owned_camera));
                    control.toggle_requested=0;control.secondary_position=primary;
                    assert(!messiah_world_camera_advance(owned_world,NULL,0,0,&camera_config,&a,&b,&control,&flags,&snapped));
                    owned_camera=*messiah_world_camera(owned_world);
                    assert(!owned_camera.update.toggle_consumed && owned_camera.update.desired_position[0]==10);
                    assert(owned_camera.update.motion.position[0]==12);
                    control.toggle_requested=1;
                    assert(!messiah_world_camera_advance(owned_world,NULL,0,0,&camera_config,&a,&b,&control,&flags,&snapped));
                    owned_camera=*messiah_world_camera(owned_world);
                    assert(!owned_camera.update.position_lock.enabled && owned_camera.update.toggle_consumed);
                    assert(owned_camera.update.position_lock.position[0]==10);
                    owned_camera.update.desired_position[0]=30;
                    assert(!messiah_world_camera_restore(owned_world,&owned_camera));
                    control.debug_enabled=0; /* Pending input must not toggle. */
                    assert(!messiah_world_camera_advance(owned_world,NULL,0,0,&camera_config,&a,&b,&control,&flags,&snapped));
                    owned_camera=*messiah_world_camera(owned_world);
                    assert(!owned_camera.update.toggle_consumed && !owned_camera.update.position_lock.enabled);
                    assert(owned_camera.update.motion.position[0]==32); /* Stale secondary ignored while disabled. */
                    owned_camera.update.translation[0]=NAN;
                    assert(!messiah_world_camera_restore(owned_world,&owned_camera));
                    shared=*messiah_world_collision_carry(owned_world);flags=77;snapped=99;control.debug_enabled=1;
                    assert(messiah_world_camera_advance(owned_world,NULL,0,0,&camera_config,&a,&b,&control,&flags,&snapped)==-1);
                    assert(!memcmp(&owned_camera,messiah_world_camera(owned_world),sizeof owned_camera));
                    assert(!memcmp(&shared,messiah_world_collision_carry(owned_world),sizeof shared));
                    assert(flags==77 && snapped==99);
                    messiah_world_actors_destroy(owned_world);
                }
            }
            saved=movement;config.object_budget=0;blocked=99;
            assert(messiah_scene_sight_ray(&scene,&config,&a,&b,before.start,before.end,&movement,&blocked)==-2);
            assert(blocked==99 && !memcmp(&movement,&saved,sizeof saved));
            config.object_budget=1;config.mode=1;
            assert(messiah_scene_sight_ray(&scene,&config,&a,&b,before.start,before.end,&movement,&blocked)==-1);
            assert(blocked==99 && !memcmp(&movement,&saved,sizeof saved));
            config.mode=0;
            assert(!messiah_scene_sight_ray(&scene,&config,&a,&b,before.start,before.start,&movement,&blocked));
            assert(!blocked && !movement.queries);
        }
        {
            /* Turn the fixture into a floor and exercise query-26 production. */
            float base[3]={1.2f,5,3.2f},offset[3]={0};
            MessiahSceneMoveConfig config={77,3,0,1,1,1,1,1};
            MessiahCollisionMove movement={0},saved;
            MessiahCollisionState collision={17,-9,0xdeadbeef,3},prior;
            int32_t value;
            putf(scene_data+444,0);putf(scene_data+448,1);
            putf(scene_data+499,1);putf(scene_data+503,0);
            scene.textures[0].properties=8192;
            assert(!messiah_scene_ground_check(&scene,&config,&a,&b,base,offset,1,&movement,&collision));
            assert(movement.contacts==1 && movement.queries==1);
            assert(collision.material_flags==0x32000 && collision.valid==7);
            assert(collision.angle==17 && collision.face_angle==-9);
            assert(!messiah_collision_query(&collision,26,8192,&value) && value==8192);
            saved=movement;prior=collision;config.object_budget=0;
            assert(messiah_scene_ground_check(&scene,&config,&a,&b,base,offset,1,&movement,&collision)==-2);
            assert(!memcmp(&movement,&saved,sizeof saved) && !memcmp(&collision,&prior,sizeof prior));
            config.object_budget=1;config.iterations=2;
            assert(messiah_scene_ground_check(&scene,&config,&a,&b,base,offset,1,&movement,&collision)==-1);
            assert(!memcmp(&movement,&saved,sizeof saved) && !memcmp(&collision,&prior,sizeof prior));
            config.iterations=1;base[0]=100;
            assert(!messiah_scene_ground_check(&scene,&config,&a,&b,base,offset,1,&movement,&collision));
            assert(!movement.contacts && !collision.material_flags && collision.valid==7);
            assert(!messiah_collision_query(&collision,26,8192,&value) && !value);
            /* Restore geometry for the malformed-tree check below. */
            putf(scene_data+444,1);putf(scene_data+448,0);
            putf(scene_data+499,0);putf(scene_data+503,-1);
        }
        put32(scene_data+511+20,1);
        assert(messiah_scene_faces(&scene,center,2,0,0,&a,&b,1,1,1,&sweep,&face)==-1);
        assert(!memcmp(&before,&sweep,sizeof sweep) && !memcmp(&old_face,&face,sizeof face));
    }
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
