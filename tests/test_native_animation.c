#include "messiah_animation.h"
#include "messiah_action_animation.h"
#include <assert.h>
#include <string.h>
static void test_pose_binding(void) {
    MessiahActionAnimationGroup current={0},old={0};
    MessiahAnimationPlayback playback={0};playback.group=&current;playback.previous_group=&old;
    playback.phase=123456;playback.previous_frame=7;playback.blend_left=1;playback.blend_total=4;
    MessiahAnimationPoseBinding binding={0};
    assert(!messiah_animation_pose_bind(&playback,&binding));
    assert(binding.first==&current && binding.second==&old && binding.packed_frame==123456);
    assert(binding.second_frame==7 && binding.blend==0.25f && !playback.blend_left && playback.previous_group==&old);
    assert(!messiah_animation_pose_bind(&playback,&binding));
    assert(binding.second==&old && !playback.previous_group && binding.blend==0.25f);
    assert(!messiah_animation_pose_bind(&playback,&binding));assert(!binding.second);
    playback.blend_left=1;playback.blend_total=0;
    MessiahAnimationPlayback saved=playback;MessiahAnimationPoseBinding before=binding;
    assert(messiah_animation_pose_bind(&playback,&binding)==-1);
    assert(!memcmp(&saved,&playback,sizeof saved) && !memcmp(&binding,&before,sizeof before));
}
static void test_clock(void) {
    MessiahActionAnimationGroup group={0};group.sequence.field0=2;group.speed=65536;
    uint8_t action[52]={0};MessiahAnimationClock clock={0};MessiahAnimationClockEffect effect={0};
    assert(!messiah_animation_clock_step(&clock,&group,action,&effect));
    assert(clock.phase==65536 && !effect.ended);
    clock.state=0x10000;
    assert(!messiah_animation_clock_step(&clock,&group,action,&effect));
    assert(clock.phase==65536 && !clock.state && !effect.ended);
    clock.state=0x200;action[12]=0xfe;action[13]=0xff;group.range_start=1;
    assert(!messiah_animation_clock_step(&clock,&group,action,&effect));
    assert(clock.phase==65536 && clock.events==8 && !clock.state);
    assert(effect.ended && effect.release_constraint && effect.rotation_degrees==-2);
    action[31]=8;group.range_start=0;
    assert(!messiah_animation_clock_step(&clock,&group,action,&effect));
    assert(clock.phase==65536 && effect.ended);
    memset(action+28,255,4);
    assert(!messiah_animation_clock_step(&clock,&group,action,&effect));
    assert(!clock.phase && effect.ended);
    group.sequence.field0=1;
    assert(!messiah_animation_clock_step(&clock,&group,action,&effect));
    assert(clock.core_flags==0x8000000 && !clock.phase);
    clock.state=0x10200;clock.phase=0xffffffff;clock.events=0x1234;
    MessiahAnimationClock saved=clock;
    assert(!messiah_animation_clock_step(&clock,NULL,NULL,&effect));
    assert(!memcmp(&clock,&saved,sizeof clock));
    assert(!effect.ended && !effect.release_constraint && !effect.rotation_degrees);
    MessiahAnimationClockEffect saved_effect=effect;
    assert(messiah_animation_clock_step(&clock,&group,NULL,&effect)==-1);
    assert(!memcmp(&clock,&saved,sizeof clock) && !memcmp(&effect,&saved_effect,sizeof effect));
}
static void test_action_resources(void) {
    uint8_t data[32]={2,0,1,0,0,0,0,0,1,0,0,0,7,0,255,255,0,128,255,127,24,0,0,0};
    uint8_t idx[128]={0}, cmp[142]={0};
    idx[0]='A';idx[124]=32;
    MessiahAnimationArchive archive;
    assert(!messiah_animation_archive_open(&archive,idx,128,data,32));
    cmp[3]=130;cmp[32]=3;
    for(unsigned i=0;i<3;++i) {
        uint8_t *p=cmp+52+i*30;
        p[0]=2;p[4]=i==2?255:127;p[5]=(uint8_t)i;p[6]=100;
        memset(p+12,255,12);p[28]='A';
    }
    MessiahCmpAction action={0};
    MessiahActionAnimations out={0};
    assert(messiah_action_animations_build(cmp,sizeof(cmp),&action,&archive,&out)==-2);
    assert(out.part_count==3 && out.group_count==2);
    MessiahAnimation parts[3];MessiahActionAnimationGroup groups[2];
    out.parts=parts;out.groups=groups;out.part_capacity=3;out.group_capacity=2;
    assert(!messiah_action_animations_build(cmp,sizeof(cmp),&action,&archive,&out));
    assert(groups[0].part_count==2 && groups[0].sequence.field0==4);
    assert(groups[0].range_start==1 && groups[0].range_end==6);
    assert(groups[0].speed==65536 && groups[0].sound_id==-1 && groups[0].flags==130);
    assert(groups[1].first_part==2 && groups[1].sequence.field0==2);
    assert(groups[1].range_start==0 && groups[1].range_end==2);
    for(size_t n=0;n<sizeof(cmp);++n)
        assert(messiah_action_animations_build(cmp,n,&action,&archive,&out)==-1);
    cmp[80]='B';
    assert(messiah_action_animations_build(cmp,sizeof(cmp),&action,&archive,&out)==-1);
    cmp[80]='A';cmp[81]='X';
    assert(messiah_action_animations_build(cmp,sizeof(cmp),&action,&archive,&out)==-1);
    MessiahAnimationRandom random={{0,0,0}}, saved_random=random;
    size_t selected=42;uint8_t ordinal=99;
    assert(!messiah_action_animation_select(groups,2,&random,0,0,&selected,&ordinal));
    assert(selected==0 && ordinal==0);
    groups[0].class_filter=1;
    assert(!messiah_action_animation_select(groups,2,&random,0,0,&selected,&ordinal));
    assert(selected==1 && ordinal==1);
    groups[1].flag_filter=2;
    assert(!messiah_action_animation_select(groups,2,&random,0,0,&selected,&ordinal));
    assert(selected==SIZE_MAX && ordinal==2);
    assert(!messiah_action_animation_select(NULL,0,&random,0,0,&selected,&ordinal));
    assert(selected==SIZE_MAX && ordinal==2 && !memcmp(&random,&saved_random,sizeof(random)));
    assert(messiah_action_animation_select(NULL,2,&random,0,0,&selected,&ordinal)==-1);
    cmp[32]=0;
    assert(!messiah_action_animations_build(cmp,52,&action,&archive,&out));
    assert(!out.part_count && !out.group_count);
}
static void test_transition(void) {
    uint8_t old[52]={1,0,3,8}, next[52]={2,0,5,8};
    MessiahActionAnimationGroup a={0}, b={0};
    a.sequence.field0=10;b.sequence.field0=20;
    MessiahAnimationPlayback state={0};
    state.action=old;state.group=&a;state.phase=5u<<16;state.model_flags=4;
    MessiahAnimationTransitionEffect effect={0};
    assert(!messiah_animation_transition(&state,next,&b,100,-10,&effect));
    assert(state.phase==10u<<16 && state.previous_frame==5 && state.blend_left==5 && state.blend_total==5);
    assert(state.group==&b && state.previous_group==&a && state.current_action==2);
    assert(state.model_flags==5 && state.body_radius==100 && state.body_offset==-10 && !effect.rotate);
    MessiahAnimationPlayback saved=state;
    next[2]=255;
    assert(messiah_animation_transition(&state,next,&b,100,-10,&effect)==-1);
    assert(!memcmp(&saved,&state,sizeof(state)));
    next[2]=5;state.group=NULL;saved=state;
    assert(messiah_animation_transition(&state,next,&b,100,-10,&effect)==-1);
    assert(!memcmp(&saved,&state,sizeof(state)));
    next[3]=0;
    assert(!messiah_animation_transition(&state,next,&b,100,-10,&effect));
    assert(!state.phase);
}
int main(void) {
    test_pose_binding();
    test_clock();
    test_transition();
    test_action_resources();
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
