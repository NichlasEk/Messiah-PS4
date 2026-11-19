#ifndef MESSIAH_PLAY_FONT_H
#define MESSIAH_PLAY_FONT_H
#include <stdint.h>
#include <stddef.h>
enum { PLAY_FONT_ATLAS=256 };
typedef struct {uint16_t x,y,w,h;} PlayFontGlyph;
typedef struct {
    PlayFontGlyph glyphs[256];
    size_t count;
    uint8_t *rgba;
} PlayFont;
typedef struct {float x,y,w,h,u,v,du,dv;uint8_t rgb[3];} PlayTextQuad;
typedef void (*PlayTextEmit)(void *context,const PlayTextQuad *quad);
/* Output is newly owned on success. Release with play_font_destroy. */
int play_font_open(const uint8_t *data,size_t size,PlayFont *out);
void play_font_destroy(PlayFont *font);
float play_font_tutorial_line(const PlayFont *,const char *,float x,float y,PlayTextEmit,void *);
void play_font_line(const PlayFont *,const char *text,int32_t row,PlayTextEmit,void *);
#endif
