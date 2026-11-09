#include "messiah_dcr.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>
static uint16_t u16(const uint8_t *p) {return (uint16_t)(p[0]|(uint16_t)p[1]<<8);}
static uint32_t u32(const uint8_t *p) {return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static float real(const uint8_t *p) {uint32_t bits=u32(p);float value;memcpy(&value,&bits,4);return value;}
static void put(uint8_t *p,float value) {
    uint32_t bits;memcpy(&bits,&value,4);
    for (unsigned i=0;i<4;++i) p[i]=(uint8_t)(bits>>(i*8));
}
static int overlap(const void *a,size_t an,const void *b,size_t bn) {
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    return an && bn && (x>=y?x-y<bn:y-x<an);
}
int messiah_dcr_open(const void *data,size_t size,MessiahDcr *out) {
    const uint8_t *p=data;
    if (!p || !out || size<40 || (size_t)p[0]>(size-40)/4) return -1;
    size_t offset=u32(p+32);uint16_t count=u16(p+28);
    if (offset>size || count>(size-offset)/140 || (count && offset<40+(size_t)p[0]*4)) return -1;
    *out=(MessiahDcr){p,size,offset,count};return 0;
}
static int node_prepare(const uint8_t *source,float scale,MessiahDcrNode *out) {
    MessiahDcrNode next;memcpy(next.record,source,140);
    for (unsigned offset=0;offset<=108;offset+=4) {
        if (offset==12) continue;
        float value=real(source+offset);
        if (!isfinite(value)) return -1;
        value=(float)((long double)value*scale);
        if (!isfinite(value)) return -1;
        put(next.record+offset,value);
    }
    float square=real(source+136);
    if (!isfinite(square) || square<0) return -1;
    float radius=(float)(sqrtl((long double)square)*scale);
    if (!isfinite(radius)) return -1;
    put(next.record+136,radius);
    *out=next;return 0;
}
int messiah_dcr_prepare(const MessiahDcr *view,float scale,MessiahDcrNode *nodes,
    size_t capacity,float *header_value) {
    MessiahDcr checked;
    if (!view || !header_value || !isfinite(scale) ||
        messiah_dcr_open(view->data,view->size,&checked) ||
        checked.node_offset!=view->node_offset || checked.node_count!=view->node_count) return -1;
    if (capacity<view->node_count) return -2;
    size_t bytes=(size_t)view->node_count*sizeof(*nodes);
    if ((bytes && !nodes) || overlap(nodes,bytes,view->data,view->size) ||
        overlap(header_value,sizeof(*header_value),view->data,view->size) ||
        overlap(nodes,bytes,header_value,sizeof(*header_value)) ||
        overlap(nodes,bytes,view,sizeof(*view)) ||
        overlap(header_value,sizeof(*header_value),view,sizeof(*view))) return -1;
    float value=real(view->data+8);
    if (!isfinite(value)) return -1;
    value=(float)(10.0L*scale*value);
    if (!isfinite(value)) return -1;
    MessiahDcrNode staged;
    for (size_t i=0;i<view->node_count;++i)
        if (node_prepare(view->data+view->node_offset+i*140,scale,&staged)) return -1;
    for (size_t i=0;i<view->node_count;++i) {
        /* Inputs have been validated and cannot alias output. */
        node_prepare(view->data+view->node_offset+i*140,scale,&staged);
        nodes[i]=staged;
    }
    *header_value=value;return 0;
}

static int span(const MessiahDcr *v,size_t offset,size_t count,size_t stride) {
    return offset<=v->size && count<=(v->size-offset)/stride;
}
static int valid_view(const MessiahDcr *view) {
    MessiahDcr checked;
    return view && !messiah_dcr_open(view->data,view->size,&checked) &&
        checked.node_count==view->node_count && checked.node_offset==view->node_offset;
}
static int part_header(const MessiahDcr *v,size_t i,int *swapped,size_t *offset) {
    size_t at=u32(v->data+40+i*4);
    if (!span(v,at,1,36) || !span(v,at+36,v->data[at],4)) return -1;
    if (v->data[at+1]>=3 && (!u16(v->data+at+2) || v->data[0]==1)) *swapped=1;
    *offset=at;return 0;
}
static int group_span(const MessiahDcr *v,size_t part,size_t at,size_t group,int swapped,
    MessiahDcrGroup *out) {
    if (group>=v->data[at]) return -1;
    size_t sub=u32(v->data+at+36+group*4);
    if (!span(v,sub,1,8)) return -1;
    size_t count=swapped?(size_t)v->data[sub]*256+v->data[at+1]:
        (size_t)v->data[at+1]*256+v->data[sub];
    size_t records=u32(v->data+sub+4);
    if (!span(v,records,count,10)) return -1;
    *out=(MessiahDcrGroup){part,group,at,sub,records,count,u16(v->data+at+2),(uint8_t)swapped};return 0;
}
int messiah_dcr_group(const MessiahDcr *view,size_t part,size_t group,
    size_t budget,MessiahDcrGroup *out) {
    if (!out || !valid_view(view) || part>=view->data[0] ||
        overlap(out,sizeof(*out),view->data,view->size) ||
        overlap(out,sizeof(*out),view,sizeof(*view))) return -1;
    int swapped=0;size_t at=0;
    for (size_t i=0;i<=part;++i) {
        if (!budget--) return -2;
        if (part_header(view,i,&swapped,&at)) return -1;
    }
    return group_span(view,part,at,group,swapped,out);
}
int messiah_dcr_geometry(const MessiahDcr *view,size_t budget,MessiahDcrGeometry *out) {
    if (!out || !valid_view(view) ||
        overlap(out,sizeof(*out),view->data,view->size) ||
        overlap(out,sizeof(*out),view,sizeof(*view))) return -1;
    MessiahDcrGeometry next={0};next.vertex_offset=u32(view->data+36);
    int swapped=0;size_t maximum=0;
    for (size_t i=0;i<view->data[0];++i) {
        if (!budget--) return -2;
        size_t at;
        if (part_header(view,i,&swapped,&at)) return -1;
        size_t shared=u32(view->data+at+28);
        if (shared && (!span(view,shared,1,8) || !span(view,shared+8,u16(view->data+shared+2),8))) return -1;
        for (size_t j=0;j<view->data[at];++j) {
            if (!budget--) return -2;
            MessiahDcrGroup group;
            if (group_span(view,i,at,j,swapped,&group)) return -1;
            ++next.group_count;
            if (group.record_count>SIZE_MAX-next.record_count) return -1;
            next.record_count+=group.record_count;
            if (!view->node_count) continue;
            for (size_t k=0;k<group.record_count;++k) {
                if (!budget--) return -2;
                const uint8_t *record=view->data+group.records_offset+k*10;
                for (unsigned c=0;c<3;++c) {
                    unsigned index=u16(record+c*2);
                    /* Original signed comparisons ignore all negative indices. */
                    if (index<32768 && index>maximum) maximum=index;
                }
            }
        }
    }
    next.vertex_count=view->node_count?maximum+1:0;
    if (!span(view,next.vertex_offset,next.vertex_count,16)) return -1;
    *out=next;return 0;
}

static void put16(uint8_t *p,uint16_t value) {
    p[0]=(uint8_t)value;p[1]=(uint8_t)(value>>8);
}
static void reverse_records(uint8_t *p,size_t count) {
    for (size_t i=0;i<count/2;++i) {
        uint8_t tmp[8];memcpy(tmp,p+i*8,8);
        memcpy(p+i*8,p+(count-1-i)*8,8);memcpy(p+(count-1-i)*8,tmp,8);
    }
}
static int geometry_transform(MessiahDcr *v,size_t budget) {
    uint8_t *p=(uint8_t *)v->data;
    int swapped=0;
    size_t vertex=u32(p+36);
    if (!span(v,vertex,0,16)) return -1;
    for (size_t i=0;i<p[0];++i) {
        if (!budget--) return -2;
        if (!span(v,40+i*4,1,4)) return -1;
        size_t at=u32(p+40+i*4);
        if (!span(v,at,1,36) || !span(v,at+36,p[at],4)) return -1;
        size_t shared=u32(p+at+28);
        if (shared) {
            if (!span(v,shared,1,8)) return -1;
            size_t count=u16(p+shared+2);
            if (!span(v,shared+8,count,8)) return -1;
            if (!count) memset(p+at+28,0,4);
            else {
                /* Original stores pointer to inline records; retain file offset. */
                if (shared>UINT32_MAX-8) return -1;
                uint32_t records=(uint32_t)(shared+8);
                for (unsigned b=0;b<4;++b) p[shared+4+b]=(uint8_t)(records>>(8*b));
                if (u16(p+at+20)&0x80) {
                    size_t index=0;
                    for (;index<count;++index) {
                        if (!budget--) return -2;
                        const uint8_t *r=p+shared+8+index*8;
                        if (!r[6] && u16(r)==i) break;
                    }
                    if (index<count) {
                        if (count>budget) return -2;
                        budget-=count;
                        uint8_t *r=p+shared+8;
                        reverse_records(r,index);reverse_records(r+index*8,count-index);
                        reverse_records(r,count);
                        put16(p+at+20,(uint16_t)(u16(p+at+20)|(u16(r+2)?0x200:0x100)));
                    }
                }
            }
        }
        unsigned high=p[at+1];
        if (high>=3 && (!u16(p+at+2) || p[0]==1)) swapped=1;
        for (size_t j=0;j<p[at];++j) {
            if (!budget--) return -2;
            if (!span(v,at+36+j*4,1,4)) return -1;
            size_t sub=u32(p+at+36+j*4);
            if (!span(v,sub,1,8)) return -1;
            if (swapped) {p[at+1]=p[sub];p[sub]=(uint8_t)high;}
            size_t count=(size_t)p[at+1]*256+p[sub],records=u32(p+sub+4);
            if (!span(v,records,count,10)) return -1;
            if (!v->node_count) continue;
            for (size_t k=0;k<count;++k) {
                if (!budget--) return -2;
                const uint8_t *r=p+records+k*10;
                for (unsigned c=0;c<3;++c) {
                    unsigned index=u16(r+c*2);
                    if (index<32768 && !span(v,vertex,(size_t)index+1,16)) return -1;
                }
                unsigned index=u16(r);
                if (u16(p+at+2) && index!=65535) {
                    if (index>=32768) return -1;
                    for (unsigned c=10;c<=14;c+=2) {
                        uint8_t *value=p+vertex+index*16+c;
                        put16(value,(uint16_t)(0u-u16(value)));
                    }
                }
            }
        }
        if (u16(p+at+2) && u32(p+at+24)>v->size) return -1;
    }
    return 0;
}
int messiah_dcr_geometry_prepare(const MessiahDcr *view,size_t budget,
    void *destination,size_t capacity) {
    if (!destination || !valid_view(view) ||
        overlap(destination,view->size,view->data,view->size) ||
        overlap(destination,view->size,view,sizeof(*view))) return -1;
    if (capacity<view->size) return -2;
    uint8_t *staged=malloc(view->size);
    if (!staged) return -3;
    memcpy(staged,view->data,view->size);
    MessiahDcr owned=*view;owned.data=staged;
    int result=geometry_transform(&owned,budget);
    if (!result) memcpy(destination,staged,view->size);
    free(staged);return result;
}

static int signed16(const uint8_t *p) {
    unsigned value=u16(p);return value<32768?(int)value:(int)value-65536;
}
static int expand_vertex(const uint8_t *p,float scale,MessiahDcrVertex *out) {
    MessiahDcrVertex next;
    for (unsigned i=0;i<3;++i) {
        next.position[i]=(float)((long double)signed16(p+i*2)*scale);
        if (!isfinite(next.position[i])) return -1;
        next.normal[i]=(float)((long double)signed16(p+10+i*2)*0x1.0002p-15f);
    }
    next.weight=(float)((long double)u16(p+8)*0x1p-14f);
    next.node=signed16(p+6);*out=next;return 0;
}
int messiah_dcr_vertices(const void *prepared,size_t size,size_t offset,size_t count,
    float scale,MessiahDcrVertex *vertices,size_t capacity) {
    if (!prepared || !isfinite(scale) || offset>size || count>(size-offset)/16 ||
        count>SIZE_MAX/sizeof(*vertices) || (count && !vertices) ||
        overlap(vertices,count*sizeof(*vertices),prepared,size)) return -1;
    if (capacity<count) return -2;
    const uint8_t *p=(const uint8_t *)prepared+offset;
    MessiahDcrVertex next;
    for (size_t i=0;i<count;++i) if (expand_vertex(p+i*16,scale,&next)) return -1;
    for (size_t i=0;i<count;++i) {expand_vertex(p+i*16,scale,&next);vertices[i]=next;}
    return 0;
}

int messiah_dcr_material_cache(const void *data,size_t size,size_t part_count,
    unsigned depth,MessiahDcrMaterialPart *parts,size_t part_capacity,
    MessiahDcrMaterialTexture *textures,size_t texture_capacity) {
    const uint8_t *p=data;
    if (!p || size<2 || part_count>255 || (depth!=8 && depth!=16)) return -1;
    size_t count=u16(p),table=2+part_count*14;
    if (table>size || count>(size-table)/24) return -1;
    if (part_capacity<part_count || texture_capacity<count) return -2;
    size_t pb=part_count*sizeof(*parts),tb=count*sizeof(*textures);
    if ((pb && !parts) || (tb && !textures) || overlap(parts,pb,p,size) ||
        overlap(textures,tb,p,size) || overlap(parts,pb,textures,tb)) return -1;
    for (size_t i=0;i<part_count;++i) if (u16(p+2+i*14+8)>=count) return -1;
    size_t start=table+count*24;
    /* Validate first; descriptor sizes and offset arithmetic remain file-bounded. */
    for (size_t i=0,offset=start;i<count;++i) {
        size_t w=u16(p+table+i*24),h=u16(p+table+i*24+2);
        if (!w || !h) return -1;
        if (depth==8) {if (size-offset<768) return -1;offset+=768;}
        if (w*h>(size-offset)/(depth/8)) return -1;
        offset+=w*h*(depth/8);
        if (i+1==count && offset!=size) return -1;
    }
    if (!count && start!=size) return -1;
    for (size_t i=0;i<part_count;++i) {
        const uint8_t *r=p+2+i*14;
        parts[i]=(MessiahDcrMaterialPart){u16(r),u16(r+2),u16(r+4),u16(r+6),u16(r+8),u16(r+10),u16(r+12)};
    }
    for (size_t i=0,offset=start;i<count;++i) {
        uint16_t w=u16(p+table+i*24),h=u16(p+table+i*24+2);
        size_t palette=depth==8?offset:SIZE_MAX;
        if (depth==8) offset+=768;
        textures[i]=(MessiahDcrMaterialTexture){w,h,palette,offset};
        offset+=(size_t)w*h*(depth/8);
    }
    return (int)count;
}

int messiah_dcr_image_open(const void *data,size_t size,MessiahDcrImage *out) {
    const uint8_t *p=data;
    if (!p || !out || size<18 || overlap(out,sizeof(*out),data,size)) return -1;
    unsigned depth=p[16];
    if (depth!=8 && depth!=24) return -1;
    size_t offset=depth==8?786:18;
    uint16_t w=u16(p+12),h=u16(p+14);
    if (!w || !h || offset>size || (size_t)w*h>(size-offset)/(depth/8)) return -1;
    *out=(MessiahDcrImage){p,size,offset,(size_t)w*h*(depth/8),w,h,(uint8_t)depth};
    return 0;
}
int messiah_dcr_image_decode(const MessiahDcrImage *view,uint8_t *pixels,
    size_t capacity,uint16_t *palette,size_t palette_capacity) {
    MessiahDcrImage checked;
    if (!view || messiah_dcr_image_open(view->data,view->size,&checked) ||
        checked.width!=view->width || checked.height!=view->height ||
        checked.depth!=view->depth || checked.pixel_offset!=view->pixel_offset ||
        checked.pixel_bytes!=view->pixel_bytes || !pixels) return -1;
    size_t pb=view->depth==8?512:0;
    if (capacity<view->pixel_bytes || (pb && palette_capacity<256)) return -2;
    if ((pb && !palette) || overlap(pixels,view->pixel_bytes,view->data,view->size) ||
        overlap(palette,pb,view->data,view->size) || overlap(pixels,view->pixel_bytes,palette,pb) ||
        overlap(pixels,view->pixel_bytes,view,sizeof(*view)) || overlap(palette,pb,view,sizeof(*view))) return -1;
    if (pb) for (size_t i=0;i<256;++i) {
        const uint8_t *p=view->data+18+i*3;
        palette[i]=(uint16_t)((p[2]>>3)<<10 | (p[1]>>3)<<5 | (p[0]>>3));
    }
    size_t stride=(size_t)view->width*(view->depth/8);
    for (size_t y=0;y<view->height;++y) {
        const uint8_t *source=view->data+view->pixel_offset+(view->height-1-y)*stride;
        uint8_t *target=pixels+y*stride;
        if (view->depth==8) memcpy(target,source,stride);
        else for (size_t x=0;x<view->width;++x) {
            target[x*3]=source[x*3+2];target[x*3+1]=source[x*3+1];target[x*3+2]=source[x*3];
        }
    }
    return 0;
}

static uint32_t uv_integer(long double input) {
    double value=(double)input;uint64_t bits;memcpy(&bits,&value,8);
    uint32_t high=(uint32_t)(bits>>32),low=(uint32_t)bits,result=0;
    unsigned exponent=(high>>20)&0x7ff;
    if (exponent>0x3fe) {
        result=((high<<11)|(low>>21)|UINT32_C(0x80000000))>>((0x41e - exponent)&31);
        if (high&UINT32_C(0x80000000)) result=0-result;
    }
    return result;
}
static int uv_transform(MessiahDcr *v,const MessiahDcrMaterialPart *parts,
    unsigned flags,size_t budget) {
    uint8_t *p=(uint8_t *)v->data;
    size_t part_count=p[0];
    for (size_t i=0;i<part_count;++i) {
        if (!budget--) return -2;
        size_t at=u32(p+40+i*4);
        if (!span(v,at,1,36) || !span(v,at+36,p[at],4)) return -1;
        unsigned width=(flags&0x400)?256:parts[i].width;
        unsigned height=(flags&0x400)?256:parts[i].height;
        unsigned x=parts[i].x,y=parts[i].y;
        if (!width || !height) return -1;
        for (size_t j=0;j<p[at];++j) {
            if (!budget--) return -2;
            if (!span(v,at+36+j*4,1,4)) return -1;
            size_t sub=u32(p+at+36+j*4);
            if (!span(v,sub,1,8)) return -1;
            size_t count=(size_t)p[at+1]*256+p[sub],records=u32(p+sub+4);
            if (!span(v,records,count,10)) return -1;
            int explicit_v=u16(p+at+2)!=0;
            long double vscale=0;
            uint32_t row=0;
            if (explicit_v) {
                vscale=1.0L/(((long double)parts[i].source_height-1)/height+(long double)0.001);
                if (!isfinite(vscale)) return -1;
            } else {
                long double r=((long double)u16(p+sub+2)+1)*0x1p-14L*(height-1)+0.5L;
                if (j+1==p[at]) r=height-1;
                row=uv_integer(r+y);
            }
            for (size_t k=0;k<count;++k) {
                if (!budget--) return -2;
                uint8_t *r=p+records+k*10;
                r[6]=(uint8_t)uv_integer((long double)r[6]*0x1p-8L*width+x);
                r[7]=(uint8_t)(explicit_v?uv_integer((long double)r[7]*vscale+y):row);
            }
            put16(p+sub+2,(uint16_t)(width+x));
        }
        size_t shared=u32(p+at+28);
        if (shared) {
            if (!span(v,shared,1,8)) return -1;
            size_t count=u16(p+shared+2),records=u32(p+shared+4);
            if (!span(v,records,count,8)) return -1;
            p[shared+1]=(uint8_t)(width+x-1);
            for (size_t k=0;k<count;++k) {
                if (!budget--) return -2;
                uint8_t *r=p+records+k*8;
                r[6]=(uint8_t)uv_integer((long double)r[6]*(width*0x1p-8L)+x);
                r[7]=(uint8_t)uv_integer((long double)r[7]*(width*0x1p-8L)+y);
            }
        }
    }
    return 0;
}
int messiah_dcr_uv_prepare(const void *prepared,size_t size,
    const MessiahDcrMaterialPart *parts,size_t part_count,unsigned flags,size_t budget,
    void *destination,size_t capacity) {
    MessiahDcr view;
    if (!destination || messiah_dcr_open(prepared,size,&view) ||
        part_count!=view.data[0] || (part_count && !parts) ||
        overlap(destination,size,prepared,size) ||
        overlap(destination,size,parts,part_count*sizeof(*parts))) return -1;
    if (capacity<size) return -2;
    uint8_t *staged=malloc(size);if (!staged) return -3;
    memcpy(staged,prepared,size);view.data=staged;
    int result=uv_transform(&view,parts,flags,budget);
    if (!result) memcpy(destination,staged,size);
    free(staged);return result;
}

int messiah_dcr_palette_argb(const void *data,size_t size,unsigned depth,
    uint32_t *out,size_t capacity) {
    size_t bytes=depth==24?768:512;
    if (!data || !out || (depth!=24 && depth!=16) || size<bytes ||
        overlap(data,bytes,out,256*sizeof *out)) return -1;
    if (capacity<256) return -2;
    const uint8_t *p=data;
    for (size_t i=0;i<256;++i) {
        uint32_t r,g,b;
        if (depth==24) {r=p[i*3];g=p[i*3+1];b=p[i*3+2];}
        else {uint16_t x=u16(p+i*2);r=(x&0x7c00)>>7;g=(x&0x3e0)>>2;b=(x&31)<<3;}
        out[i]=0xff000000u|(r<<16)|(g<<8)|b;
    }
    return 0;
}
uint16_t messiah_dcr_argb_rgb555(uint32_t argb) {
    return (uint16_t)(((argb>>19)&31)<<10 | ((argb>>11)&31)<<5 | ((argb>>3)&31));
}
