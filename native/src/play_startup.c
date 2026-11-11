/* Bounded bridge from the real City1 script to the prototype renderer. */
#include "play_startup.h"
#include "messiah_runtime.h"
#include "messiah_vector.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
typedef struct {
  MessiahActorVariables locals, globals;
  PlayStartup request;
  const uint8_t *operation;
  int found;
} StartupContext;
static int query(void *context, int16_t id, int32_t mask, int32_t *value) {
  (void)context; (void)mask;
  if (id != 104 && id != 105) return -1;
  *value = 0;
  return 0;
}
static int vector(void *context, const uint8_t *op, size_t size,
                  const MessiahMutableScalarScope *scope) {
  StartupContext *c = context;
  return messiah_vector_operation(op, size, &c->locals, &c->globals,
                                   scope->parameters, scope->parameter_count, NULL);
}
static int request(void *context, const uint8_t *op, size_t size,
                   const MessiahMutableScalarScope *scope) {
  StartupContext *c = context;
  MessiahScriptInitActor r;
  if (messiah_script_init_actor_decode(op, size, &c->locals, &c->globals,
        scope->parameters, scope->parameter_count, &r) || !r.startup || r.has_script)
    return -1;
  for (unsigned i = 0; i < 3; ++i)
    if (!isfinite(r.angles[i])) return -1;
  c->request.actor_id = r.actor_id;
  memcpy(c->request.angles, r.angles, sizeof r.angles);
  c->operation = op;
  c->found = 1;
  return -1; /* Deliberate boundary, never report InitActor completed. */
}
int play_startup_request(const uint8_t *data, size_t size, PlayStartup *out) {
  if (!data || !out) return -1;
  int rc = -1;
  size_t ordinal;
  MessiahCmpStats stats;
  MessiahCmpProgram p = {0};
  StartupContext c = {0};
  uint8_t empty = 0;
  c.locals.data = &empty;
  c.locals.capacity = 1;
  if (messiah_cmp_scan(data, size, &stats, NULL, NULL) || !stats.programs ||
      messiah_cmp_find_subroutine(data, size, 2069, &ordinal)) goto done;
  int status = messiah_cmp_load_program(data, size, ordinal, &p);
  if (status && status != -2) goto done;
  p.command_capacity = p.command_count;
  p.operation_capacity = p.operation_count;
  p.records = calloc(p.command_count, 32);
  p.links = calloc(p.command_count, sizeof *p.links);
  p.commands = calloc(p.command_count, sizeof *p.commands);
  p.operations = calloc(p.operation_count, sizeof *p.operations);
  if (!p.records || !p.links || !p.commands || !p.operations ||
      messiah_cmp_load_program(data, size, ordinal, &p)) goto done;
  status = messiah_global_variables_from_cmp(data, size, stats.programs - 1, &c.globals);
  if (status && status != -2) goto done;
  c.globals.data = malloc(c.globals.size ? c.globals.size : 1);
  c.globals.capacity = c.globals.size;
  if (!c.globals.data || messiah_global_variables_from_cmp(data, size,
        stats.programs - 1, &c.globals)) goto done;
  MessiahMutableScalarScope scope = {c.locals.data, c.globals.data, NULL,
                                    0, c.globals.count, 0};
  MessiahScriptCalls calls = {.context = &c, .max_call_depth = 1,
                             .query = query, .vector_operation = vector,
                             .init_actor = request};
  MessiahScalarRun report;
  size_t budget = 10000;
  status = messiah_run_script_calls(data, size, &p, &scope, NULL,
                                    &calls, &budget, &report);
  if (!status || !c.found || report.failure != 2 ||
      report.fault_operation >= p.operation_count) goto done;
  MessiahCmpSpan span = p.operations[report.fault_operation];
  if (span.offset >= size || c.operation != data + span.offset) goto done;
  c.request.operation_offset = span.offset;
  c.request.prefix_operations = report.operations;
  *out = c.request;
  rc = 0;
done:
  free(c.globals.data);
  free(p.records); free(p.links); free(p.commands); free(p.operations);
  return rc;
}
