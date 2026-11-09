#ifndef MESSIAH_RUNTIME_H
#define MESSIAH_RUNTIME_H
#include "messiah_cmp.h"
#include "messiah_model.h"
typedef struct {
    size_t conditions, operations, fault_command, fault_operation;
    int value, failure; /* failure: 0 success, 1 condition, 2 operation, 3 traversal/input */
    size_t returned;
} MessiahScalarRun;
/* Executes the supported scalar subset of a successfully loaded immutable
 * program. Scope tables are mutable, payloads borrowed. Never skips unsupported
 * behavior. Failure can follow earlier writes: use scope copies for probes.
 * Budget covers command traversal and each executed operation.
 */
int messiah_run_scalar(const uint8_t *data, size_t size, const MessiahCmpProgram *program,
                       MessiahMutableScalarScope *scope, size_t *budget, MessiahScalarRun *report);
/* Adds supported model property services; model is explicit caller-owned state.
 * NULL model retains scalar-only behavior. Other engine services still fail.
 */
int messiah_run_script(const uint8_t *data, size_t size, const MessiahCmpProgram *program,
                       MessiahMutableScalarScope *scope, MessiahModelState *model,
                       size_t *budget, MessiahScalarRun *report);
typedef const MessiahCmpProgram *(*MessiahSubroutineLookup)(void *context,uint16_t id);
typedef struct {
    MessiahSubroutineLookup lookup;
    void *context;
    unsigned max_call_depth; /* 1..64; independent of the shared instruction budget */
    void (*fault)(void *context,uint16_t id,const MessiahScalarRun *nested);
    /* Integer-valued engine queries only; nonzero means unavailable. */
    int (*query)(void *context,int16_t id,int32_t mask,int32_t *value);
} MessiahScriptCalls;
/* Lookup results must remain alive throughout the run. Subroutines inherit
 * locals/globals/model and replace the parameter view for that call only.
 * A failing nested call is reported at its caller's CallSub operation.
 */
int messiah_run_script_calls(const uint8_t *data,size_t size,const MessiahCmpProgram *program,
                             MessiahMutableScalarScope *scope,MessiahModelState *model,
                             const MessiahScriptCalls *calls,size_t *budget,MessiahScalarRun *report);
#endif
