"""Host bridge to the native 3DX library; keeps the Python viewer useful during migration."""
import ctypes as C
import struct
from pathlib import Path


class Mesh(C.Structure):
    _fields_=[('name',C.c_char*17),('position',C.c_float*3),('matrix',C.c_float*9),
              ('vertices',C.c_uint32),('triangles',C.c_uint32),('quads',C.c_uint32),
              ('vertex_offset',C.c_size_t),('triangle_offset',C.c_size_t),('quad_offset',C.c_size_t),('object_offset',C.c_size_t)]


class Texture(C.Structure):
    _fields_=[('name',C.c_char*21),('width',C.c_uint16),('height',C.c_uint16),('bits',C.c_uint16),
              ('palette',C.c_int32),('kind',C.c_uint8),('external',C.c_uint8),
              ('external_offset',C.c_size_t),('external_size',C.c_size_t),
              ('pixel_offset',C.c_size_t),('pixel_size',C.c_size_t),('properties',C.c_uint16)]


class View(C.Structure):
    _fields_=[('data',C.c_void_p),('size',C.c_size_t),('geometry_end',C.c_size_t),('palette_offset',C.c_size_t),
              ('mesh_count',C.c_uint32),('texture_count',C.c_uint32),('palette_count',C.c_uint32),
              ('meshes',C.POINTER(Mesh)),('textures',C.POINTER(Texture))]


class NativeAssets:
    def __init__(self, library):
        self.lib=C.CDLL(str(Path(library).resolve()))
        self.lib.messiah_3dx_open.argtypes=[C.POINTER(View),C.c_void_p,C.c_size_t,C.POINTER(Mesh),C.c_size_t,C.POINTER(Texture),C.c_size_t]
        self.lib.messiah_3dx_open.restype=C.c_int
        self.lib.messiah_3dx_vertex.argtypes=[C.POINTER(View),C.c_uint32,C.c_uint32,C.POINTER(C.c_float),C.POINTER(C.c_double)]
        self.lib.messiah_3dx_vertex.restype=C.c_int
        self.lib.messiah_3dx_polygon.argtypes=[C.POINTER(View),C.c_uint32,C.c_int,C.c_uint32,C.POINTER(C.c_uint16),C.POINTER(C.c_float),C.POINTER(C.c_int32)]
        self.lib.messiah_3dx_polygon.restype=C.c_int

    def read_set(self, data):
        if len(data)<128:raise ValueError('truncated native 3DX header')
        count=struct.unpack_from('<H',data,2)[0]
        texture_count=struct.unpack_from('<H',data,16)[0]
        meshes=(Mesh*count)();textures=(Texture*texture_count)()
        buffer=C.create_string_buffer(data);v=View()
        if self.lib.messiah_3dx_open(C.byref(v),buffer,len(data),meshes,count,textures,texture_count):
            raise ValueError('native 3DX reader rejected file')
        result=[]
        local=(C.c_float*3)();world=(C.c_double*3)()
        indices=(C.c_uint16*4)();uv=(C.c_float*8)();material=C.c_int32()
        for i,m in enumerate(meshes):
            row={'index':i,'name':m.name.decode('latin1'),'shared':False,
                 'position':tuple(m.position),'matrix':tuple(m.matrix),
                 'vertex_count':m.vertices,'triangle_count':m.triangles,'quad_count':m.quads,
                 'vertices':[],'native_world_vertices':[]}
            for j in range(m.vertices):
                if self.lib.messiah_3dx_vertex(C.byref(v),i,j,local,world):raise ValueError('native vertex failure')
                row['vertices'].append(tuple(local));row['native_world_vertices'].append(tuple(world))
            for quad,key,n in [(0,'triangles',m.triangles),(1,'quads',m.quads)]:
                row[key]=[];row[key+'_uv']=[];row[key+'_materials']=[]
                corners=4 if quad else 3
                for j in range(n):
                    if self.lib.messiah_3dx_polygon(C.byref(v),i,quad,j,indices,uv,C.byref(material)):
                        raise ValueError('native polygon failure')
                    row[key].append(tuple(indices[:corners]))
                    row[key+'_uv'].append([tuple(uv[k*2:k*2+2]) for k in range(corners)])
                    row[key+'_materials'].append(material.value)
            result.append(row)
        resources=[]
        for t in textures:
            row={name:getattr(t,name) for name in ['width','height','bits','palette','kind','properties']}
            row.update(name=t.name.decode('latin1'),external=bool(t.external),
                       external_data=data[t.external_offset:t.external_offset+t.external_size])
            if not t.external:row['pixels']=data[t.pixel_offset:t.pixel_offset+t.pixel_size]
            resources.append(row)
        palettes=[data[v.palette_offset+i*768:v.palette_offset+(i+1)*768] for i in range(v.palette_count)]
        return ({'meshes':result,'geometry_end':v.geometry_end,'unparsed_tail_bytes':len(data)-v.geometry_end},
                {'textures':resources,'palettes':palettes,'end':len(data)})
