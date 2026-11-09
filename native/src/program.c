#include "messiah_program.h"
#include <string.h>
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

int messiah_scalar_condition(uint8_t code, float left, float right, int *result) {
    if (!result || code < 1 || code > 6) return -1;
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

static int depth(const uint8_t *node) {
    return node[0] < 128 ? node[0] : (int)node[0] - 256;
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
