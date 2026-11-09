#include "messiah_collision.h"
#include <assert.h>
#include <float.h>
#include <math.h>
#include <string.h>

static int fail_second_move_query(void *context,const float center[3],float radius,
    MessiahCollisionSweep *sweep,MessiahCollisionFace *face,
    MessiahCollisionAssociation *association,uint32_t *material_flags) {
    unsigned *count=context;
    (void)center;(void)radius;(void)face;(void)association;
    if (++*count==2) return -2;
    sweep->upper=.5f;sweep->normal[0]=-1;sweep->normal[1]=sweep->normal[2]=0;
    *material_flags=7;
    return 1;
}

static void tree_tests(void) {
    MessiahCollisionNode nodes[3]={
        {{0,0,0},10,1,2,0}, {{-1,0,0},1,SIZE_MAX,0,19},
        {{1,0,0},1,SIZE_MAX,0,42}};
    size_t stack[4],count;
    uint16_t output[2]={7,8};
    float center[3]={0,0,0};
    assert(!messiah_collision_candidates(nodes,3,0,center,1,output,2,stack,4,3,&count));
    assert(count==2 && output[0]==19 && output[1]==42);
    /* Tangency is excluded, even for a point query. */
    assert(!messiah_collision_candidates(nodes,3,0,center,0,output,2,stack,4,3,&count) && count==0);
    assert(messiah_collision_candidates(nodes,3,0,center,1,output,1,stack,4,3,&count)==-2 && count==1);
    assert(messiah_collision_candidates(nodes,3,0,center,1,output,2,stack,1,3,&count)==-2 && count==0);
    nodes[0].left=0;
    assert(messiah_collision_candidates(nodes,3,0,center,1,output,2,stack,4,2,&count)==-2);
    nodes[0].left=99;
    assert(messiah_collision_candidates(nodes,3,0,center,1,output,2,stack,4,3,&count)==-1);
    nodes[0].radius=NAN;
    assert(messiah_collision_candidates(nodes,3,0,center,1,output,2,stack,4,3,&count)==-1);
    assert(messiah_collision_candidates(nodes,3,0,center,-1,output,2,stack,4,3,&count)==-1);
    {
        /* One radius-1 leaf, ID 0x1234; high half of leaf word is ignored. */
        unsigned char raw[28]={1,0,0,0};
        size_t consumed;
        raw[18]=128; raw[19]=63; raw[24]=0x34; raw[25]=0x12; raw[26]=0xab;
        assert(messiah_collision_tree_load(raw,sizeof raw,0,0,&count,&consumed)==-2);
        assert(count==1 && consumed==28);
        assert(!messiah_collision_tree_load(raw,sizeof raw,nodes,3,&count,&consumed));
        assert(nodes[0].radius==1 && nodes[0].left==SIZE_MAX && nodes[0].leaf==0x1234);
        assert(messiah_collision_tree_load(raw,27,nodes,3,&count,&consumed)==-1);
        raw[20]=1; /* Out-of-range child, not a host pointer. */
        assert(messiah_collision_tree_load(raw,sizeof raw,nodes,3,&count,&consumed)==-1);
        memset(raw,0,sizeof raw);
        assert(!messiah_collision_tree_load(raw,sizeof raw,0,0,&count,&consumed));
        assert(count==0 && consumed==4);
    }
}

int main(void) {
    {
        float base[3]={1,30,3},offset[3]={4,5,6};
        MessiahCollisionGroundSweep out,before;
        assert(!messiah_collision_ground_sweep(base,offset,65535,&out));
        assert(out.start[0]==5 && out.start[1]==35 && out.start[2]==9);
        assert(out.end[0]==5 && out.end[1]==15 && out.end[2]==9 && out.radius==65535);
        before=out;offset[2]=NAN;
        assert(messiah_collision_ground_sweep(base,offset,0,&out)==-1 && !memcmp(&out,&before,sizeof out));
        offset[2]=base[2]=FLT_MAX;
        assert(messiah_collision_ground_sweep(base,offset,0,&out)==-1 && !memcmp(&out,&before,sizeof out));
        assert(messiah_collision_ground_sweep(0,offset,0,&out)==-1);
    }
    tree_tests();
    {
        MessiahCollisionMove movement={0},saved;
        unsigned count=0;
        movement.sweep.end[0]=10;movement.sweep.radius=.5f;movement.flags=9;
        saved=movement;
        assert(messiah_collision_move(&movement,3,fail_second_move_query,&count)==-2 && count==2);
        assert(!memcmp(&movement,&saved,sizeof saved));
        {
            MessiahCollisionMotion motion={{1,2,3},2,{7,8,9}},original=motion;
            count=0;
            assert(messiah_collision_move_motion(&movement,3,fail_second_move_query,&count,&motion)==-2 && count==2);
            assert(!memcmp(&movement,&saved,sizeof saved));
            assert(!memcmp(&motion,&original,sizeof motion));
            movement.sweep.end[0]=0;count=0;
            assert(!messiah_collision_move_motion(&movement,3,fail_second_move_query,&count,&motion));
            assert(count==0 && !memcmp(&motion,&original,sizeof motion));
        }
        movement.sweep.end[0]=0;count=0;
        assert(!messiah_collision_move(&movement,3,fail_second_move_query,&count));
        assert(count==0 && movement.queries==0 && movement.position[0]==0);
    }
    {
        MessiahCollisionMove movement={0},saved;
        MessiahCollisionMotion motion={{7,8,9},2,{7,8,9}},original=motion;
        MessiahCollisionDirection initial={{0,2,0},0};
        unsigned count=0;
        movement.sweep.end[0]=10;movement.sweep.radius=.5f;
        saved=movement;
        assert(!messiah_collision_move_prepared(&movement,3,fail_second_move_query,&count,&motion,&initial));
        assert(count==0 && movement.position[0]==0 && movement.sweep.direction[1]==2);
        assert(!memcmp(&motion,&original,sizeof motion));
        movement=saved;initial.scale=10;
        assert(messiah_collision_move_prepared(&movement,3,fail_second_move_query,&count,&motion,&initial)==-2);
        assert(!memcmp(&movement,&saved,sizeof saved) && !memcmp(&motion,&original,sizeof motion));
        count=0;initial.scale=-1;
        assert(messiah_collision_move_prepared(&movement,3,fail_second_move_query,&count,&motion,&initial)==-1);
        assert(count==0 && !memcmp(&movement,&saved,sizeof saved));
    }
    {
        MessiahCollisionSweep sweep={{0,0,0},{10,0,0},{1,0,0},.5f,10,0,.5f,9,{-1,0,0}},before=sweep;
        uint32_t flags=7;
        assert(messiah_collision_response_step(&sweep,2,&flags)==1);
        assert(sweep.start[0]==4 && fabsf(sweep.end[0]-2.99f)<1e-6f);
        assert(sweep.direction[0]==-1 && fabsf(sweep.scale-1.01f)<1e-6f && flags==(7|0x100000));
        sweep=before;flags=7;
        assert(messiah_collision_response_step(&sweep,1,&flags)==1);
        assert(sweep.start[0]==4 && sweep.end[0]==4 && sweep.scale==10 && sweep.direction[0]==1);
        sweep=before;sweep.upper=1;before=sweep;flags=7;
        assert(messiah_collision_response_step(&sweep,2,&flags)==0);
        assert(!memcmp(&sweep,&before,sizeof sweep) && flags==7);
        assert(messiah_collision_response_step(&sweep,0,&flags)==-1);
        assert(!memcmp(&sweep,&before,sizeof sweep) && flags==7);
        sweep.upper=.05f;sweep.normal[0]=0;sweep.normal[1]=1;
        assert(messiah_collision_response_step(&sweep,1,&flags)==1);
        assert(sweep.start[0]==0 && sweep.end[0]==0 && flags==(7|0x80000));
    }
    {
        MessiahCollisionSweep sweep={{0,0,0},{10,0,0},{1,0,0},.5f,10,0,.5f,9,{-1,0,0}},saved=sweep;
        MessiahCollisionMotion motion={{7,8,9},0,{0,0,0}},original=motion;
        uint32_t flags=7;
        assert(messiah_collision_response_motion(&sweep,2,&flags,&motion)==1);
        assert(motion.direction[0]==1 && motion.direction[1]==0 && motion.scale==10);
        assert(motion.projected[0]==0 && fabsf(sweep.end[0]-2.99f)<1e-6f);
        sweep=saved;motion=original;motion.scale=2;flags=7;
        assert(messiah_collision_response_motion(&sweep,2,&flags,&motion)==1);
        assert(motion.direction[0]==-1 && motion.projected[0]==-1 && motion.scale==10);
        sweep=saved;motion=original;motion.scale=FLT_MAX;motion.projected[0]=DBL_MAX;
        original=motion;flags=7;
        sweep.normal[0]=-2;saved=sweep;
        assert(messiah_collision_response_motion(&sweep,2,&flags,&motion)==-1);
        assert(!memcmp(&sweep,&saved,sizeof sweep) && !memcmp(&motion,&original,sizeof motion) && flags==7);
    }
    {
        float v[4][3]={{0,0,0},{2,0,0},{2,2,0},{0,2,0}},n[3]={0,0,-1};
        float center[3]={1,-.2f,0};uint8_t metadata[68]={0};metadata[6]=3;
        MessiahCollisionSweep sweep={{1,-.2f,-2},{1,-.2f,2},{0,0,1},.5f,4,0,1,9,{7,8,9}},before;
        MessiahCollisionFace face={0},old;
        MessiahCollisionAssociation association={7,8,9},candidate={11,12,13},saved;
        before=sweep;old=face;saved=association;
        assert(messiah_collision_polygon_contact(&sweep,&face,&association,&candidate,0,0,metadata,v,4,n,center,2.5f,4)==0);
        assert(!memcmp(&association,&saved,sizeof saved));
        assert(messiah_collision_polygon_contact(&sweep,&face,&association,&candidate,0,1,metadata,v,4,n,center,2.5f,4)==1);
        assert(association.material==11 && association.object==12 && association.owner==13);
        assert(face.object==0 && sweep.response_marker==1); /* Boundary association differs from face object. */
        sweep=before;face=old;association=saved;
        sweep.start[1]=sweep.end[1]=1;before=sweep;
        assert(messiah_collision_polygon_contact(&sweep,&face,&association,&candidate,0,1,metadata,v,4,n,center,NAN,4)==-1);
        assert(!memcmp(&sweep,&before,sizeof sweep) && !memcmp(&face,&old,sizeof face) && !memcmp(&association,&saved,sizeof saved));
        assert(messiah_collision_polygon_contact(&sweep,&face,&association,&candidate,0,0,metadata,v,4,n,NULL,NAN,NAN)==1);
        assert(face.object==12 && association.object==12 && sweep.response_marker==0);
    }
    {
        float vertices[4][3]={{0,0,0},{2,0,0},{2,2,0},{0,2,0}};
        float n[3]={0,0,-1},center[3]={-.2f,-.2f,0};
        MessiahCollisionSweep sweep={{-.2f,-.2f,-2},{-.2f,-.2f,2},{0,0,1},.5f,4,0,1,9,{7,8,9}},before;
        MessiahCollisionFace face={0},old;
        before=sweep;old=face;
        assert(messiah_collision_boundary(&sweep,&face,27,1,vertices,4,n,center,2.5f,4)==1);
        assert(face.special_object==27 && fabsf(sweep.upper-.39692235f)<1e-7f);
        sweep=before;face=old;
        vertices[1][0]=NAN; /* Fail after an otherwise successful vertex 0. */
        assert(messiah_collision_boundary(&sweep,&face,27,1,vertices,4,n,center,2.5f,4)==-1);
        assert(!memcmp(&sweep,&before,sizeof sweep) && !memcmp(&face,&old,sizeof face));
        vertices[1][0]=2;
        assert(messiah_collision_boundary(&sweep,&face,27,1,vertices,2,n,center,2.5f,4)==-1);
        assert(messiah_collision_boundary(&sweep,&face,27,1,vertices,3,n,center,2.5f,4)==1);
    }
    {
        float a[3]={0,0,0},b[3]={2,0,0},n[3]={0,0,-1};
        MessiahCollisionSweep sweep={{1,-.2f,-2},{1,-.2f,2},{0,0,1},.5f,4,.9f,1,9,{7,8,9}},before;
        before=sweep;
        assert(messiah_collision_edge(&sweep,a,b,n)==1);
        assert(fabsf(sweep.upper-.38543561f)<1e-7f && sweep.response_marker==1);
        assert(sweep.normal[0]==0 && sweep.normal[1]==-.4f && fabsf(sweep.normal[2]+.91651511f)<1e-7f);
        sweep=before;sweep.upper=.1f;before=sweep;
        assert(messiah_collision_edge(&sweep,a,b,n)==0 && !memcmp(&sweep,&before,sizeof sweep));
        sweep.upper=1;sweep.start[1]=sweep.end[1]=-.5f;before=sweep;
        assert(messiah_collision_edge(&sweep,a,b,n)==0 && !memcmp(&sweep,&before,sizeof sweep));
        sweep.scale=0;before=sweep;
        assert(messiah_collision_edge(&sweep,a,b,n)==-1 && !memcmp(&sweep,&before,sizeof sweep));
    }
    {
        float a[3]={0,0,0},b[3]={2,0,0},n[3]={0,0,-1};
        float start[3]={1,-.2f,-2},end[3]={1,-.2f,2};
        MessiahCollisionEdgeProjection p,before;
        assert(!messiah_collision_edge_project(a,b,n,start,end,&p));
        assert(p.length==2 && p.start[0]==-.2f && p.start[1]==2 && p.start[2]==1);
        assert(p.end[0]==-.2f && p.end[1]==-2 && p.end[2]==1);
        before=p;n[0]=NAN;
        assert(messiah_collision_edge_project(a,b,n,start,end,&p)==-1);
        assert(!memcmp(&p,&before,sizeof p));
        n[0]=0;
        assert(!messiah_collision_edge_project(a,a,n,start,end,&p));
        assert(p.length==0 && p.start[0]==0 && p.start[1]==2 && p.start[2]==0);
    }
    {
        MessiahCollisionSweep sweep={{-.2f,-.2f,-2},{-.2f,-.2f,2},{0,0,1},.5f,4,.9f,1,9,{7,8,9}},before;
        MessiahCollisionFace face={0},old;
        float vertex[3]={0,0,0},center[3]={-.2f,-.2f,0};
        face.object=8;face.special_object=9;before=sweep;old=face;
        assert(messiah_collision_vertex(&sweep,&face,27,1,vertex,center,2.5f,4)==1);
        assert(fabsf(sweep.upper-.39692235f)<1e-7f && sweep.response_marker==1);
        assert(face.object==8 && face.special_object==27);
        assert(fabsf(sweep.normal[2]+.82462114f)<1e-7f);
        sweep=before;face=old;
        assert(messiah_collision_vertex(&sweep,&face,27,1,vertex,center,0,4)==0);
        assert(!memcmp(&sweep,&before,sizeof sweep) && !memcmp(&face,&old,sizeof face));
        assert(messiah_collision_vertex(&sweep,&face,27,1,vertex,center,2.5f,NAN)==-1);
        assert(!memcmp(&sweep,&before,sizeof sweep) && !memcmp(&face,&old,sizeof face));
        assert(messiah_collision_vertex(&sweep,&face,27,0,vertex,center,2.5f,1)==1);
        assert(face.special_object==9 && sweep.normal[2]<-3);
    }
    {
        double fraction=77;
        /* Original extended-positive root may round to zero in its double store;
           the default 1 survives selection when the upper bound exceeds 1. */
        assert(messiah_collision_vertex_time(1e308,0,0x1p-1074,2,&fraction)==1 && fraction==1);
        assert(messiah_collision_vertex_time(1e308,0,0x1p-1074,1,&fraction)==0 && fraction==1);
        assert(messiah_collision_vertex_time(1,-1,.25,1,&fraction)==1 && fraction==.25);
        assert(messiah_collision_vertex_time(1,-1,.25,.25f,&fraction)==0 && fraction==.25);
        assert(messiah_collision_vertex_time(1,-1,0,1,&fraction)==0 && fraction==.25);
        assert(messiah_collision_vertex_time(1,1,.25,1,&fraction)==0 && fraction==.25);
        assert(messiah_collision_vertex_time(0,-1,.25,1,&fraction)==-1 && fraction==.25);
        assert(messiah_collision_vertex_time(1,NAN,.25,1,&fraction)==-1 && fraction==.25);
        assert(messiah_collision_vertex_time(1,-1,1,1,&fraction)==0 && fraction==.25);
    }
    {
        float start[3]={1,2,3},direction[3]={0,0,1},center[3]={7,8,9},radius=11;
        assert(!messiah_collision_motion_sphere(start,direction,6,2,center,&radius));
        assert(center[0]==1 && center[1]==2 && center[2]==6 && radius==5);
        direction[2]=INFINITY;
        assert(messiah_collision_motion_sphere(start,direction,6,2,center,&radius)==-1);
        assert(center[2]==6 && radius==5);
        direction[2]=1;
        assert(messiah_collision_motion_sphere(start,direction,FLT_MAX,FLT_MAX,center,&radius)==-1);
        assert(center[2]==6 && radius==5);
        assert(!messiah_collision_motion_sphere(start,direction,0,2,start,&radius));
        assert(start[0]==1 && start[2]==3 && radius==2);
    }
    {
        float matrix[12]={0,1,0,-1,0,0,0,0,1,10,20,30};
        float input[3]={2,3,4},out[3]={0};
        assert(!messiah_collision_transform(input,matrix,0,out));
        assert(out[0]==-3 && out[1]==2 && out[2]==4);
        assert(!messiah_collision_transform(input,matrix,1,input));
        assert(input[0]==7 && input[1]==22 && input[2]==34);
        matrix[9]=NAN;
        assert(messiah_collision_transform(input,matrix,1,out)==-1);
        assert(out[0]==-3 && out[1]==2 && out[2]==4);
        assert(!messiah_collision_transform(input,matrix,0,out));
    }
    {
        float vertices[4][3]={{0,0,0},{2,0,0},{2,2,0},{0,2,0}};
        float normal[3]={0,0,-1}; uint8_t metadata[68]={0};
        MessiahCollisionSweep sweep={{1,.5f,-2},{1,.5f,2},{0,0,4},0,1,0,1,9,{7,8,9}},saved;
        MessiahCollisionFace face={0},old;
        metadata[6]=3;face.edges[3]=77;
        assert(messiah_collision_face(&sweep,&face,42,1,metadata,vertices,4,normal)==1);
        assert(sweep.upper==.5f && sweep.response_marker==0 && sweep.normal[2]==-1);
        assert(face.object==42 && face.special_object==42 && face.corners==4);
        saved=sweep;old=face;
        assert(messiah_collision_face(&sweep,&face,99,0,metadata,vertices,4,normal)==0);
        assert(!memcmp(&saved,&sweep,sizeof sweep) && !memcmp(&old,&face,sizeof face));
        for (unsigned i=0;i<4;++i) vertices[i][2]=1;
        assert(messiah_collision_face(&sweep,&face,99,0,metadata,vertices,4,normal)==0);
        assert(!memcmp(&old,&face,sizeof face));
        for (unsigned i=0;i<4;++i) vertices[i][2]=-1;
        metadata[6]=metadata[7]=255;old=face;
        assert(messiah_collision_face(&sweep,&face,99,0,metadata,vertices,3,normal)==1);
        assert(sweep.upper==.25f && face.object==99 && face.special_object==42 && face.corners==3);
        assert(face.edges[3]==old.edges[3]);
        saved=sweep;old=face;
        assert(messiah_collision_face(&sweep,&face,99,0,metadata,vertices,4,normal)==-1);
        assert(!memcmp(&saved,&sweep,sizeof sweep) && !memcmp(&old,&face,sizeof face));
    }
    {
        const float vertices[4][3]={{0,0,0},{2,0,0},{2,2,0},{0,2,0}};
        float normal[3]={0,0,-1},point[3]={1,1,0};
        double edges[4],saved[4];
        assert(messiah_collision_contains(vertices,4,normal,point,edges)==1);
        for (unsigned i=0;i<4;++i) assert(edges[i]==2);
        memcpy(saved,edges,sizeof edges);
        point[0]=3;
        assert(messiah_collision_contains(vertices,4,normal,point,edges)==0);
        assert(!memcmp(saved,edges,sizeof edges));
        point[0]=-.04f;
        assert(messiah_collision_contains(vertices,4,normal,point,edges)==1);
        point[0]=-.05f;
        assert(messiah_collision_contains(vertices,4,normal,point,edges)==0);
        point[0]=1; point[1]=.5f;
        assert(messiah_collision_contains(vertices,3,normal,point,edges)==1 && edges[3]==0);
        normal[2]=1;
        assert(messiah_collision_contains(vertices,3,normal,point,edges)==0);
        normal[2]=NAN;
        assert(messiah_collision_contains(vertices,3,normal,point,edges)==-1);
        assert(messiah_collision_contains(vertices,2,normal,point,edges)==-1);
    }
    {
        float distances[2]={3,-1},start[3]={0,3,0},direction[3]={0,-1,0},normal[3]={0,1,0};
        MessiahCollisionCandidate candidate={0},saved;
        assert(messiah_collision_candidate(distances,1,0,1,4,start,direction,normal,&candidate)==1);
        assert(candidate.fraction==.5 && candidate.point[0]==0 && candidate.point[1]==0 && candidate.point[2]==0);
        saved=candidate;
        assert(messiah_collision_candidate(distances,1,.5f,1,4,start,direction,normal,&candidate)==1);
        assert(messiah_collision_candidate(distances,1,0,.5f,4,start,direction,normal,&candidate)==0);
        assert(!memcmp(&saved,&candidate,sizeof saved));
        distances[1]=3;
        assert(messiah_collision_candidate(distances,1,0,1,4,start,direction,normal,&candidate)==0);
        distances[1]=-1; direction[1]=FLT_MAX;
        assert(messiah_collision_candidate(distances,1,0,1,FLT_MAX,start,direction,normal,&candidate)==-1);
        assert(!memcmp(&saved,&candidate,sizeof saved));
    }
    {
        float start[3]={0,2,0},end[3]={0,-2,0},vertex[3]={0,0,0},normal[3]={0,1,0};
        float distances[2]={17,19};
        assert(messiah_collision_plane_gate(start,end,vertex,normal,1,distances)==1);
        assert(distances[0]==2 && distances[1]==-2);
        start[1]=1;
        assert(messiah_collision_plane_gate(start,end,vertex,normal,1,distances)==1);
        end[1]=1;
        assert(messiah_collision_plane_gate(start,end,vertex,normal,1,distances)==0);
        assert(distances[0]==1 && distances[1]==-2);
        start[1]=0;end[1]=-2;
        assert(messiah_collision_plane_gate(start,end,vertex,normal,1,distances)==0);
        normal[1]=NAN;
        assert(messiah_collision_plane_gate(start,end,vertex,normal,1,distances)==-1);
        assert(distances[0]==1 && distances[1]==-2);
        start[1]=FLT_MAX;end[1]=-FLT_MAX;normal[1]=FLT_MAX;
        assert(messiah_collision_plane_gate(start,end,vertex,normal,1,distances)==-1);
        assert(distances[0]==1 && distances[1]==-2);
    }
    float v[2]={3,4},zero[2]={-0.0f,0},x[2]={1,0},y[2]={0,1};
    float opposite[2]={-1,0},bad[2]={NAN,1},big[2]={FLT_MAX,FLT_MAX};
    float tiny[2]={0x1p-149f,0};
    double length,angle;
    MessiahCollisionState state={-7,-8,0x1234,MESSIAH_COLLISION_MATERIAL},before;
    int32_t query;
    assert(!messiah_collision_normalize(v,&length) && length==5);
    assert(v[0]==.6f && v[1]==.8f);
    assert(!messiah_collision_normalize(zero,&length) && length==0 && signbit(zero[0]));
    assert(!messiah_collision_normalize(big,&length) && isfinite(length));
    assert(big[0]>.7071f && big[0]<.7072f && big[0]==big[1]);
    assert(!messiah_collision_normalize(tiny,&length) && length==0x1p-149 && tiny[0]==1);
    assert(!messiah_collision_angle(x,x,&angle) && (int)angle==2048);
    assert(!messiah_collision_angle(x,opposite,&angle) && angle==0);
    assert(!messiah_collision_angle(x,y,&angle) && (int)angle==-1024);
    assert(!messiah_collision_angle(y,x,&angle) && (int)angle==1024);
    assert(!messiah_collision_angles(&state,x,y,opposite));
    assert(state.angle==0 && state.face_angle==-1024 && state.valid==7 && state.material_flags==0x1234);
    assert(!messiah_collision_query(&state,44,-1,&query) && query==-1024);
    before=state;
    assert(messiah_collision_angles(&state,x,bad,y)==-1 && !memcmp(&before,&state,sizeof state));
    angle=123;
    assert(messiah_collision_angle(x,bad,&angle)==-1 && angle==123);
    assert(messiah_collision_normalize(bad,&angle)==-1 && isnan(bad[0]) && bad[1]==1 && angle==123);
    assert(messiah_collision_angles(0,x,y,opposite)==-1);
    return 0;
}
