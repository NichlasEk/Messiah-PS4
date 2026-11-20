#include "messiah_program.h"
#include "messiah_game.h"
#include <string.h>
#include <math.h>
#ifdef __FAST_MATH__
#error "Script conditions require IEEE unordered comparisons; disable fast-math"
#endif

static uint32_t read32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 |
           (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static float read_float(const uint8_t *p) {
    uint32_t bits = read32(p);
    float value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static int index_of(float value, size_t *index) {
    /* Original has no bounds checks. Reject unsafe indices explicitly. */
    if (!(value >= 0.0f) || (double)value > 2147483647.0) return -1;
    *index = (size_t)value;
    return 0;
}

int messiah_scalar_resolve(const MessiahScalarScope *scope, uint8_t flags,
                           uint8_t selector, float value, double *result) {
    if (!result || !(selector == 1 || selector == 2 || selector == 4 || selector == 8))
        return -1;
    uint8_t global_mask = (uint8_t)(selector << 4);
    if (!(flags & (selector | global_mask))) {
        *result = value;
        return 0;
    }
    size_t index;
    if (!scope || index_of(value, &index)) return -1;
    int global = !!(flags & global_mask);
    if (!global && scope->parameters) {
        if (scope->parameter_count > SIZE_MAX / 6 || index >= scope->parameter_count)
            return -1;
        const uint8_t *parameter = scope->parameters + index * 6;
        unsigned kind = parameter[0] | (unsigned)parameter[1] << 8;
        float mapped = read_float(parameter + 2);
        if (!kind) { *result = mapped; return 0; }
        global = !!(kind & 0x10);
        if (index_of(mapped, &index)) return -1;
    }
    const uint8_t *table = global ? scope->globals : scope->locals;
    size_t count = global ? scope->global_count : scope->local_count;
    if (!table || count > SIZE_MAX / 8 || index >= count) return -1;
    const uint8_t *entry = table + index * 8;
    unsigned type = entry[2];
    if (type == 2 || type == 5) return -1;
    if (type == 1 || type == 4) *result = read_float(entry + 4);
    else {
        uint32_t bits = read32(entry + 4);
        *result = bits < UINT32_C(0x80000000) ? (double)bits : (double)bits - 4294967296.0;
    }
    return 0;
}

int messiah_variable_reference(const MessiahScalarScope *scope,uint8_t flags,
    uint8_t selector,uint16_t operand,MessiahVariableReference *reference) {
    if (!scope || !reference || (selector!=1 && selector!=2 && selector!=4 && selector!=8)) return -1;
    size_t index=operand;unsigned mask=(unsigned)(uint8_t)(selector<<4);
    int global=!!(flags&mask);
    if (!global && scope->parameters) {
        if (scope->parameter_count>SIZE_MAX/6 || index>=scope->parameter_count) return -1;
        const uint8_t *p=scope->parameters+index*6;
        unsigned kind=p[0]|(unsigned)p[1]<<8;
        if (!kind) {*reference=(MessiahVariableReference){.bits=read32(p+2),.space=MESSIAH_VARIABLE_IMMEDIATE};return 0;}
        float mapped=read_float(p+2);
        if (!(mapped>=0) || mapped>65535) return -1;
        index=(size_t)mapped;global=!!(kind&mask);
    }
    const uint8_t *table=global?scope->globals:scope->locals;
    size_t count=global?scope->global_count:scope->local_count;
    if (!table || count>SIZE_MAX/8 || index>=count) return -1;
    *reference=(MessiahVariableReference){read32(table+index*8+4),(uint32_t)index,
        global?MESSIAH_VARIABLE_GLOBAL:MESSIAH_VARIABLE_LOCAL};return 0;
}

int messiah_variable_bits(const MessiahScalarScope *scope,uint8_t flags,
    uint8_t selector,uint16_t index,uint32_t *bits) {
    MessiahVariableReference r;
    if (!bits || messiah_variable_reference(scope,flags,selector,index,&r)) return -1;
    *bits=r.bits;return 0;
}
static uint32_t condition_integer(float input) {
    double value=input;uint64_t bits;memcpy(&bits,&value,8);
    uint32_t high=(uint32_t)(bits>>32),low=(uint32_t)bits,result=0;
    unsigned exponent=(high>>20)&0x7ff;
    if (exponent>0x3fe) {
        result=((high<<11)|(low>>21)|UINT32_C(0x80000000))>>((0x41e - exponent)&31);
        if (high&UINT32_C(0x80000000)) result=0-result;
    }
    return result;
}
int messiah_scalar_condition(uint8_t code, float left, float right, int *result) {
    if (!result || code<1 || (code>9 && code!=35)) return -1;
    if (code>=7) {
        uint32_t a=condition_integer(left),b=condition_integer(right),bits=a&b;
        if (code==8) *result=bits==b;
        else if (code==9) *result=bits==0;
        else *result=bits<UINT32_C(0x80000000)?(int32_t)bits:(int32_t)((int64_t)bits-INT64_C(4294967296));
        return 0;
    }
    int unordered = left != left || right != right;
    switch (code) {
        case 1: *result = unordered || left == right; break;
        case 2: *result = !unordered && left != right; break;
        case 3: *result = unordered || left < right; break;
        case 4: *result = unordered || left <= right; break;
        case 5: *result = left > right; break;
        case 6: *result = left >= right; break;
    }
    return 0;
}

static int scalar_operation(const uint8_t *op, size_t size,
                             const MessiahMutableScalarScope *scope,uint32_t *random) {
    if (!op || size < 32 || !scope || op[0] != 17) return -1;
    unsigned code = op[10] | (unsigned)op[11] << 8;
    if (code != 8 && code != 63 && code != 64 && (code < 10 || code > 13) && !(code==31 && random)) return -1;
    size_t index = op[8] | (size_t)op[9] << 8;
    int global = !!(op[1] & 0x10);
    if (!global && scope->parameters) {
        if (scope->parameter_count > SIZE_MAX / 6 || index >= scope->parameter_count) return -1;
        const uint8_t *p = scope->parameters + index * 6;
        unsigned kind = p[0] | (unsigned)p[1] << 8;
        if (!kind || index_of(read_float(p + 2), &index) || index > UINT16_MAX) return -1;
        global = !!(kind & 0x10);
    }
    uint8_t *table = global ? scope->globals : scope->locals;
    size_t count = global ? scope->global_count : scope->local_count;
    if (!table || count > SIZE_MAX / 8 || index >= count) return -1;
    uint8_t *destination = table + index * 8;
    if (destination[2] != 1 && destination[2] != 4) return -1;
    MessiahScalarScope input = {scope->locals,scope->globals,scope->parameters,
                               scope->local_count,scope->global_count,scope->parameter_count};
    double source;
    if (messiah_scalar_resolve(&input,op[1],2,read_float(op + 4),&source)) return -1;
    long double left = read_float(destination + 4), right = source, value;
    switch (code) {
        case 31: {
            float rounded_source=(float)source;
            int32_t draw=messiah_script_random_next(random)-32768;
            value=(long double)rounded_source*((long double)draw*0x1p-16L);break;
        }
        case 63: case 64: {
            /* Original table at 5bce20, with cosine starting 1024 entries later. */
            unsigned phase=(condition_integer((float)right)+(code==64?1024u:0u))&4095u;
            long double angle=phase*(long double)0x1.921fb54442eeap-10;
#if defined(__i386__) || defined(__x86_64__)
            __asm__("fsin" : "=t"(value) : "0"(angle));
#else
            value=sinl(angle);
#endif
            break;
        }
        case 8: value = right; break;
        case 10: value = right + left; break;
        case 11: value = left - right; break;
        case 12: value = right * left; break;
        default: value = left / right; break;
    }
    float rounded = (float)value;
    uint32_t bits;
    memcpy(&bits,&rounded,sizeof(bits));
    for (unsigned i = 0; i < 4; ++i) destination[4+i] = (uint8_t)(bits >> (i*8));
    return 0;
}

int messiah_scalar_operation(const uint8_t *op,size_t size,const MessiahMutableScalarScope *scope) {
    return scalar_operation(op,size,scope,NULL);
}
int messiah_scalar_random_operation(const uint8_t *op,size_t size,
    const MessiahMutableScalarScope *scope,uint32_t random[3]) {
    if (!random || !op || size!=32 || op[10]!=31 || op[11]) return -1;
    return scalar_operation(op,size,scope,random);
}

static int depth(const uint8_t *node) {
    return node[0] < 128 ? node[0] : (int)node[0] - 256;
}

int messiah_program_run(const uint8_t *records, size_t bytes,
                        const MessiahCommandLinks *links, size_t start,
                        uint8_t level, size_t *budget, void *context,
                        MessiahConditionFn condition, MessiahActionFn action,
                        int *value, size_t *returned) {
    size_t count = bytes / 32, current = start;
    if (bytes % 32 || (count && (!records || !links)) || !budget ||
        !value || !returned || level > 127) return -1;
    while (current != SIZE_MAX) {
        if (current >= count || !*budget) return -1;
        --*budget;
        const uint8_t *node = records + current * 32;
        if (depth(node) < level) break;
        size_t origin = current;
        unsigned kind = node[1];
        if (kind == 0) {
            if (read32(node + 16) && (!action || action(context, current, value))) return -1;
            current = links[current].next;
        } else if (kind == 3 || kind == 6) {
            int nested_value = 1, ignored;
            if (read32(node + 16) && (!action || action(context, current, &ignored))) return -1;
            if (messiah_program_run(records, bytes, links, links[current].next,
                                    level + 1, budget, context, condition, action,
                                    &nested_value, &current)) return -1;
        } else if (kind == 1 || kind == 2) {
            int truth;
            if (!condition || condition(context, current, &truth)) return -1;
            unsigned join = node[3];
            if (join != 35 && join != 36 && join != 255) return -1;
            if ((truth && join == 36) || (!truth && join == 35)) {
                while (current != SIZE_MAX && records[current * 32 + 3] != 255) {
                    if (!*budget) return -1;
                    --*budget;
                    current = links[current].next;
                    if (current != SIZE_MAX && current >= count) return -1;
                }
                if (current == SIZE_MAX) break;
                node = records + current * 32;
                join = 255;
            }
            if (truth && join == 255) {
                size_t ignored_return;
                if (read32(node + 16) && (!action || action(context, current, value))) return -1;
                if (messiah_program_run(records, bytes, links, links[current].next,
                                        level + 1, budget, context, condition, action,
                                        value, &ignored_return)) return -1;
                current = links[origin].field24;
            } else current = links[current].next;
        } else return -1;
        if (current != SIZE_MAX) {
            if (current >= count) return -1;
            if (depth(records + current * 32) > level) current = links[origin].field20;
        }
    }
    *returned = current;
    return 0;
}

int messiah_program_links(const uint8_t *records, size_t bytes,
                          MessiahCommandLinks *links, size_t capacity) {
    size_t count = bytes / 32;
    if (bytes % 32 || capacity < count || (count && (!records || !links)))
        return -1;
    for (size_t i = 0; i < count; ++i)
        for (size_t k = 20; k < 28; ++k)
            if (records[i * 32 + k]) return -1;
    for (size_t i = 0; i < count; ++i) {
        size_t marker = i;
        links[i].next = i + 1 < count ? i + 1 : SIZE_MAX;
        links[i].field20 = links[i].field24 = SIZE_MAX;
        while (marker < count && records[marker * 32 + 3] != 255) ++marker;
        if (marker == count) continue;
        int current = depth(records + i * 32);
        for (size_t j = marker + 1; j < count; ++j) {
            int d = depth(records + j * 32);
            if (links[i].field20 == SIZE_MAX && d <= current)
                links[i].field20 = j;
            if (d < current || (d == current && records[j * 32 + 1] <= 1)) {
                links[i].field24 = j;
                break;
            }
        }
    }
    return 0;
}
