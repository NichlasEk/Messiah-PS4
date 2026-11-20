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
typedef struct {
    const uint8_t *text;
    size_t length;
    double value;
    int has_value;
} MessiahScriptPrint;
/* Type23 serialized Print, including its bounded inline NUL-terminated text.
 * Resolves the integer-at+4 converted to float using original scalar rules.
 * The sink writes text literally, then optional %6.2f and newline. */
int messiah_script_print_decode(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,MessiahScriptPrint *output);
/* Type50 ActorFlag operand. The original signed-int -> float -> scalar ->
 * custom x86 integer conversion is preserved, including high-bit masks.
 * Unknown modes still resolve the operand; actor mutation treats them as no-op. */
int messiah_script_spawn_action_decode(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,uint32_t *id);
int messiah_script_actor_flag_decode(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,uint16_t *mode,uint32_t *mask);
/* Type9 Direction has the same operand conversion but separate mutations. */
int messiah_script_direction_decode(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,uint16_t *mode,uint32_t *mask);
/* Type8 State: mode39 additionally resolves signedint+12 with selector4.
 * Invalid operands leave outputs unchanged; mutation occurs via state callback. */
int messiah_script_state_decode(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,uint16_t *mode,uint32_t *mask,uint32_t *replacement);
/* Type38 CameraGroundClearance: signedint+4 -> float -> scalar -> float. */
int messiah_script_camera_clearance_decode(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,float *value);
/* Type15 Camera / type16 Target: signedint32+4 and signedint16+8,
 * scalar selectors1/2, independently converted to float. Atomic outputs. */
int messiah_script_camera_pair_decode(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,float *distance,float *angle);
typedef struct { uint32_t key;int32_t interval;uint8_t force; } MessiahScriptTargetCheck;
/* Call201, original4575e0..457691: signedword+8 via scalar selector1 and
 * original integer conversion; raw word+10 is boolean, key+24 is full uint32.
 * Decoding does not schedule or search. Failure preserves output. */
int messiah_script_target_check_decode(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,MessiahScriptTargetCheck *out);
typedef struct { int16_t enabled;float radius;uint8_t set_target; } MessiahScriptNearby;
/* Call83 raw signedword+8/+10 and booleanword+2; ignores scalar flags. */
int messiah_script_nearby_decode(const uint8_t *op,size_t size,MessiahScriptNearby *out);
/* Call157: signedword+8 via selector1, original integer conversion then !=0. */
int messiah_script_ai_vision_decode(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,uint8_t *enabled);
/* Original operation types5(Sample),44(Stop),57(Volume),77(Playing), not Call subcodes.
 * A nonactor position carries raw variable+4 bits as a relocation token. Never
 * dereference these bits as a native pointer. Caller resolves vector ownership.
 * type5 volume/parameter retain original custom signed integer conversion.
 * type44 ignores all scalar operands. type57 always refers to current actor.
 * available0 skips operand reads like original audio gate; available1 decodes.
 * Output is atomic. Decoding supplies no playback or scheduling. */
typedef struct {
    uint32_t type,id,position_bits;
    int32_t volume,parameter;
    uint8_t actor_position,enabled;
    uint8_t position_space,position_valid;
    uint32_t position_index;
    float position[3]; /* Optional resolved snapshot published by world bridge. */
    uint64_t owner; /* Nonzero native actor token published by world bridge. */
} MessiahScriptSound;
int messiah_script_sound_decode(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,int available,MessiahScriptSound *request);

typedef const MessiahCmpProgram *(*MessiahSubroutineLookup)(void *context,uint16_t id);
typedef struct {
    MessiahSubroutineLookup lookup;
    void *context;
    unsigned max_call_depth; /* 1..64; independent of the shared instruction budget */
    void (*fault)(void *context,uint16_t id,const MessiahScalarRun *nested);
    /* Original integer result. The reserved 100000000 selects query_float. */
    int (*query)(void *context,int16_t id,int32_t mask,int32_t *value);
    int (*print)(void *context,const MessiahScriptPrint *output);
    /* Host evaluates original debug actor filter; nonzero suppresses Print
       before operand evaluation. Zero requires an explicit sink. */
    int suppress_print;
    int (*actor_flag)(void *context,uint16_t mode,uint32_t mask);
    int (*direction)(void *context,uint16_t mode,uint32_t mask);
    int (*state)(void *context,uint16_t mode,uint32_t mask,uint32_t replacement);
    int (*camera_ground_clearance)(void *context,float value);
    int (*camera_pair)(void *context,uint8_t type,float distance,float angle);
    int (*spawn_action)(void *context,uint32_t id);
    int (*vector_operation)(void *context,const uint8_t *op,size_t size,
                            const MessiahMutableScalarScope *active_scope);
    int (*nearby)(void *context,const MessiahScriptNearby *request);
    int (*script_flag)(void *context,uint16_t mode,int16_t bit);
    int (*ai_vision)(void *context,uint8_t enabled);
    int (*mark_enemy)(void *,int player);
    int (*ai_update)(void *context);
    /* Call35 uses current actor/scene; no operands are evaluated. */
    int (*check_triggers)(void *context);
    /* Call0: raw signed words8/10, without scalar resolution. */
    int (*interact)(void *context,int16_t mode,int16_t type_mask);
    int (*ai_target_check)(void *context,const MessiahScriptTargetCheck *request);
    /* Type30: host resolves owned vector payloads and creates/skips light.
     * A successful intentional skip returns0; missing service is an error. */
    int (*light_operation)(void *context,const uint8_t *op,size_t size,
                           const MessiahMutableScalarScope *active_scope);
    int (*aim)(void *context,int32_t mask,float unused);
    int (*rotation_delta)(void *context,const uint8_t *op,size_t size,
        const MessiahMutableScalarScope *active_scope);
    int (*animation_velocity)(void *context,const uint8_t *op,size_t size,
        const MessiahMutableScalarScope *active_scope);
    int (*slope)(void *context,int32_t degrees,uint16_t comparison);
    int (*rotation_scale)(void *context,const uint8_t *op,size_t size,
        const MessiahMutableScalarScope *active_scope);
    int (*init_actor)(void *context,const uint8_t *op,size_t size,
        const MessiahMutableScalarScope *active_scope);
    /* Call1: raw byte8; host owns attached-actor processing. */
    int (*attached_actors)(void *context,uint8_t mode);
    /* Call126 ignores all operands. Host owns offset and collision/cache. */
    int (*reset_offset)(void *context);
    int (*scalar_random)(void *context,const uint8_t *op,size_t size,const MessiahMutableScalarScope *scope);
    int (*material_effect)(void *context,const uint8_t *op,size_t size,const MessiahMutableScalarScope *scope);
    int (*camera_timeline)(void *context,int32_t selector,int32_t mode,uint32_t value);
    /* Type60 service owns command cache, mode/main-camera context and audio. */
    int (*camera_sequence)(void *context,const uint8_t *op,size_t size);
    /* 0=unavailable/unknown -> fail,1=audio enabled,2=explicitly disabled.
     * No guessed silent fallback. Enabled operations require an owning sink. */
    uint8_t sound_available;
    int (*sound)(void *context,const MessiahScriptSound *request);
    /* Type77 clears core flag0x4000000 first via Direction38, then uses this
     * query when audio is enabled, setting it via Direction36 on a hit. */
    int (*sound_playing)(void *context,const MessiahScriptSound *request,int *playing);
    /* Optional separate context for sound callbacks; NULL retains context.
     * Allows per-actor audio bindings without replacing other engine services. */
    void *sound_context;
    /* Type28 writes the decoded raw16.16 phase, without clamping or binding. */
    int (*set_frame)(void *context,uint32_t phase);
    int (*global_ambient)(void *,const double rgb[3]);
    int (*query_float)(void *context,int16_t id,float *value);
    /* Call122 invalidates spatial candidate caches for both actor lists. */
    int (*clear_collision_buffers)(void *);
} MessiahScriptCalls;
typedef struct {uint32_t index;const uint8_t *name;size_t name_size;} MessiahScriptCameraSequence;
int messiah_script_camera_sequence_decode(const uint8_t *op,size_t size,
    MessiahScriptCameraSequence *request);
/* Call94: raw signed selector word8/value word2; resolved signed word10,
 * scalar selector2 and original integer conversion supply mode. */
int messiah_script_camera_timeline_decode(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,int32_t *selector,int32_t *mode,uint32_t *value);
/* Lookup results must remain alive throughout the run. Subroutines inherit
 * locals/globals/model and replace the parameter view for that call only.
 * A failing nested call is reported at its caller's CallSub operation.
 */
int messiah_run_script_calls(const uint8_t *data,size_t size,const MessiahCmpProgram *program,
                             MessiahMutableScalarScope *scope,MessiahModelState *model,
                             const MessiahScriptCalls *calls,size_t *budget,MessiahScalarRun *report);
/* Type28 SetFrame45b910: signed int32 operand converted to float, scalar
 * selector1 resolution, original integer conversion, then unsigned shift16.
 * No range clamp. Output unchanged on malformed/reference errors. */
int messiah_script_set_frame_decode(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,uint32_t *phase);
/* Type6: resolve float4/12/16 with selectors1/2/4, add to actor150/154/158.
 * Original458cc0..458d67. All operands resolve before any write; preserves
 * float output rounding without clamping. Invalid operand leaves state intact. */
int messiah_script_velocity_add(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,float velocity[3]);
/* Type12 adds resolved signed int32 op4 and signed words8/10 to actor60/64/68.
 * Selectors1/2/4. Original commits components sequentially; an operand error
 * preserves earlier writes. Matrix/camera application belongs to later stage. */
int messiah_script_rotation_add(const uint8_t *op,size_t size,
    const MessiahScalarScope *scope,float angles[3]);
/* Original44fcd0 constructor request. Matrix and pending angles are passed
 * separately by the host to the constructor; this decodes position/ID/link.
 * Player mode uses world coordinates when override!=0 or view_mode>=0;
 * raw word10 also selects world coordinates for any actor. Otherwise467080
 * transforms the position. Offset selectors2/4/8, ID selector1; raw word8
 * is a boolean attach flag. Errors preserve output. No spawning/timers here. */
typedef struct { float position[3];int32_t actor_id;uint8_t attach; } MessiahScriptSpawnRequest;
int messiah_script_spawn_request(const uint8_t *op,size_t size,const MessiahScalarScope *scope,
    const float extra[3],const float matrix[12],uint8_t is_player,uint8_t override,
    int32_t view_mode,MessiahScriptSpawnRequest *out);
#endif
