#include "messiah_program.h"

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
