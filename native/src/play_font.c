#include "play_font.h"
#include <stdlib.h>
#include <string.h>

/* Original glyph selector 48dd00, indexed by the byte in the language bank. */
static const uint8_t glyph_index[256]={
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,48,0,59,60,43,44,58,41,42,52,40,0,39,37,45,
    27,28,29,30,31,32,33,34,35,36,46,57,55,47,56,50,
    38,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,
    16,17,18,19,20,21,22,23,24,25,26,53,51,54,0,49,
    0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,
    16,17,18,19,20,21,22,23,24,25,26,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,85,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,84,
    61,62,63,0,64,0,0,65,66,67,68,69,70,71,72,73,
    0,74,75,76,77,0,78,0,0,79,80,81,82,0,0,86,
    61,62,63,0,64,0,0,65,66,67,68,69,70,71,72,73,
    0,74,75,76,77,0,78,0,0,79,80,81,82,0,0,83,
};
static unsigned le16(const uint8_t *data) {return data[0]|(unsigned)data[1]<<8;}
void play_font_destroy(PlayFont *font) {
    if (font) {free(font->rgba);*font=(PlayFont){0};}
}
int play_font_open(const uint8_t *data,size_t size,PlayFont *out) {
    if (!data || !out || size<516 || le16(data)!=256) return -1;
    PlayFont font={0};
    font.count=le16(data+2);
    if (!font.count || font.count>256 || size-516<font.count*8) return -1;
    size_t offset=516+font.count*8;
    unsigned x=1,y=1,row_height=0;
    for (size_t i=0;i<font.count;++i) {
        const uint8_t *header=data+516+i*8;
        unsigned w=le16(header+4),h=le16(header+6);
        if (!w || !h || w>254 || h>254 || (size_t)w*h>size-offset) return -1;
        if (x+w>=PLAY_FONT_ATLAS) {x=1;y+=row_height+2;row_height=0;}
        if (y+h>=PLAY_FONT_ATLAS) return -1;
        font.glyphs[i]=(PlayFontGlyph){x,y,w,h};
        if (h>row_height) row_height=h;
        x+=w+2;offset+=(size_t)w*h;
    }
    if (offset!=size) return -1;
    font.rgba=calloc(PLAY_FONT_ATLAS*PLAY_FONT_ATLAS,4);
    if (!font.rgba) return -1;
    offset=516+font.count*8;
    for (size_t i=0;i<font.count;++i) {
        PlayFontGlyph g=font.glyphs[i];
        for (unsigned row=0;row<g.h;++row) for (unsigned col=0;col<g.w;++col) {
            unsigned index=data[offset++];
            if (!index) continue;
            unsigned color=le16(data+4+2*index);
            uint8_t *pixel=font.rgba+4*((g.y+row)*PLAY_FONT_ATLAS+g.x+col);
            for (unsigned channel=0;channel<3;++channel) {
                unsigned component=(color>>(10-5*channel))&31;
                pixel[channel]=(component<<3)|(component>>2);
            }
            pixel[3]=255;
        }
    }
    memset(font.rgba+4*(PLAY_FONT_ATLAS*PLAY_FONT_ATLAS-1),255,4);
    *out=font;
    return 0;
}
static const unsigned char *color_tag(const unsigned char *p,uint8_t rgb[3]) {
    uint8_t next[3];
    if (*p++!='[') return NULL;
    for (unsigned i=0;i<3;++i) {
        unsigned n=0;
        if (*p<'0' || *p>'9') return NULL;
        do {n=n*10+(*p++-'0');if (n>255) return NULL;} while (*p>='0' && *p<='9');
        if (*p++!=(i==2?']':':')) return NULL;
        next[i]=(uint8_t)n;
    }
    memcpy(rgb,next,3);return p;
}
static float font_run(const PlayFont *font,const char *text,float x,float y,
    int use_colors,PlayTextEmit emit,void *context) {
    float start=x;
    uint8_t rgb[3]={255,255,255};
    for (const unsigned char *p=(const unsigned char *)text;*p;) {
        if (use_colors && *p=='[') {
            const unsigned char *end=color_tag(p,rgb);
            if (end) {p=end;continue;}
        }
        unsigned index=glyph_index[*p++];
        if (index>=font->count) index=0;
        PlayFontGlyph g=font->glyphs[index];
        if (index && emit) {
            PlayTextQuad q={x,y,g.w,g.h,(float)g.x/PLAY_FONT_ATLAS,(float)g.y/PLAY_FONT_ATLAS,
                            (float)g.w/PLAY_FONT_ATLAS,(float)g.h/PLAY_FONT_ATLAS,{rgb[0],rgb[1],rgb[2]}};
            emit(context,&q);
        }
        x+=g.w;
    }
    return x-start;
}
float play_font_tutorial_line(const PlayFont *font,const char *text,float x,float y,PlayTextEmit emit,void *context) {
    return font_run(font,text,x,y,1,emit,context);
}
void play_font_line(const PlayFont *font,const char *text,int32_t row,PlayTextEmit emit,void *context) {
    if (!font || !font->count || !text || !emit) return;
    /* 463b50 centers an eight-unit cell string. 49082a advances by glyph width. */
    float x=320.0f-4.0f*strlen(text),y=(float)row-4;
    font_run(font,text,x,y,0,emit,context);
}
