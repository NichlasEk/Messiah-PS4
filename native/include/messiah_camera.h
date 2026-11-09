#ifndef MESSIAH_CAMERA_H
#define MESSIAH_CAMERA_H
#include <stdint.h>
#include <stddef.h>
/* Script-visible camera properties on the shared update context (5ce300),
 * separate from an actor. Zero initialization marks properties unavailable;
 * it does not assert original camera defaults or create a view transform. */
typedef struct {
    float ground_clearance;
    uint32_t valid;
    float distance,angle,current_distance,current_angle;
    float target_distance,target_angle,current_target_distance,current_target_angle;
} MessiahCameraState;
enum { MESSIAH_CAMERA_GROUND_CLEARANCE=1, MESSIAH_CAMERA_PAIR=2,
    MESSIAH_CAMERA_CURRENT_PAIR=4, MESSIAH_CAMERA_TARGET_PAIR=8,
    MESSIAH_CAMERA_CURRENT_TARGET_PAIR=16 };
/* Explicit original global controls:4f89d8,7fdd80,7fdb18. These are not inferred
 * from camera fields; the eventual frame/input host owns them. */
typedef struct {
    uint8_t interpolate;
    uint32_t override_enabled;
    float override_distance;
} MessiahCameraControls;
/* Original type38 writes a float without clamping, including nonfinite values. */
int messiah_camera_ground_clearance(MessiahCameraState *camera,float value);
/* Type15 Camera / type16 Target. Writes desired pair, also current pair when
 * interpolation is disabled. Camera updates enabled nonzero ordered override.
 * No smoothing step or view transform is performed here. */
int messiah_camera_pair(MessiahCameraState *camera,MessiahCameraControls *controls,
    uint8_t type,float distance,float angle);
typedef struct {
    float reference[3],position[3],target[3],ground_clearance;
} MessiahCameraFollow;
/* Ordinary actor-follow branch4c0890..4c0a0f only. Actor position18,
 * orientation78 (translation ignored), unsigned height19c; camera Euler94
 * and CURRENT camera/target pairs. Angles in the pairs are vertical offsets,
 * not Euler angles. Caller selects the ordinary branch; no special-source
 * selection, common tail, collision, smoothing or frame lifecycle here.
 * Finite used inputs/results required; atomic output, alias supported. */
int messiah_camera_actor_follow(const float position[3],const float orientation[12],
    uint16_t height,const float euler[3],const MessiahCameraState *properties,
    MessiahCameraFollow *out);
/* Linked source4c07fb..4c0881 after caller selects first matching type48
 * actor. Transform(-400,500,-500) as point by linked actor78, target actor18
 * plus200Y. Reference and ground clearance retain previous values. */
int messiah_camera_actor_linked(const float position[3],const float linked_matrix[12],
    MessiahCameraFollow *state);
/* Fixed source4bfafc..4bfbaa: source9c transforms offset7fddbc into
 * reference/position and offset+(0,0,500) into target; clearance becomes0. */
int messiah_camera_fixed_source(const float offset[3],const float source[12],
    MessiahCameraFollow *out);
/* Nonnegative source without7fddc8,4bfe5b..4c004f target math. Euler94
 * in4096 units, yaw717c70 in radians, reference actor48, height delta from
 * selected attached type81 Y minus actorY. Returns desired angle1b0 too.
 * Does not select attached actor or build projection/planes. Atomic outputs. */
int messiah_camera_detached_source(const float reference[3],float actor_y,float attached_y,
    const float euler[3],float yaw,MessiahCameraFollow *out,float *desired_angle);
/* Negative mode with7fddb8 set, player header160 bit400000 clear, after optional
 * player alignment. Original4c045c..4c063d. Uses actor18 rather than actor48,
 * fixed desired angle10, zero clearance. Omits diagnostic4248f0 only. */
int messiah_camera_locked_source(const float position[3],const float euler[3],float yaw,
    MessiahCameraFollow *out,float *desired_angle);
/*4c0071..4c00b2: middle angle from4210c0(player matrix78), converted to
 * engine units after float rounding; EulerX/Z=0 and yaw717c70=0. Only matrix
 * fields0/6/8 affect used result. Finite used inputs, atomic outputs. */
int messiah_camera_align_player(const float matrix[12],float euler[3],float *yaw);
/* Player-scene ray42b0d0: radius0/mode0/iterations1. Flags in/out; normal
 * is original post-query5b1994. Callback owns collision carry/side effects. */
typedef int (*MessiahCameraGroundRay)(void *context,const float start[3],const float end[3],
    uint32_t *flags,float normal[3]);
typedef struct {
    float camera_position[3],player_position[3],player_height;
    float player_reference[3],reference[3],orientation[12];
} MessiahCameraGroundSource;
/*4c00cf..4c0451: probe current camera +/-50Y; on miss probe player18+1b0
 * down100. Hit builds unnormalized frame, miss uses player matrix. Desired
 * position=player48; target=position-10*frameZ; reference=caller48, angle20.
 * Atomic outputs; external ray side effects cannot be rolled back here. */
int messiah_camera_ground_source(const MessiahCameraGroundSource *source,
    MessiahCameraGroundRay ray,void *context,MessiahCameraFollow *out,float *desired_angle);



typedef struct { float angles[3],factor; } MessiahCameraOrbit;
/* Common camera tail4bfbd5..4bfbdd: decay residual global7fdde8 angles and
 * rotate desired position around actor. Bypass is OR of7fddb8/b4/b0.
 * player_flags is current player+8; response is global7fdde4. factor represents
 * sticky7fdd88, written only in the non20000, nonzero-angle branch.
 * Does not run remaining tail (debug movement, player selection445000).
 * Finite used inputs/results required; disjoint mutable outputs, atomic errors. */
int messiah_camera_orbit(const float actor_position[3],uint32_t player_flags,
    float response,uint8_t bypass,MessiahCameraOrbit *orbit,float desired_position[3]);
/* Prepared48-byte camera path key (4783a0), not a file-format loader.
 * Incoming/outgoing tangents are already prepared by the original loader. */
typedef struct {
    int32_t time;float ease_out,ease_in,position[3],incoming[3],outgoing[3];
} MessiahCameraKey;
/* First interval start<=time<end; outside all intervals returns LAST key,
 * including time before the first key. Single key ignores time. No inferred
 * tangent generation. Nonfinite used math fails; output atomic/alias-safe. */
int messiah_camera_path_sample(const MessiahCameraKey *keys,size_t count,float time,float out[3]);
/* Original420820: origin(camera40), target64, up88 -> view at camera b0.
 * Row-major3x3 followed by translation. Preserves zero/parallel degeneracy;
 * does not invent a fallback axis. Finite inputs/results required, 0/-1;
 * staged output supports aliasing and remains unchanged on failure.
 * Does not choose/follow a game target, smooth motion or build camera planes. */
int messiah_camera_view(const float origin[3],const float target[3],
    const float up[3],float view[12]);
/* Original481250 world planes camera e0..120, from angular fields a0/a4,
 * view b0 and origin40. Preserves fifth-plane offset through origin (does not
 * apply local near offset -4). Finite inputs/results required; 0/-1, staged
 * output and alias support. Does not update original local-plane scratch or
 * choose camera angles; host supplies actual current camera state. */
int messiah_camera_planes(float angle_x,float angle_y,const float view[12],
    const float origin[3],float planes[5][4]);
typedef struct { float angle_x,angle_y,scale,inverse_scale; } MessiahCameraProjection;
/* Original420ed0 output camera a0..ac from input angular field and signed
 * camera10/14 dimensions. Positive dimensions and finite input/results required;
 * zero/nonfinite scale and angles outside x87 tangent range rejected. 0/-1, output preserved on error. Does not
 * update a view matrix or select the original global4f74e0 input angle. */
int messiah_camera_projection(float angle_y,int32_t width,int32_t height,
    MessiahCameraProjection *out);
/* Original4befff..4bf09f and43ec40: update all four current script properties
 * toward desired properties using float(speed*8) divisor (camera1a0).
 * Zero/NaN divisor preserves values, no clamping of negative/infinite divisor.
 * All desired/current pair validity bits required; 0 applied/no-op,-1 unknown.
 * Caller selects original non-snap branch. No motion/collision/VM scheduling. */
int messiah_camera_interpolate_properties(MessiahCameraState *camera,float speed);
/* Explicit globals used by449c70(actor,-1,request) and493a90. fixed_source
 * is an opaque32-bit identity, never a host pointer. selection is4f74ec. */
typedef struct {
    int32_t mode,request,selection;uint32_t fixed_source;
    float euler[3],desired_angle,field1c4;
} MessiahCameraModeState;
typedef struct {
    uint8_t fixed_smoothing,hold,special,alternative,gate5d25e0;
    uint8_t player_present,player_category,audio_available;
    float restore_angle,restore_field1c4;
} MessiahCameraModeControls;
/* Type60 calls this only when current mode>=0. Models complete449c70 -1
 * path and493a90, returning sound6 request for explicit audio service.
 * Copies original raw float values; no inferred defaults. Other449c70 modes
 * are not represented. Outputs atomic; 0 success,-1 invalid pointers. */
int messiah_camera_mode_previous(MessiahCameraModeState *state,
    const MessiahCameraModeControls *controls,int32_t request,uint8_t *sound6);
typedef struct { float position[3],target[3]; } MessiahCameraMotion;
typedef struct {
    float time,previous_time,end,step;uint32_t flags,active;
    MessiahCameraMotion saved;
} MessiahCameraTimeline;
/* Activation45d97a..45da5f after scene/mode/record selection: bounds are
 * record18/1c (position) and38/3c (target), not inferred from key counts.
 * Saves explicitly supplied main camera4fd7ec/4fd810; resets flags0, step1,
 * time/previous=min(starts), end=max(ends), active1. Atomic finite inputs. */
int messiah_camera_timeline_begin(const float position_bounds[2],const float target_bounds[2],
    const MessiahCameraMotion *main_camera,MessiahCameraTimeline *timeline);
/* Original450bd0: selector1 changes flags using mode8/24/26/23;
 * selector2 sets step from signed mode * original float .001. Other cases no-op. */
int messiah_camera_timeline_control(MessiahCameraTimeline *timeline,
    int32_t selector,int32_t mode,uint32_t value);
typedef struct {
    const MessiahCameraKey *position_keys,*target_keys;size_t position_count,target_count;
    MessiahCameraMotion fixed;
} MessiahCameraTracks;
/*4c0648..4c0771: NULL tracks clears active only; zero counts use fixed
 * vectors. Expiry time>end clears active, optionally restores saved motion,
 * but STILL samples desired values and advances time. Flag1 snaps current;
 * flag2 suppresses expiry restore. Omits diagnostic print only. Prepared keys
 * borrowed for this call. Mutable outputs disjoint, all atomic on errors. */
int messiah_camera_timeline_step(MessiahCameraTimeline *timeline,const MessiahCameraTracks *tracks,
    MessiahCameraMotion *current,MessiahCameraMotion *desired);

typedef struct {
    uint32_t interpolate,fixed_source,special_mode,special_flags,fixed_smoothing;
    uint32_t actor_present,actor_flags;
    float threshold_scale,threshold_time;
} MessiahCameraMotionControls;
/* Original4bedff..4befa6, AFTER camera collision resolves desired_position.
 * Controls map to4f89d8,7fddc8 presence,7fddb0,7fdd5c,7fddb8,715398 presence/
 * actor08,5b1968/5b1934. reference_position is camera34; desired_target camera70.
 * Updates camera40/64 and returns original snap flag used by later property
 * smoothing. Finite vectors/threshold inputs required; 0/-1, atomic outputs.
 * Does not select a target, run collisions or apply final camera translation. */
int messiah_camera_motion_step(MessiahCameraMotion *motion,
    const float desired_position[3],const float desired_target[3],
    const float reference_position[3],const MessiahCameraMotionControls *controls,
    uint8_t *snapped);
/* Ray service for original camera clearance. All-scene radius0/mode0
 * query with caller-owned material query kind; flags are in/out and persist between the two calls. Return0 success.
 * Response must be populated even on miss. Callback side effects are owned by
 * caller; a failed second call cannot undo them. */
typedef int (*MessiahCameraRay)(void *context,const float start[3],const float end[3],
    float response[3],uint32_t *flags);
/* Original4beca1..4bedff regular clearance branch. Zero clearance skips only
 * when skip_zero (global5d2574) is set. First miss preserves desired position;
 * first hit triggers reverse ray, then subtracts5 from response Y regardless
 * of second hit. Finite input/response required; outputs atomic on failure.
 * Does not select the negative camera-mode alternative collision branch. */
int messiah_camera_clearance(const float desired[3],float clearance,uint8_t skip_zero,
    MessiahCameraRay ray,void *context,float corrected[3],uint32_t *flags);
typedef struct {
    float position[3],direction[3],scale,fraction;
    uint32_t flags;
} MessiahCameraObstacleContact;
/* All-scene sphere query: radius5,mode1,iterations1,initial flags0. Material kind comes from world state.
 * Supply the original post-query direction/scale/fraction, including sticky
 * query state where applicable; no inferred values on a zero-length query. */
typedef int (*MessiahCameraObstacleSweep)(void *context,const float start[3],
    const float end[3],MessiahCameraObstacleContact *contact);
/* Original4bf35d..4bf47b followed by regular clearance. Caller selects negative
 * camera mode with all three special controls7fddb8/b4/b0 clear. Offset is
 * global7fdd8c vector; reference camera34; current_target camera64. Sphere
 * response can shift current target before the regular vertical rays.
 * Finite data required; all outputs preserved on failure. No live mode choice,
 * target selection or collision query state ownership is implied. */
int messiah_camera_obstacle_clearance(const float desired[3],const float reference[3],
    const float offset[3],const float current_target[3],float clearance,uint8_t skip_zero,
    MessiahCameraObstacleSweep sweep,MessiahCameraRay ray,void *context,
    float corrected[3],float adjusted_target[3],uint32_t *flags);


/* Original4bec3d..4bec7f position overrides; diagnostic715350 bypasses both.
 * Secondary7fdda8 wins over primary7fdda4. Only the winning vector must be
 * finite. Disabled vectors may be NULL. Destination preserved on failure. */
int messiah_camera_position_override(float desired[3],uint8_t diagnostic,
    uint8_t primary_enabled,const float primary[3],
    uint8_t secondary_enabled,const float secondary[3]);

typedef struct {
    float position[3];
    uint8_t enabled;
} MessiahCameraPositionLock;
/* Original4befa6..4beff0. Debug gate off leaves request pending. On toggle,
 * consume request; disabling preserves saved position, enabling captures current
 * camera40 (after motion, before translation). Atomic on invalid capture. */
int messiah_camera_position_lock_toggle(MessiahCameraPositionLock *lock,
    uint8_t debug_enabled,uint8_t *request,const float current[3]);

#endif
