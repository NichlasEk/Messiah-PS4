#include "messiah_keyboard.h"
#include <string.h>
int messiah_keyboard_prepare(MessiahKeyboard *k,const uint8_t mode[256],int32_t suppressed) {
    if (!k || !mode) return -1;
    MessiahKeyboard next={0};memcpy(next.mode,mode,256);
    next.suppressed=suppressed;next.ready=1;*k=next;return 0;
}
int messiah_keyboard_step(MessiahKeyboard *k,const uint8_t raw[256]) {
    if (!k || !raw || !k->ready) return -1;
    MessiahKeyboard next=*k;
    for (unsigned i=0;i<256;++i) {
        if (raw[i]&0x80) {
            if (next.suppressed>=0 && next.suppressed==(int32_t)i) next.active[i]=0;
            else if (!next.mode[i]) next.active[i]=1;
            else if (!next.held[i]) next.held[i]=next.active[i]=1;
            else next.active[i]=0;
        } else {
            if (next.suppressed>=0 && next.suppressed==(int32_t)i) next.suppressed=-1;
            next.held[i]=next.active[i]=0;
        }
    }
    *k=next;return 0;
}
int messiah_keyboard_query(const MessiahKeyboard *k,int32_t index,int32_t *value) {
    if (!k || !k->ready || !value || index<0 || index>=256) return -1;
    *value=k->active[index]?index:0;return 0;
}
