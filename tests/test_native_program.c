#include "messiah_program.h"
#include <assert.h>
#include <string.h>
#include <math.h>

int main(void) {
    int result = 123;
    assert(messiah_scalar_condition(0, 1, 2, &result) == -1 && result == 123);
    assert(messiah_scalar_condition(7, 1, 2, &result) == -1);
    assert(messiah_scalar_condition(1, 1, 2, NULL) == -1);
    const int less[6] = {0, 1, 1, 1, 0, 0};
    const int equal[6] = {1, 0, 0, 1, 0, 1};
    const int unordered[6] = {1, 0, 1, 1, 0, 0};
    for (uint8_t code = 1; code <= 6; ++code) {
        assert(messiah_scalar_condition(code, -1, 2, &result) == 0);
        assert(result == less[code - 1]);
        assert(messiah_scalar_condition(code, -0.0f, 0.0f, &result) == 0);
        assert(result == equal[code - 1]);
        assert(messiah_scalar_condition(code, NAN, 2, &result) == 0);
        assert(result == unordered[code - 1]);
    }
    uint8_t nodes[6 * 32] = {0};
    MessiahCommandLinks links[6];
    nodes[0] = 1;
    nodes[32] = 2; nodes[32 + 3] = 255;
    nodes[64] = 2; nodes[64 + 1] = 2;
    nodes[96] = 1; nodes[96 + 1] = 2; nodes[96 + 3] = 255;
    nodes[128] = 1; nodes[128 + 1] = 1;
    nodes[160] = 255; nodes[160 + 3] = 255;
    assert(messiah_program_links(nodes, sizeof(nodes), links, 6) == 0);
    assert(links[0].next == 1 && links[0].field20 == 3 && links[0].field24 == 4);
    assert(links[1].field20 == 2 && links[1].field24 == 3);
    assert(links[2].field20 == 4 && links[2].field24 == 4);
    assert(links[3].field20 == 4 && links[3].field24 == 4);
    assert(links[4].field20 == SIZE_MAX && links[4].field24 == SIZE_MAX);
    assert(links[5].next == SIZE_MAX && links[5].field20 == SIZE_MAX);
    assert(messiah_program_links(NULL, 0, NULL, 0) == 0);
    assert(messiah_program_links(nodes, sizeof(nodes) - 1, links, 6) == -1);
    assert(messiah_program_links(nodes, sizeof(nodes), links, 5) == -1);
    assert(messiah_program_links(NULL, 32, links, 6) == -1);
    assert(messiah_program_links(nodes, 32, NULL, 6) == -1);
    nodes[20] = 1;
    assert(messiah_program_links(nodes, sizeof(nodes), links, 6) == -1);
    memset(nodes, 0, sizeof(nodes));
    nodes[0] = 255; nodes[3] = 255; nodes[32] = 0; nodes[64] = 254;
    assert(messiah_program_links(nodes, sizeof(nodes), links, 6) == 0);
    assert(links[0].field20 == 2 && links[0].field24 == 2);
    return 0;
}
