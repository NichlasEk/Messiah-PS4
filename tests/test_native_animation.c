#include "messiah_animation.h"
#include <assert.h>
#include <string.h>
int main(void) {
    uint8_t data[32]={2,0,1,0,0,0,0,0,1,0,0,0,7,0,255,255,0,128,255,127,24,0,0,0,0,64,0,192,255,127,0,128};
    uint8_t idx[128]={0};
    MessiahAnimation a, before; MessiahAnimationArchive archive;
    MessiahAnimationTrack t; float q[4];
    assert(!messiah_animation_open(&a,data,sizeof(data)));
    before=a;
    assert(!messiah_animation_track(&a,0,&t));
    assert(t.id==7 && t.values[0]==-0.1f && t.values[1]==-32768*0.1f && t.values[2]==32767*0.1f);
    assert(!messiah_animation_sample(&a,0,0,q));
    assert(q[0]==1 && q[1]==-1 && q[2]==32767*0x1p-14f && q[3]==-2);
    assert(messiah_animation_sample(&a,0,1,q)==-1);
    assert(messiah_animation_track(&a,1,&t)==-1);
    for(size_t n=0;n<sizeof(data);++n) {
        assert(messiah_animation_open(&a,data,n)==-1);
        assert(!memcmp(&a,&before,sizeof(a)));
    }
    memcpy(idx,"TEST.SKE",9); idx[124]=32;
    assert(!messiah_animation_archive_open(&archive,idx,128,data,32));
    assert(!messiah_animation_find(&archive,"TEST.SKE",&a));
    assert(messiah_animation_find(&archive,"test.ske",&a)==-1);
    assert(messiah_animation_archive_open(&archive,idx,127,data,32)==-1);
    idx[120]=1;
    assert(messiah_animation_archive_open(&archive,idx,128,data,32)==-1);
    idx[120]=0; memset(idx,'x',120);
    assert(messiah_animation_archive_open(&archive,idx,128,data,32)==-1);
    MessiahAnimation parts[3]={a,a,a};
    MessiahAnimationSequence sequence, saved;
    assert(!messiah_animation_sequence_open(&sequence,parts,3));
    saved=sequence;
    assert(sequence.field0==6 && sequence.track_count==3 && sequence.sample_count==1);
    for(unsigned i=0;i<3;++i) {
        assert(!messiah_animation_sequence_track(&sequence,i,&t));
        assert(t.id==7+i*2 && t.values[0]==-0.1f);
        assert(!messiah_animation_sequence_sample(&sequence,i,0,q));
        assert(q[0]==1 && q[3]==-2);
    }
    assert(messiah_animation_sequence_track(&sequence,3,&t)==-1);
    assert(messiah_animation_sequence_sample(&sequence,2,1,q)==-1);
    assert(messiah_animation_sequence_open(&sequence,parts,0)==-1);
    parts[1].sample_count=2;
    assert(messiah_animation_sequence_open(&sequence,parts,3)==-1);
    assert(!memcmp(&sequence,&saved,sizeof(sequence)));
    data[20]=255; data[21]=255; data[22]=255; data[23]=255;
    assert(messiah_animation_open(&a,data,32)==-1);
    assert(messiah_animation_open(NULL,data,32)==-1);
    assert(messiah_animation_open(&a,NULL,32)==-1);
    return 0;
}
