#ifndef MESSIAH_COLLISION_H
#define MESSIAH_COLLISION_H
#include <stdint.h>
#include <stddef.h>
/* Original pre-contact material predicate. query_kind is query +0, mode is
 * the byte at caller stack +0x10c in 0x428d40. Requires resolved properties;
 * absent materials are not equivalent to properties=0. */
int messiah_collision_material_allows(uint16_t properties,int32_t query_kind,uint8_t mode);
/* Original Slope comparison on the latest collision normal. */
int messiah_collision_slope(float normal_y,int32_t degrees,uint16_t comparison);
/* Original vector/point transforms 0x467020/0x467080. Matrix contains nine
 * row-major rotation/scale floats followed by three translation floats.
 * point=0 ignores translation; point=1 includes it. Input/output may alias.
 * Finite/representable results only, output unchanged on failure. */
int messiah_collision_transform(const float input[3],const float matrix[12],
                                int point,float output[3]);
/* Original420c40/420220: Euler angles in4096 units/revolution. Translation0.
 * x87 trig/rounding on x86; non-x86 libm fallback is not byte-parity verified.
 * Inputs may alias output; invalid/nonfinite leaves output unchanged. */
int messiah_collision_rotation(const float angles[3],float output[12]);
typedef struct {
    float center[3],radius;
    size_t left,right; /* SIZE_MAX left means leaf; right then ignored. */
    uint16_t leaf;
} MessiahCollisionNode;
/* Decode one 3DX tree block (u32 count, count * 24 bytes). Trailing bytes
 * allowed; consumed reports block length. Size query: nodes=NULL, capacity=0.
 * Returns -2 if capacity is insufficient, -1 for malformed input. On error,
 * nodes may be partially filled; no serialized pointers are dereferenced. */
int messiah_collision_tree_load(const void *data,size_t size,MessiahCollisionNode *nodes,
    size_t capacity,size_t *count,size_t *consumed);
/* Original sphere-tree broad phase, left before right, strict overlap.
 * Uses caller-owned stack; each visited node consumes one unit of budget.
 * Returns 0 on success, -1 for invalid input/node, -2 for capacity/budget.
 * count always reports the valid output prefix on traversal failure.
 * Rejects nonfinite geometry and negative radii; does not test polygons.
 * All buffers must be disjoint. Only visited nodes are validated. */
int messiah_collision_candidates(const MessiahCollisionNode *nodes,size_t node_count,
    size_t root,const float center[3],float radius,uint16_t *output,size_t capacity,
    size_t *stack,size_t stack_capacity,size_t budget,size_t *count);
enum { MESSIAH_COLLISION_ANGLE=1, MESSIAH_COLLISION_FACE=2, MESSIAH_COLLISION_MATERIAL=4 };
typedef struct {
    int16_t angle, face_angle;
    uint32_t material_flags, valid;
} MessiahCollisionState;
/* Reads explicit state, not a collision solver. Missing/unsupported data fails;
 * output is unchanged. Query IDs 18, 44, 26 follow original script defines.
 */
int messiah_collision_query(const MessiahCollisionState *state,int16_t query,
                             int32_t mask,int32_t *value);
typedef struct {
    float start[3],end[3],radius;
} MessiahCollisionGroundSweep;
/* Original ground-check input at 448a9f..448bd4: base is actor+0x30,
 * offset is actor+0x1ac, radius is actor+0x19e. Start=base+offset;
 * end is 20 units below the rounded start. This only prepares geometry:
 * caller must apply the action gate, select the scene and run collision.
 * No actor position/material state changes. Invalid/overflow leaves out intact. */
int messiah_collision_ground_sweep(const float base[3],const float offset[3],
    uint16_t feet_radius,MessiahCollisionGroundSweep *out);
/* Finite two-component helpers from the original contact-angle producer.
 * Normalize leaves zero vectors unchanged. Angle expects normalized vectors,
 * clamps their dot product, and returns signed supplemental angle units
 * (approximately 4096 per turn), rounded to double before integer truncation.
 * Invalid input returns -1 without changing outputs. */
int messiah_collision_normalize(float vector[2],double *length);
int messiah_collision_angle(const float a[2],const float b[2],double *angle);
/* CheckForGrab sector bits and inverted-root bit for an eligible body. */
int messiah_collision_grab_mask(const float offset[2],const float root[2],
    const float facing[2],float vertical);
/* Explicit X/Z contact normal, facing and displacement supplied by caller.
 * Does not find contacts or set material flags. Updates both angle valid bits
 * atomically; invalid input leaves state unchanged. */
int messiah_trigger_quadrant(const float normal[3],const float orientation[12],int mode,float *value);
int messiah_collision_angles(MessiahCollisionState *state,const float normal[2],
                             const float facing[2],const float displacement[2]);
typedef struct {
    MessiahCollisionState queries;
    float normal[3],previous_start[3]; /* Original1f4 and1e8. */
} MessiahActorContactState;
/* Original461ed2..462095 actor-local angle/normal/history publication.
 * core180000 enables normal and angles; otherwise retains those values.
 * Facing=(orientation[2],-orientation[8]); displacement is previous_start
 * minus actor previous position, with original float spills. Always saves
 * collision_start afterward. Material/other valid bits preserved. No cache,
 * world-object mutation or4cd1e0 callback. Atomic, finite used inputs required. */
int messiah_collision_publish_actor(uint32_t core_flags,const float orientation[12],
    const float previous_position[3],const float normal[3],const float collision_start[3],
    MessiahActorContactState *state);
/* Original one-sided plane gate (0x428140), before polygon containment.
 * All vectors must already share a coordinate space. Stored normal is used
 * unchanged. Returns 1 if start distance >= radius and end distance < radius,
 * 0 if rejected, -1 for nonfinite input or output overflow. On 1, distances
 * receive original float-rounded start/end plane distances; otherwise unchanged.
 * Passing this gate alone does not establish contact with a finite polygon. */
int messiah_collision_plane_gate(const float start[3],const float end[3],
    const float vertex[3],const float normal[3],float radius,float distances[2]);
typedef struct {
    double fraction;
    float point[3];
} MessiahCollisionCandidate;
/* Original 0x427b90 prefix, before polygon containment. Distances come from
 * plane_gate. Bounds are lower-inclusive, upper-exclusive with original
 * extended/double comparison staging. Scale corresponds to query +0x38;
 * direction to +0x2c, start to +0x14. No implicit normalization/clamping.
 * Returns 1 with candidate, 0 for rejected fraction (including parallel),
 * -1 for invalid input/output overflow. Output unchanged unless 1. */
int messiah_collision_candidate(const float distances[2],float radius,
    float lower,float upper,float scale,const float start[3],
    const float direction[3],const float normal[3],MessiahCollisionCandidate *out);
/* Original face containment after candidate computation. Preserves winding,
 * stored normal, projection rounding and -0.09f edge tolerance. Returns 1
 * inside, 0 outside, -1 invalid/unrepresentable input. On 1 returns ordered
 * double edge values (unused fourth value zero for triangles). Does not apply
 * the original query/global contact-state writes. */
int messiah_collision_contains(const float vertices[4][3],unsigned corners,
    const float normal[3],const float point[3],double edges[4]);
typedef struct {
    float start[3],end[3],direction[3],radius,scale,lower,upper;
    uint32_t response_marker; /* Original query +0x0c; cleared on face hit. */
    float normal[3];
} MessiahCollisionSweep;
typedef struct {
    uint32_t object,special_object,corners;
    float edges[4];
    uint8_t metadata[68];
} MessiahCollisionFace;
/* Compose original 0x428140 -> 0x427b90 face path with explicit state.
 * Caller supplies prepared same-space vertices/normal and the 68-byte runtime
 * polygon record (triangle fourth index must be 0xffff, quad must not).
 * Object tokens replace original pointers; special_object updates only when
 * has_special_state is nonzero (original object +0xe4). Triangle hits preserve
 * the previous fourth edge. Returns 1 hit, 0 miss, -1 invalid/unrepresentable;
 * miss/error leaves both states unchanged. No sphere-edge/vertex tests here. */
int messiah_collision_face(MessiahCollisionSweep *sweep,MessiahCollisionFace *face,
    uint32_t object,int has_special_state,const uint8_t metadata[68],
    const float vertices[4][3],unsigned corners,const float normal[3]);
/* Original motion broad-phase sphere: center = start + direction*(scale/2),
 * radius = body_radius + scale/2. Direction is supplied by the caller;
 * this does not normalize it or infer scale from end-start. Returns 0 or -1;
 * outputs unchanged on invalid/nonrepresentable input. */
int messiah_collision_motion_sphere(const float start[3],const float direction[3],
    float scale,float body_radius,float center[3],float *radius);
/* Original vertex quadratic-root selection after coefficient construction.
 * a,b,discriminant are the original stored doubles, not recomputed here.
 * Requires a>0; discriminant<=0 means no hit. Strict root limits (0,1) and
 * upper bound apply; preserves original double-underflow sentinel behavior.
 * Face lower bound does not apply. Returns 1/0/-1, preserves
 * fraction on miss/error. Does not perform vertex broad phase or state writes. */
int messiah_collision_vertex_time(double a,double b,double discriminant,
    float upper,double *fraction);
/* One original vertex contact, before its following edge test. Explicit world
 * broad-phase sphere and response-loop global scale are required. Updates only
 * sweep upper/marker/normal and conditional face special_object. Returns 1 hit,
 * 0 miss, -1 invalid; miss/error preserves states. */
int messiah_collision_vertex(MessiahCollisionSweep *sweep,MessiahCollisionFace *face,
    uint32_t object,int special,const float vertex[3],const float center[3],
    float sphere_radius,float response_scale);
typedef struct {
    double length;
    float matrix[9],start[3],end[3];
} MessiahCollisionEdgeProjection;
/* Original edge-coordinate preparation: normalized edge, supplied normal and
 * their unnormalized cross product. Float-stored relative endpoints projected
 * with original arithmetic. Zero-length edges retained as original. Returns
 * 0 or -1; output unchanged on invalid/unrepresentable input. */
int messiah_collision_edge_project(const float a[3],const float b[3],
    const float normal[3],const float start[3],const float end[3],
    MessiahCollisionEdgeProjection *out);
/* Complete isolated edge contact. Positive query scale/radius required.
 * Uses original projection/root/segment tests; updates sweep upper, marker and
 * normal only. Return 1 hit, 0 miss, -1 invalid; miss/error preserves sweep. */
int messiah_collision_edge(MessiahCollisionSweep *sweep,const float a[3],
    const float b[3],const float normal[3]);
/* Full polygon boundary: vertex i followed by edge i->next, wrapping last
 * edge. Positive body radius/scale; explicit broad sphere and response scale.
 * Returns 1/0/-1; commits tentative query/contact only if successful with hit.
 * Face interior is tested separately by the original caller. */
int messiah_collision_boundary(MessiahCollisionSweep *sweep,MessiahCollisionFace *face,
    uint32_t object,int special,const float vertices[4][3],unsigned corners,
    const float normal[3],const float center[3],float sphere_radius,float response_scale);
typedef struct {
    uint32_t material,object,owner; /* Explicit caller tokens, not pointers. */
} MessiahCollisionAssociation;
/* Original moving-sphere polygon dispatch after material filtering: face first,
 * boundary also tested when mode!=0, then association updated on either hit.
 * Unlike face metadata, association describes the most recent winning polygon.
 * Returns 1/0/-1; all three states preserved on miss/error. Mode0 ignores sphere
 * and response scale. Alternate original ray/line path is not implemented here. */
int messiah_collision_polygon_contact(MessiahCollisionSweep *sweep,
    MessiahCollisionFace *face,MessiahCollisionAssociation *association,
    const MessiahCollisionAssociation *candidate,int special,uint8_t mode,
    const uint8_t metadata[68],const float vertices[4][3],unsigned corners,
    const float normal[3],const float center[3],float sphere_radius,float response_scale);
/* Optional actor motion record plus response-loop scratch. Initialize projected
   to zero once per movement call; retain it between response iterations. */
typedef struct {
    float direction[3],scale;
    double projected[3];
} MessiahCollisionMotion;
int messiah_collision_response_motion(MessiahCollisionSweep *sweep,
    unsigned iterations_left,uint32_t *flags,MessiahCollisionMotion *motion);

/* One original response iteration without optional auxiliary motion record.
 * Positive scale and remaining iteration count required, fraction in [0,1].
 * Updates start/end/direction/scale and ORs original slope flags. Last iteration
 * stops at adjusted start. Fraction==1 returns 0 unchanged. Returns 1 response,
 * -1 invalid/unrepresentable; errors preserve sweep/flags. No new scene query. */
int messiah_collision_response_step(MessiahCollisionSweep *sweep,
    unsigned iterations_left,uint32_t *flags);
typedef struct {
    MessiahCollisionSweep sweep;
    MessiahCollisionFace face;
    MessiahCollisionAssociation association;
    float position[3];
    uint32_t flags,material_flags,queries,contacts;
} MessiahCollisionMove;
/* Callback executes one world query and supplies the material/owner flag bits
 * to accumulate on hit. Return 1 hit, 0 miss, negative error; no pointers from
 * original runtime are passed. Context side effects are caller-managed. */
typedef int (*MessiahCollisionMoveQuery)(void *context,const float center[3],float radius,
    MessiahCollisionSweep *sweep,MessiahCollisionFace *face,
    MessiahCollisionAssociation *association,uint32_t *material_flags);
/* Original bounded static-world loop, no cache/dynamic object preprocessing. Input sweep start/end/radius/lower and flags; initializes
 * direction/scale and output counters. Nonnegative radius, positive iteration limit.
 * 0 success, negative callback/input error; errors preserve entire state. */
/* Original optional four-float input, copied verbatim without normalization.
 * Null uses end-start. Scale zero returns start without querying even when
 * end differs. Caller may supply a direction independent of the endpoint. */
typedef struct {
    float direction[3],scale;
} MessiahCollisionDirection;
int messiah_collision_move_prepared(MessiahCollisionMove *state,unsigned iterations,
    MessiahCollisionMoveQuery query,void *context,MessiahCollisionMotion *motion,
    const MessiahCollisionDirection *initial);
/* Actor auxiliary variant. Scratch is reset once per nonzero movement; the
 * supplied direction/scale record is retained and updated as in the original.
 * Errors preserve both movement and auxiliary state. */
int messiah_collision_move_motion(MessiahCollisionMove *state,unsigned iterations,
    MessiahCollisionMoveQuery query,void *context,MessiahCollisionMotion *motion);
int messiah_collision_move(MessiahCollisionMove *state,unsigned iterations,
    MessiahCollisionMoveQuery query,void *context);
#endif
