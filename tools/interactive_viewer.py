#!/usr/bin/env python3
"""Local SDL2/OpenGL research viewer; no game logic or PS4 code.

Drag left mouse to orbit; wheel zoom; WASD pan; Q/E vertical; Home reset;
Escape quit. --up z changes the diagnostic up-axis. --frames bounds a smoke run.
"""
import argparse
import ctypes as C
import ctypes.util
import json
import math
from pathlib import Path
import struct
import time
import numpy as np
from PIL import Image
try:
    from .playback import Playback
    from .stm import Stm
    from .view_set import load_set
except ImportError:
    from playback import Playback
    from stm import Stm
    from view_set import load_set


class Camera:
    def __init__(self, vertices, up='y'):
        self.up = up
        self.points = np.asarray(vertices, dtype=float)
        if up == 'z':
            self.points = self.points[:, [0, 2, 1]] * (1, 1, -1)
        self.center = (self.points.min(axis=0)+self.points.max(axis=0))/2
        self.radius = max(float(np.linalg.norm(np.ptp(self.points, axis=0)))/2, 1)
        self.reset()

    def reset(self):
        self.target = self.center.copy()
        self.distance = self.radius * 2.8
        self.yaw, self.pitch = 35., 20.

    def orbit(self, dx, dy):
        self.yaw = (self.yaw + dx * 0.3) % 360
        self.pitch = max(-89., min(89., self.pitch + dy * 0.3))

    def zoom(self, steps):
        self.distance = max(self.radius * .02, min(self.radius * 100, self.distance * math.exp(-max(-100,min(100,steps)) * .12)))

    def basis(self):
        yaw, pitch = np.radians([self.yaw, self.pitch])
        offset = np.array([math.sin(yaw)*math.cos(pitch), math.sin(pitch), math.cos(yaw)*math.cos(pitch)])
        right = np.array([math.cos(yaw), 0., -math.sin(yaw)])
        return offset, right

    def move(self, horizontal, forward, vertical, dt):
        offset, right = self.basis()
        self.target += (right*horizontal-offset*forward+np.array([0,vertical,0])) * self.radius * min(dt,.1)

    def matrix(self):
        offset, right = self.basis()
        up = np.cross(offset, right)
        eye = self.target + offset*self.distance
        result = np.eye(4)
        result[:3,:3] = [right,up,offset]
        result[:3,3] = -result[:3,:3] @ eye
        return result


def wheel_steps(event):
    # SDL 2.0.18+ provides fractional scroll; SDL2-compat may leave integer y zero.
    precise = struct.unpack_from('<f', event, 32)[0]
    steps = precise or struct.unpack_from('<i', event, 20)[0]
    return -steps if struct.unpack_from('<I', event, 24)[0] == 1 else steps


def sdl_api():
    lib = C.CDLL(ctypes.util.find_library('SDL2-2.0') or 'libSDL2-2.0.so.0')
    signatures = {
        'SDL_Init': ([C.c_uint], C.c_int), 'SDL_Quit': ([], None),
        'SDL_GetError': ([], C.c_char_p),
        'SDL_GL_SetAttribute': ([C.c_int,C.c_int],C.c_int),
        'SDL_CreateWindow': ([C.c_char_p,C.c_int,C.c_int,C.c_int,C.c_int,C.c_uint],C.c_void_p),
        'SDL_DestroyWindow': ([C.c_void_p],None),
        'SDL_GL_CreateContext': ([C.c_void_p],C.c_void_p),
        'SDL_GL_DeleteContext': ([C.c_void_p],None),
        'SDL_GL_SetSwapInterval': ([C.c_int],C.c_int),
        'SDL_GL_SwapWindow': ([C.c_void_p],None),
        'SDL_GL_GetDrawableSize': ([C.c_void_p,C.POINTER(C.c_int),C.POINTER(C.c_int)],None),
        'SDL_PollEvent': ([C.c_void_p],C.c_int),
        'SDL_PushEvent': ([C.c_void_p],C.c_int),
        'SDL_GetKeyboardState': ([C.POINTER(C.c_int)],C.POINTER(C.c_uint8)),
    }
    for name,(args,result) in signatures.items():
        func = getattr(lib,name);func.argtypes=args;func.restype=result
    return lib


def run(args):
    model, vertices, triangles, images, missing = load_set(args.model, args.texture_frame, args.native_library)
    clock = Playback(args.animation_fps, args.texture_frame)
    animated = {}
    for record in model['external_textures']:
        if 'error' not in record:
            material = record['material']
            sequence = Stm((args.model.parent / record['file']).read_bytes())
            animated[material] = {'sequence': sequence, 'frame': clock.frame(sequence.count),
                                  'updates': 0, 'pixels': images[material]}
    camera = Camera(vertices,args.up)
    sdl=sdl_api();window=context=None
    if sdl.SDL_Init(0x20):
        raise RuntimeError(sdl.SDL_GetError().decode())
    try:
        sdl.SDL_GL_SetAttribute(17,2);sdl.SDL_GL_SetAttribute(18,1)
        sdl.SDL_GL_SetAttribute(5,1);sdl.SDL_GL_SetAttribute(6,24)
        title=b'Messiah research | drag: orbit | wheel: zoom | WASD/QE: pan | Space: pause | arrows: frame | Esc: quit'
        window=sdl.SDL_CreateWindow(title,0x2fff0000,0x2fff0000,1100,800,0x2|0x20)
        if not window:raise RuntimeError(sdl.SDL_GetError().decode())
        context=sdl.SDL_GL_CreateContext(window)
        if not context:raise RuntimeError(sdl.SDL_GetError().decode())
        from OpenGL import GL as gl
        sdl.SDL_GL_SetSwapInterval(1)
        gl.glEnable(gl.GL_DEPTH_TEST);gl.glEnable(gl.GL_TEXTURE_2D)
        gl.glPixelStorei(gl.GL_UNPACK_ALIGNMENT,1)
        gl.glClearColor(.07,.09,.12,1)
        texture_ids = np.atleast_1d(gl.glGenTextures(len(images)))
        for tid,pixels in zip(texture_ids,images):
            gl.glBindTexture(gl.GL_TEXTURE_2D,int(tid))
            gl.glTexParameteri(gl.GL_TEXTURE_2D,gl.GL_TEXTURE_MIN_FILTER,gl.GL_NEAREST)
            gl.glTexParameteri(gl.GL_TEXTURE_2D,gl.GL_TEXTURE_MAG_FILTER,gl.GL_NEAREST)
            gl.glTexParameteri(gl.GL_TEXTURE_2D,gl.GL_TEXTURE_WRAP_S,gl.GL_REPEAT)
            gl.glTexParameteri(gl.GL_TEXTURE_2D,gl.GL_TEXTURE_WRAP_T,gl.GL_REPEAT)
            gl.glTexImage2D(gl.GL_TEXTURE_2D,0,gl.GL_RGB,pixels.shape[1],pixels.shape[0],0,gl.GL_RGB,gl.GL_UNSIGNED_BYTE,pixels)
        display_list=gl.glGenLists(1)
        gl.glNewList(display_list,gl.GL_COMPILE)
        for material in range(len(images)):
            gl.glBindTexture(gl.GL_TEXTURE_2D,int(texture_ids[material]))
            gl.glBegin(gl.GL_TRIANGLES)
            for indices,uv,mat in triangles:
                if mat!=material:continue
                for index,coord in zip(indices,uv):
                    gl.glTexCoord2f(*coord);gl.glVertex3dv(camera.points[index])
            gl.glEnd()
        gl.glEndList()
        renderer=gl.glGetString(gl.GL_RENDERER).decode()
        event=C.create_string_buffer(64);frames=0;running=True;last=time.monotonic();start=last
        input_counts={'orbit':0,'zoom':0}
        if args.smoke_input:
            motion=C.create_string_buffer(64)
            struct.pack_into('<I',motion,0,0x400);struct.pack_into('<I',motion,16,1)
            struct.pack_into('<ii',motion,28,20,-10)
            wheel=C.create_string_buffer(64)
            struct.pack_into('<I',wheel,0,0x403);struct.pack_into('<i',wheel,20,2)
            struct.pack_into('<f',wheel,32,2.)
            if sdl.SDL_PushEvent(motion)!=1 or sdl.SDL_PushEvent(wheel)!=1:
                raise RuntimeError('SDL rejected smoke input events')
        while running:
            now=time.monotonic();dt=now-last;last=now
            while sdl.SDL_PollEvent(event):
                kind=struct.unpack_from('<I',event.raw)[0]
                if kind==0x100:running=False
                elif kind==0x300 and event.raw[13]==0:
                    key=struct.unpack_from('<i',event.raw,16)[0]
                    if key==44:clock.paused=not clock.paused
                    elif key==79:clock.step(1)
                    elif key==80:clock.step(-1)
                elif kind==0x400 and struct.unpack_from('<I',event.raw,16)[0]&1:
                    camera.orbit(*struct.unpack_from('<ii',event.raw,28));input_counts['orbit']+=1
                elif kind==0x403:
                    camera.zoom(wheel_steps(event.raw));input_counts['zoom']+=1
            keys=sdl.SDL_GetKeyboardState(None)
            if keys[41]:running=False
            if keys[74]:camera.reset()
            camera.move(int(keys[7])-int(keys[4]),int(keys[26])-int(keys[22]),int(keys[8])-int(keys[20]),dt)
            if args.orbit_step:camera.orbit(args.orbit_step,0)
            clock.advance(args.test_step if args.test_step is not None else dt)
            for material, state in animated.items():
                sequence = state['sequence']
                frame = clock.frame(sequence.count)
                if frame == state['frame']:
                    continue
                indices = np.frombuffer(sequence.frame(frame), dtype=np.uint8).reshape(sequence.height, sequence.width)
                palette = np.frombuffer(sequence.palette, dtype=np.uint8).reshape(256, 3)
                pixels = palette[indices]
                gl.glBindTexture(gl.GL_TEXTURE_2D, int(texture_ids[material]))
                gl.glTexSubImage2D(gl.GL_TEXTURE_2D, 0, 0, 0, sequence.width, sequence.height, gl.GL_RGB, gl.GL_UNSIGNED_BYTE, pixels)
                state.update(frame=frame, pixels=pixels, updates=state['updates']+1)
            w,h=C.c_int(),C.c_int();sdl.SDL_GL_GetDrawableSize(window,C.byref(w),C.byref(h))
            width,height=max(w.value,1),max(h.value,1)
            gl.glViewport(0,0,width,height)
            gl.glClear(gl.GL_COLOR_BUFFER_BIT|gl.GL_DEPTH_BUFFER_BIT)
            gl.glMatrixMode(gl.GL_PROJECTION);gl.glLoadIdentity()
            near=camera.radius*.001;far=camera.radius*220
            top=near*math.tan(math.radians(50)/2);right=top*width/height
            gl.glFrustum(-right,right,-top,top,near,far)
            gl.glMatrixMode(gl.GL_MODELVIEW);gl.glLoadMatrixd(camera.matrix().T.copy())
            gl.glCallList(display_list)
            frames+=1
            if args.frames and frames>=args.frames:
                if args.screenshot:
                    gl.glPixelStorei(gl.GL_PACK_ALIGNMENT,1)
                    pixels=gl.glReadPixels(0,0,width,height,gl.GL_RGB,gl.GL_UNSIGNED_BYTE)
                    with args.screenshot.open('xb') as out:
                        Image.frombytes('RGB',(width,height),pixels).transpose(Image.Transpose.FLIP_TOP_BOTTOM).save(out,format='PNG')
                running=False
            sdl.SDL_GL_SwapWindow(window)
            time.sleep(.001)
        if args.smoke_input:
            if (input_counts != {'orbit':1,'zoom':1}
                    or not math.isclose(camera.distance/camera.radius, 2.8*math.exp(-.24))
                    or not math.isclose(camera.yaw, (41 + frames * args.orbit_step * .3) % 360)
                    or not math.isclose(camera.pitch, 17)):
                raise RuntimeError(f'smoke orbit/zoom failed: {input_counts}, ratio={camera.distance/camera.radius}, yaw={camera.yaw}, pitch={camera.pitch}')
        if args.verify_textures:
            gl.glPixelStorei(gl.GL_PACK_ALIGNMENT, 1)
            for material, state in animated.items():
                gl.glBindTexture(gl.GL_TEXTURE_2D, int(texture_ids[material]))
                actual = gl.glGetTexImage(gl.GL_TEXTURE_2D, 0, gl.GL_RGB, gl.GL_UNSIGNED_BYTE)
                if bytes(actual) != state['pixels'].tobytes():
                    raise RuntimeError(f'texture readback mismatch: material {material}')
        gl.glFinish()
        error=gl.glGetError()
        if error:raise RuntimeError(f'OpenGL error {error}')
        report={'model':args.model.name,'objects':len(model['meshes']),'triangles':len(triangles),
                'geometry_reader':'native C' if args.native_library else 'Python reference',
                'animation_fps':args.animation_fps, 'animation_rate_status':'User-selected diagnostic rate; original timing unverified',
                'texture_playback':{str(m):{'frame':v['frame'],'uploads':v['updates']} for m,v in animated.items()},
                'texture_readback_verified':args.verify_textures,
                'frames':frames,'seconds':time.monotonic()-start,'renderer':renderer,
                'external_textures':model['external_textures'], 'placeholder_materials':missing,'up_axis':args.up,'final_yaw':camera.yaw,'input_events':input_counts,
                'final_pitch':camera.pitch,'distance_ratio':camera.distance/camera.radius,
                'evidence':'Host OpenGL only; original visual fidelity and PS4 not verified.'}
        if args.report:
            with args.report.open('x') as out:json.dump(report,out,indent=2)
        print(json.dumps(report,indent=2))
    finally:
        if context:sdl.SDL_GL_DeleteContext(context)
        if window:sdl.SDL_DestroyWindow(window)
        sdl.SDL_Quit()


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('model',type=Path)
    parser.add_argument('--native-library',type=Path,help='Host shared library for native 3DX parsing and world transforms')
    parser.add_argument('--animation-fps',type=float,default=0,help='Explicit diagnostic texture rate; 0 keeps static frames')
    parser.add_argument('--test-step',type=float,help='Deterministic seconds per rendered frame, bounded tests only')
    parser.add_argument('--verify-textures',action='store_true',help='Read back final GL textures and compare decoded bytes')
    parser.add_argument('--texture-frame',type=int,default=0,help='Starting STM frame index, wrapped per sequence')
    parser.add_argument('--up',choices=['y','z'],default='y')
    parser.add_argument('--frames',type=int,default=0)
    parser.add_argument('--orbit-step',type=float,default=0,help='Deterministic orbit increment per frame for smoke tests')
    parser.add_argument('--screenshot',type=Path)
    parser.add_argument('--report',type=Path)
    parser.add_argument('--smoke-input',action='store_true',help='Inject orbit/zoom events through SDL for a bounded test')
    args=parser.parse_args()
    if args.frames<0 or ((args.screenshot or args.smoke_input) and not args.frames):parser.error('screenshot and smoke input require positive --frames')
    if (args.test_step is not None or args.verify_textures) and not args.frames:parser.error('test options require positive --frames')
    if args.test_step is not None and (not math.isfinite(args.test_step) or args.test_step < 0):parser.error('invalid test step')
    run(args)
