#include "messiah_runtime.h"
#include <assert.h>
#include <string.h>

static void setfloat(uint8_t *p,float value) { memcpy(p,&value,4); }
int main(void) {
    uint8_t data[232]={0}, records[96], local[8]={0,0,1,0}, global[8]={0,0,1,0};
    data[56]=3;
    data[73]=1; data[74]=1; data[75]=255; data[82]=0x10; setfloat(data+84,1);
    data[104]=1; data[107]=255; data[120]=1;
    data[136]=17; data[146]=8; setfloat(data+140,2);
    data[171]=255; data[184]=1;
    data[200]=17; data[210]=12; setfloat(data+204,3);
    MessiahCommandLinks links[3]; MessiahCmpCommand commands[3]; MessiahCmpSpan operations[2];
    MessiahCmpProgram program={records,links,commands,operations,3,2,0,0,{0,0}};
    MessiahMutableScalarScope scope={local,global,NULL,1,1,0}; MessiahScalarRun report;
    assert(messiah_cmp_load_program(data,sizeof(data),0,&program)==0);
    setfloat(global+4,1);
    for (int pass=0;pass<2;++pass) {
        setfloat(local+4,4); setfloat(records+12,(float)(1-pass));
        size_t budget=100;
        assert(messiah_run_scalar(data,sizeof(data),&program,&scope,&budget,&report)==0);
        float value; memcpy(&value,local+4,4);
        assert(value==(pass?12:6)); assert(report.conditions==1);
        assert(report.operations==(size_t)(pass?1:2) && report.value==1 && !report.failure);
    }
    setfloat(records+12,1); setfloat(local+4,4); data[210]=9;
    size_t budget=100;
    assert(messiah_run_scalar(data,sizeof(data),&program,&scope,&budget,&report)==-1);
    float value; memcpy(&value,local+4,4);
    assert(value==2 && report.failure==2 && report.fault_command==2 && report.fault_operation==1);
    data[210]=12; records[10]=0; budget=100;
    assert(messiah_run_scalar(data,sizeof(data),&program,&scope,&budget,&report)==-1);
    assert(report.failure==1 && report.fault_command==0 && report.operations==0);
    records[10]=0x10; budget=2;
    assert(messiah_run_scalar(data,sizeof(data),&program,&scope,&budget,&report)==-1);
    assert(report.operations==0 && !budget);
    return 0;
}
