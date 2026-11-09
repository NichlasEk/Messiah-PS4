#ifndef MESSIAH_MODEL_H
#define MESSIAH_MODEL_H
#include <stdint.h>
typedef struct { float ambient[3]; } MessiahModelState;
/* Original ModelAmbient property update (not a renderer). No clamping. */
int messiah_model_ambient(MessiahModelState *model,int32_t red,int32_t green,int32_t blue);
#endif
