"""Check owned PIK resource lifetime and frames against the verified codecs."""
import argparse,ctypes as c,json
from pathlib import Path
class Info(c.Structure):_fields_=[('frames',c.c_uint32),('width',c.c_uint32),('height',c.c_uint32)]
class View(c.Structure):_fields_=[('info',Info),('rgb',c.c_void_p),('bytes',c.c_size_t)]
def check(root,palette,library):
    lib=c.CDLL(str(library.resolve()))
    create=lib.messiah_pik_image_create;create.argtypes=[c.c_void_p,c.c_size_t,c.c_void_p,c.c_size_t,c.c_size_t,c.POINTER(c.c_void_p)]
    frame=lib.messiah_pik_image_frame;frame.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(View)]
    retain=lib.messiah_pik_image_retain;retain.argtypes=[c.c_void_p]
    release=lib.messiah_pik_image_release;release.argtypes=[c.c_void_p];release.restype=None
    decode=lib.messiah_pik_frame;decode.argtypes=[c.c_void_p,c.c_size_t,c.c_size_t,c.c_void_p,c.c_size_t,c.POINTER(Info)]
    convert=lib.messiah_pik_palette_rgb;convert.argtypes=[c.c_void_p,c.c_size_t,c.c_void_p,c.c_size_t,c.c_void_p,c.c_size_t]
    successes=0;frames=0;rejected=[]
    for p in sorted(root.rglob('*')):
        if p.suffix.lower()!='.pik':continue
        data=p.read_bytes();src=c.create_string_buffer(data);pb=c.create_string_buffer(palette.read_bytes());image=c.c_void_p()
        rc=create(src,len(data),pb,512,16*1024*1024,c.byref(image))
        if rc:
            assert rc==-1 and not image.value
            rejected.append(str(p.relative_to(root)));continue
        try:
            view=View();assert not frame(image,0,c.byref(view));info=view.info
            expected=[]
            for i in range(info.frames):
                indices=c.create_string_buffer(info.width*info.height);rgb=c.create_string_buffer(info.width*info.height*3);v=Info()
                assert not decode(src,len(data),i,indices,len(indices),c.byref(v))
                assert not convert(pb,512,indices,len(indices),rgb,len(rgb))
                expected.append(rgb.raw)
            assert not retain(image);release(image)
            c.memset(src,0,len(data));c.memset(pb,0,512)
            for i,rgb in enumerate(expected):
                assert not frame(image,i,c.byref(view))
                assert view.bytes==len(rgb) and c.string_at(view.rgb,view.bytes)==rgb
                frames+=1
            old=bytes(view);assert frame(image,info.frames,c.byref(view))==-1 and bytes(view)==old
            successes+=1
        finally:release(image)
    assert rejected==['pc/fx/riotshield/hurly.pik']
    return dict(result='PASS',images=successes,frames=frames,rejected=rejected,scope='Owned resources retain verified decoded RGB after source destruction and reference release. Not an independent original-code oracle or GPU/particle lifecycle test.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('root',type=Path);p.add_argument('palette',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.root,a.palette,a.library),indent=2))
