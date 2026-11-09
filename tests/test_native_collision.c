#include "messiah_collision.h"
#include <assert.h>
#include <float.h>
#include <math.h>
#include <string.h>

int main(void) {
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
