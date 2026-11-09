#ifndef MESSIAH_KEYBOARD_H
#define MESSIAH_KEYBOARD_H
#include <stdint.h>
/* Original256-byte mode/held/output tables at4fdfa4/4fe0a4/4fe1a4.
 * Nonzero mode emits a press edge; zero mode emits while held. */
typedef struct {
    uint8_t mode[256],held[256],active[256];
    int32_t suppressed;
    uint8_t ready;
} MessiahKeyboard;
int messiah_keyboard_prepare(MessiahKeyboard *keyboard,const uint8_t mode[256],int32_t suppressed);
/* One successful device snapshot, using original high-bit-down convention.
 * Device failures must not call this stage. No OS polling or key mapping here. */
int messiah_keyboard_step(MessiahKeyboard *keyboard,const uint8_t raw[256]);
/* VKey21: index if active, else0; read does not consume. Invalid indices fail. */
int messiah_keyboard_query(const MessiahKeyboard *keyboard,int32_t index,int32_t *value);
#endif
