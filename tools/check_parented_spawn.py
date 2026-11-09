"""Compare native parented-spawn pose fields with original44531c..445556."""
import argparse,ctypes as c,hashlib,json,random,struct,subprocess,tempfile
from pathlib import Path
SHIM=r'''
#include "messiah_world_actor.h"
#include <string.h>
int check_pose(unsigned type,unsigned cls,unsigned parent_present,unsigned source_type,
    unsigned has_matrix,unsigned has_angles,const float *matrix,const float *parent_matrix,
    const float *angles,float *result,unsigned *link) {
    uint8_t cmp[44+542+9+56]={0},geometry[200]={0},cache[2]={0};
    size_t h=44,program=h+542+9;
    cmp[12]=cmp[20]=1;cmp[h]=9;cmp[h+4]=2;cmp[h+0x33]=0x3e;
    cmp[h+9]=25;cmp[h+0x34]=235;cmp[h+0x3c]=100;
    memcpy(cmp+h+542,"PC\\X.DCR",9);cmp[program+4]=2;cmp[program+6]=7;
    geometry[28]=1;geometry[32]=44;geometry[36]=184;geometry[56]=geometry[57]=255;
    MessiahModel *model=NULL;MessiahWorldActors *world=NULL;uint64_t p,r,child;
    float point[3]={1,2,3};int status=-1;
    if (messiah_model_create_cached(geometry,sizeof geometry,cache,2,0.125f,8,0,0x80,1000,&model)) goto done;
    if (messiah_world_actors_create(3,100000,&world)) goto done;
    if (messiah_world_actor_spawn(world,cmp,sizeof cmp,7,model,0,1,1,point,100000,&p) ||
        messiah_world_actor_spawn(world,cmp,sizeof cmp,7,model,0,1,2,point,100000,&r)) goto done;
    MessiahWorldActor *parent=messiah_world_actor_get(world,p),*root=messiah_world_actor_get(world,r);
    parent->animation_source=r;root->actor.core.type=(uint8_t)source_type;
    memcpy(parent->orientation,parent_matrix,48);cmp[h+8]=(uint8_t)type;cmp[h+0x104]=(uint8_t)cls;
    if (messiah_world_actor_spawn_parented(world,cmp,sizeof cmp,7,model,0,1,3,point,
        parent_present?p:0,has_matrix?matrix:NULL,has_angles?angles:NULL,100000,&child)) goto done;
    MessiahWorldActor *a=messiah_world_actor_get(world,child);
    memcpy(result,a->orientation,48);memcpy(result+12,a->rotation_alternate,48);
    memcpy(result+24,a->rotation_delta,12);
    *link=a->animation_source==p?1:a->animation_source==r?2:0;status=0;
done:
    messiah_world_actors_destroy(world);messiah_model_destroy(model);return status;
}
'''
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,0x10000)
    actor=base;parent=base+4096;source=base+8192;header=base+12288;matrix=base+16384;angles=matrix+128;stack=base+32768
    def put(at,fmt,*values):u.mem_write(at,struct.pack('<'+fmt,*values))
    rng=random.Random(0x44531c);resets=0
    with tempfile.TemporaryDirectory(dir=library.parent) as tmp:
        path=Path(tmp);(path/'shim.c').write_text(SHIM)
        subprocess.run(['cc','-shared','-fPIC','-I','native/include',str(path/'shim.c'),str(library.resolve()),'-Wl,-rpath,'+str(library.resolve().parent),'-lm','-o',str(path/'shim.so')],check=True)
        lib=c.CDLL(str((path/'shim.so').resolve()));f=lib.check_pose
        f.argtypes=[c.c_uint]*6+[c.POINTER(c.c_float)]*4+[c.POINTER(c.c_uint)]
        for case in range(1024):
            kind=rng.choice([0,1,8,0x10,0x20,0x81,0xff]);cls=rng.choice([0,0x10,0xff])
            present=case%3!=0;root_type=rng.choice([0,0x20,0xff]);has_matrix=case%4!=0;has_angles=case%5!=0
            m=(c.c_float*12)(*[rng.uniform(-100,100) for _ in range(12)])
            pm=(c.c_float*12)(*[rng.uniform(-100,100) for _ in range(12)])
            a=(c.c_float*3)(*[rng.uniform(-4096,4096) for _ in range(3)])
            u.mem_write(actor,bytes(0x274));put(header+8,'B',kind);put(header+0x104,'I',cls)
            put(parent+0x268,'I',source);put(source+0x18d,'B',root_type)
            u.mem_write(parent+0x78,bytes(pm));u.mem_write(matrix,bytes(m));u.mem_write(angles,bytes(a))
            put(stack+0xa4,'I',header);put(stack+0xb4,'I',parent if present else 0);put(stack+0xf0,'I',angles if has_angles else 0)
            u.reg_write(UC_X86_REG_ESP,stack);u.reg_write(UC_X86_REG_EBP,actor)
            u.reg_write(UC_X86_REG_EBX,parent if present else 0);u.reg_write(UC_X86_REG_ESI,matrix if has_matrix else 0)
            u.emu_start(0x44531c,0x445556,count=2000);assert u.reg_read(UC_X86_REG_EIP)==0x445556
            out=(c.c_float*27)();link=c.c_uint()
            assert not f(kind,cls,present,root_type,has_matrix,has_angles,m,pm,a,out,c.byref(link))
            expected=bytes(u.mem_read(actor+0x78,48))+bytes(u.mem_read(actor+0x108,48))+bytes(u.mem_read(actor+0x60,12))
            assert bytes(out)==expected,case
            original_link=struct.unpack('<I',u.mem_read(actor+0x268,4))[0]
            assert link.value=={0:0,parent:1,source:2}[original_link],case
            resets+=bool(cls&0x10 and present and root_type&0x20)
    return dict(result='PASS',cases=1024,special_resets=resets,scope='Original44531c..445556 without hooks versus native world spawn pose/source fields. Not full constructor, player override, collision, activation, or lifecycle.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
