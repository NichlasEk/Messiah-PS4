#include "messiah_audio.h"
#include "messiah_runtime.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void put32(uint8_t *p, uint32_t v) {
  for (unsigned i = 0; i < 4; ++i)
    p[i] = (uint8_t)(v >> (i * 8));
}
typedef struct {
  unsigned count, fail, queries, directions;
  uint32_t flags;
  int playing;
  MessiahScriptSound requests[3];
} Capture;
static int capture(void *context, const MessiahScriptSound *r) {
  Capture *c = context;
  assert(c->count < 3);
  c->requests[c->count++] = *r;
  return c->fail == c->count ? -1 : 0;
}
static int direction(void *context, uint16_t mode, uint32_t mask) {
  Capture *c = context;
  ++c->directions;
  assert(mask == 0x4000000);
  if (mode == 38)
    c->flags &= ~mask;
  else {
    assert(mode == 36);
    c->flags |= mask;
  }
  return 0;
}
static int playing(void *context, const MessiahScriptSound *r, int *result) {
  Capture *c = context;
  ++c->queries;
  assert(r->type == 77 && r->id == 6 && r->actor_position);
  *result = c->playing;
  return c->fail ? -1 : 0;
}
int main(void) {
  /* One original-layout sound record plus a global program with three ops. */
  uint8_t data[464] = {0};
  put32(data, 1);
  memcpy(data + 44, "PC\\SOUND\\TEST.WAV", 18);
  put32(data + 308 + 12, 1);
  data[336 + 3] = 255;
  put32(data + 336 + 16, 3);
  data[368] = 5;
  put32(data + 372, 6);
  data[376] = data[377] = 255;
  data[378] = 100;
  data[400] = 57;
  put32(data + 404, 6);
  data[408] = 42;
  data[432] = 44;
  put32(data + 436, 6);
  data[440] = data[441] = 255;
  MessiahCmpSpan table = {99, 99};
  size_t count = 99;
  assert(!messiah_cmp_sounds(data, sizeof data, &table, &count));
  assert(table.offset == 44 && table.length == 264 && count == 1);
  MessiahCmpSpan saved = table;
  assert(messiah_cmp_sounds(data, sizeof data - 1, &table, &count));
  assert(!memcmp(&saved, &table, sizeof saved));
  uint8_t bad[464];
  memcpy(bad, data, sizeof bad);
  memset(bad + 44, 1, 120);
  assert(messiah_cmp_sounds(bad, sizeof bad, &table, &count));
  uint8_t records[32];
  MessiahCommandLinks links;
  MessiahCmpCommand command;
  MessiahCmpSpan operations[3];
  MessiahCmpProgram program = {records, &links, &command, operations, 1,
                               3,       0,      0,        {0, 0}};
  assert(!messiah_cmp_load_program(data, sizeof data, 0, &program));
  MessiahMutableScalarScope scope = {0};
  Capture c = {0};
  MessiahScriptCalls calls = {.context = &c,
                              .max_call_depth = 1,
                              .sound_available = 1,
                              .sound = capture};
  MessiahScalarRun report;
  size_t budget = 20;
  assert(!messiah_run_script_calls(data, sizeof data, &program, &scope, NULL,
                                   &calls, &budget, &report));
  assert(c.count == 3 && report.operations == 3 && c.requests[0].type == 5 &&
         c.requests[0].id == 6 && c.requests[0].actor_position &&
         c.requests[0].volume == 100 && c.requests[1].type == 57 &&
         c.requests[1].volume == 42 && c.requests[2].type == 44);
  c.count = 0;
  c.fail = 2;
  budget = 20;
  assert(messiah_run_script_calls(data, sizeof data, &program, &scope, NULL,
                                  &calls, &budget, &report));
  assert(c.count == 2 && report.operations == 1 && report.fault_operation == 1);
  calls.sound = NULL;
  budget = 20;
  assert(messiah_run_script_calls(data, sizeof data, &program, &scope, NULL,
                                  &calls, &budget, &report));
  assert(report.operations == 0 && report.fault_operation == 0);
  calls.sound_available = 2;
  budget = 20;
  assert(!messiah_run_script_calls(data, sizeof data, &program, &scope, NULL,
                                   &calls, &budget, &report) &&
         report.operations == 3);
  calls.sound_available = 0;
  budget = 20;
  assert(messiah_run_script_calls(data, sizeof data, &program, &scope, NULL,
                                  &calls, &budget, &report));
  MessiahScriptSound output = {.id = 999}, prior = output;
  assert(messiah_script_sound_decode(data + 368, 31, NULL, 1, &output));
  assert(!memcmp(&prior, &output, sizeof prior));
  uint8_t ref[32] = {5};
  ref[8] = 7;
  assert(messiah_script_sound_decode(ref, 32, NULL, 1, &output));
  assert(!memcmp(&prior, &output, sizeof prior));
  /* Disabled audio skips even invalid references, matching original gate. */
  assert(!messiah_script_sound_decode(ref, 32, NULL, 0, &output) &&
         !output.enabled);
  uint8_t local[8] = {0, 0, 2, 0, 0x12, 0x34, 0x56, 0x78};
  MessiahScalarScope input = {local, NULL, NULL, 1, 0, 0};
  uint32_t bits;
  assert(!messiah_variable_bits(&input, 0, 1, 0, &bits) && bits == 0x78563412);
  assert(messiah_variable_bits(&input, 0, 1, 1, &bits));
  uint8_t param[6] = {0, 0, 0xde, 0xad, 0xbe, 0xef};
  input.parameters = param;
  input.parameter_count = 1;
  assert(!messiah_variable_bits(&input, 0, 1, 0, &bits) && bits == 0xefbeadde);
  uint8_t waitdata[136] = {0};
  waitdata[56] = 1;
  waitdata[75] = 255;
  waitdata[88] = 1;
  waitdata[104] = 77;
  waitdata[108] = 6;
  waitdata[112] = waitdata[113] = 255;
  assert(!messiah_cmp_load_program(waitdata, sizeof waitdata, 0, &program));
  calls.direction = direction;
  calls.sound_playing = playing;
  calls.sound_available = 1;
  c = (Capture){.flags = 0xffffffff, .playing = 1};
  budget = 20;
  assert(!messiah_run_script_calls(waitdata, sizeof waitdata, &program, &scope,
                                   NULL, &calls, &budget, &report));
  assert(c.flags == 0xffffffff && c.queries == 1 && c.directions == 2);
  c.playing = 0;
  c.queries = c.directions = 0;
  budget = 20;
  assert(!messiah_run_script_calls(waitdata, sizeof waitdata, &program, &scope,
                                   NULL, &calls, &budget, &report));
  assert(c.flags == 0xfbffffff && c.queries == 1 && c.directions == 1);
  calls.sound_available = 2;
  c.flags = 0xffffffff;
  c.queries = c.directions = 0;
  budget = 20;
  assert(!messiah_run_script_calls(waitdata, sizeof waitdata, &program, &scope,
                                   NULL, &calls, &budget, &report));
  assert(c.flags == 0xfbffffff && !c.queries && c.directions == 1);
  calls.sound_available = 1;
  calls.sound_playing = NULL;
  c.flags = 0xffffffff;
  budget = 20;
  assert(messiah_run_script_calls(waitdata, sizeof waitdata, &program, &scope,
                                  NULL, &calls, &budget, &report));
  assert(c.flags == 0xfbffffff && report.operations == 0);
  puts("sound table/VM dispatch/disabled gate/wait flags/failure semantics "
       "PASS");
  return 0;
}
