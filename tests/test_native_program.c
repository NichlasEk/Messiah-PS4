#include "messiah_program.h"
#include <assert.h>
#include <string.h>
#include <math.h>

typedef struct { size_t events[16], count; int truth; } Trace;
static int test_condition(void *context, size_t node, int *truth) {
    Trace *trace = context;
    assert(trace->count < 16);
    trace->events[trace->count++] = node;
    *truth = trace->truth;
    return 0;
}
static int test_action(void *context, size_t node, int *value) {
    Trace *trace = context;
    assert(trace->count < 16);
    trace->events[trace->count++] = node + 100;
    *value = (int)node + 10;
    return 0;
}

static void test_flow(void) {
    uint8_t records[6 * 32] = {0};
    MessiahCommandLinks links[6];
    for (size_t i = 0; i < 6; ++i) { records[i*32+3] = 255; records[i*32+16] = 1; }
    records[1] = 1; records[3] = 36;
    records[33] = 1; records[64] = 1;
    records[97] = 3; records[128] = 1;
    assert(messiah_program_links(records, sizeof(records), links, 6) == 0);
    Trace trace = {{0},0,1}; size_t budget = 100, returned; int value = -7;
    assert(messiah_program_run(records, sizeof(records), links, 0, 0, &budget,
                               &trace, test_condition, test_action, &value, &returned) == 0);
    const size_t expected[] = {0,101,102,105};
    assert(trace.count == 4 && memcmp(trace.events, expected, sizeof(expected)) == 0);
    assert(returned == SIZE_MAX && value == 15);
    trace.count = 0; trace.truth = 0; budget = 100;
    assert(messiah_program_run(records, sizeof(records), links, 0, 0, &budget,
                               &trace, test_condition, test_action, &value, &returned) == 0);
    const size_t other[] = {0,1,103,104,105};
    assert(trace.count == 5 && memcmp(trace.events, other, sizeof(other)) == 0);
    budget = 0;
    assert(messiah_program_run(records, sizeof(records), links, 0, 0, &budget,
                               &trace, test_condition, test_action, &value, &returned) == -1);
    records[1] = 99; budget = 100;
    assert(messiah_program_run(records, sizeof(records), links, 0, 0, &budget,
                               &trace, test_condition, test_action, &value, &returned) == -1);
    records[1] = 0; links[0].next = 100; budget = 100; trace.count = 0;
    assert(messiah_program_run(records, sizeof(records), links, 0, 0, &budget,
                               &trace, test_condition, test_action, &value, &returned) == -1);
}

static void test_operations(void) {
    uint8_t variables[8]={0,0,1,0}, op[32]={17};
    MessiahMutableScalarScope scope={variables,NULL,NULL,1,0,0};
    const uint8_t codes[]={8,10,11,12,13};
    const float expected[]={2,8,4,12,3};
    float left=6, right=2, result;
    memcpy(op+4,&right,4);
    for (size_t i=0;i<5;++i) {
        memcpy(variables+4,&left,4); op[10]=codes[i];
        assert(messiah_scalar_operation(op,32,&scope)==0);
        memcpy(&result,variables+4,4); assert(result==expected[i]);
    }
    uint8_t before[8]; memcpy(before,variables,8);
    op[10]=9;
    assert(messiah_scalar_operation(op,32,&scope)==-1 && !memcmp(before,variables,8));
    op[10]=8; op[8]=1;
    assert(messiah_scalar_operation(op,32,&scope)==-1);
    op[8]=0;
    assert(messiah_scalar_operation(op,31,&scope)==-1);
    variables[2]=2;
    assert(messiah_scalar_operation(op,32,&scope)==-1);
    variables[2]=1;
#if defined(__x86_64__) && defined(__GNUC__)
    /* Actual x87 quiets signaling NaNs; Unicorn 2.1.4 can preserve the bit. */
    uint32_t snan=UINT32_C(0xffb1bc84), hardware=0, native=0;
    __asm__ volatile("fninit; flds %1; fstps %0" : "=m"(hardware) : "m"(snan) : "st");
    memcpy(op+4,&snan,4);
    assert(messiah_scalar_operation(op,32,&scope)==0);
    memcpy(&native,variables+4,4);
    assert(hardware==UINT32_C(0xfff1bc84) && native==hardware);
#endif
}

int main(void) {
    test_flow();
    test_operations();
    uint8_t locals[16] = {0,0,1,0,0,0,0xc0,0x3f, 0,0,3,0,0xff,0xff,0xff,0x7f};
    uint8_t globals[8] = {0,0,3,0,0,0,0,0x80};
    uint8_t parameters[12] = {0,0,0,0,0x20,0x40, 0x10,0,0,0,0,0};
    MessiahScalarScope scope = {locals, globals, NULL, 2, 1, 0};
    double value = 987;
    assert(messiah_scalar_resolve(NULL, 0, 1, 4.5f, &value) == 0 && value == 4.5);
    assert(messiah_scalar_resolve(&scope, 1, 1, 0.9f, &value) == 0 && value == 1.5);
    assert(messiah_scalar_resolve(&scope, 1, 1, 1, &value) == 0 && value == 2147483647.0);
    assert(messiah_scalar_resolve(&scope, 0x11, 1, 0, &value) == 0 && value == -2147483648.0);
    scope.parameters = parameters; scope.parameter_count = 2;
    assert(messiah_scalar_resolve(&scope, 1, 1, 0, &value) == 0 && value == 2.5);
    assert(messiah_scalar_resolve(&scope, 1, 1, 1, &value) == 0 && value == -2147483648.0);
    value = 987;
    assert(messiah_scalar_resolve(&scope, 1, 1, 2, &value) == -1 && value == 987);
    assert(messiah_scalar_resolve(&scope, 1, 1, -1, &value) == -1);
    assert(messiah_scalar_resolve(&scope, 1, 1, NAN, &value) == -1);
    assert(messiah_scalar_resolve(&scope, 1, 1, INFINITY, &value) == -1);
    assert(messiah_scalar_resolve(&scope, 1, 3, 0, &value) == -1);
    assert(messiah_scalar_resolve(&scope, 1, 1, 0, NULL) == -1);
    assert(messiah_scalar_resolve(NULL, 1, 1, 0, &value) == -1);
    globals[2] = 2;
    assert(messiah_scalar_resolve(&scope, 0x10, 1, 0, &value) == -1);
    globals[2] = 5;
    assert(messiah_scalar_resolve(&scope, 0x10, 1, 0, &value) == -1);
    int result = 123;
    assert(messiah_scalar_condition(0, 1, 2, &result) == -1 && result == 123);
    assert(messiah_scalar_condition(10, 1, 2, &result) == -1);
    assert(!messiah_scalar_condition(35,6,4,&result) && result==4);
    assert(!messiah_scalar_condition(7,-2147483648.0f,-2147483648.0f,&result) && result==(-2147483647-1));
    assert(!messiah_scalar_condition(8,6,4,&result) && result==1);
    assert(!messiah_scalar_condition(8,4,6,&result) && result==0);
    assert(!messiah_scalar_condition(8,0,0,&result) && result==1);
    assert(!messiah_scalar_condition(9,0,0,&result) && result==1);
    assert(!messiah_scalar_condition(9,6,4,&result) && result==0);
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
