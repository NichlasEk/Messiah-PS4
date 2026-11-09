#include "messiah_model.h"
#ifdef __FAST_MATH__
#error "ModelAmbient requires original floating-point comparisons"
#endif
static long double add1000(int32_t value) {
    uint32_t bits=(uint32_t)value+1000u;
    return bits<UINT32_C(0x80000000)?(long double)bits:(long double)bits-4294967296.0L;
}
int messiah_model_ambient(MessiahModelState *model,int32_t red,int32_t green,int32_t blue) {
    if (!model) return -1;
    const int32_t input[3]={red,green,blue};
    if (red>0) {
        const float factor=1.0f/255.0f;
        for (unsigned i=0;i<3;++i) model->ambient[i]=(float)((long double)input[i]*factor);
    } else {
        for (unsigned i=0;i<3;++i) if (0.3 >= (double)model->ambient[i]) return 0;
        const float factor=0.001f;
        for (unsigned i=0;i<3;++i)
            model->ambient[i]=(float)(((long double)model->ambient[i]*factor)*add1000(input[i]));
    }
    return 0;
}
