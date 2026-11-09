#include "messiah_stm.h"
#include <assert.h>
#include <string.h>

static void put32(uint8_t *p, uint32_t n) {
    for (unsigned i = 0; i < 4; ++i) p[i] = (uint8_t)(n >> (i * 8));
}
int main(void) {
    uint8_t data[797] = {0}, output[4], expected[] = {7,7,8,9};
    MessiahStm v;
    put32(data,1); put32(data+4,2); put32(data+8,2);
    put32(data+12,792); put32(data+16,24);
    memcpy(data+792,(uint8_t[]){254,7,2,8,9},5);
    assert(messiah_stm_open(&v,data,sizeof(data)) == 0);
    assert(messiah_stm_frame(&v,0,output,sizeof(output)) == 0);
    assert(memcmp(output,expected,4) == 0);
    assert(messiah_stm_frame(&v,1,output,4) == -1);
    assert(messiah_stm_frame(&v,0,output,3) == -1);
    for (size_t n=0; n<sizeof(data); ++n) {
        int result=messiah_stm_open(&v,data,n);
        assert(result == -1 || messiah_stm_frame(&v,0,output,4) == -1);
    }
    data[792]=251; /* repeat exceeds output dimensions */
    assert(messiah_stm_open(&v,data,sizeof(data)) == 0);
    assert(messiah_stm_frame(&v,0,output,4) == -1);
    put32(data,UINT32_MAX);
    assert(messiah_stm_open(&v,data,sizeof(data)) == -1);
    assert(messiah_stm_open(&v,NULL,797) == -1);
    assert(messiah_stm_open(NULL,data,797) == -1);
    return 0;
}
