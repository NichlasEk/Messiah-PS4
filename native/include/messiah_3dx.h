#ifndef MESSIAH_3DX_H
#define MESSIAH_3DX_H
#include "messiah_camera.h"
#include <stddef.h>
#include <stdint.h>
#include "messiah_trigger.h"

typedef struct {
    char name[17];
    float position[3], matrix[9];
    uint32_t vertices, triangles, quads;
    size_t vertex_offset, triangle_offset, quad_offset;
    size_t object_offset;
} MessiahMesh;
typedef struct {
    char name[21];
    uint16_t width, height, bits;
    int32_t palette;
    uint8_t kind, external;
    size_t external_offset, external_size, pixel_offset, pixel_size;
    uint16_t properties;
} MessiahTexture;
typedef struct {
    const uint8_t *data;
    size_t size, geometry_end, palette_offset;
    uint32_t mesh_count, texture_count, palette_count;
    MessiahMesh *meshes;
    MessiahTexture *textures;
} Messiah3dx;
/* Caller owns immutable data and descriptor arrays for the lifetime of the view.
   Arrays need capacities >= header u16(+2) / u16(+16). Failure invalidates output
   and may partially fill arrays. Shared geometry is explicitly unsupported. */
int messiah_3dx_open(Messiah3dx *out, const void *data, size_t size,
                    MessiahMesh *meshes, size_t mesh_capacity,
                    MessiahTexture *textures, size_t texture_capacity);
/* First 3DX section, 152 bytes per portal. IDs refer to SCN IDs, not array indices. */
typedef struct {
    float vertices[4][3],planes[5][4];
    int16_t destination,object_id;
} Messiah3dxPortal;
int messiah_3dx_portal(const Messiah3dx *scene,size_t index,Messiah3dxPortal *out);
/* Direct camera room, full-viewport proximity branch of 421550. A zero result
 * still permits visibility through the separately clipped portal polygon. */
int messiah_3dx_portal_near_view(const Messiah3dxPortal *,const float origin[3],const float view[12],float scale);
int messiah_3dx_portal_visible(const Messiah3dxPortal *,const float origin[3],const float view[12],
    float scale,int width,int height);
/* 421360..42148e camera segment test. Returns 1 on crossing, 0 outside. */
int messiah_3dx_portal_crossed(const Messiah3dxPortal *,const float current[3],const float previous[3]);
/* Actor segment predicate from 422710..4228d0, including the aperture boundary. */
int messiah_3dx_body_crossed(const Messiah3dxPortal *,const float current[3],const float previous[3]);
int messiah_3dx_vertex(const Messiah3dx *view, uint32_t mesh, uint32_t vertex,
                       float local[3], double world[3]);
/* Initial object render exclusion at original47ae2e: flags+cc &0x8008.
 * 1 permits drawing, 0 excludes it, -1 invalid span. This is only the static
 * exclusion gate, not runtime visibility/frustum/scheduler selection.
 * Collision geometry remains available regardless of this gate. */
int messiah_3dx_mesh_drawable(const Messiah3dx *view, uint32_t mesh);
int messiah_3dx_polygon(const Messiah3dx *view, uint32_t mesh, int quad,
                        uint32_t polygon, uint16_t indices[4], float uv[8], int32_t *material);
typedef struct {
    uint32_t corners;
    uint16_t indices[4];
    float vertices[4][3],normal[3];
    int32_t material;
} Messiah3dxCollisionPolygon;
/* Resolve an object-tree leaf: triangles first, then quads. Returns original
 * local-space vertices and stored normal, not a reconstructed render normal.
 * Transform/contact testing is caller work. Failure leaves output unchanged. */
int messiah_3dx_collision_polygon(const Messiah3dx *view,uint32_t mesh,uint16_t leaf,
                                 Messiah3dxCollisionPolygon *out);
/* Prepare collision vertices/normal using the serialized initial object pose.
 * Flag 0x200000 uses object translation; otherwise the original affine matrix.
 * Moving objects require runtime pose updates; this does not simulate them.
 * Failure preserves output. */
int messiah_3dx_collision_prepare(const Messiah3dx *view,uint32_t mesh,uint16_t leaf,
                                 Messiah3dxCollisionPolygon *out);
/* Serialized sphere-tree span. Ordinal 0=scene, mesh+1=object tree. Requires
 * successfully opened immutable view. No original pointers are followed.
 * Does not validate node contents; pass span to messiah_collision_tree_load. */
int messiah_3dx_collision_tree(const Messiah3dx *view,uint32_t ordinal,
                              const uint8_t **data,size_t *size);
/* Original world-to-object broad-phase sphere conversion at initial pose.
 * Subtracts position, then applies transposed orientation unless flag 0x200000.
 * Radius is unchanged, including for non-orthonormal matrices, as in original.
 * Returns 0 or -1; failure leaves outputs unchanged. */
int messiah_3dx_collision_local_sphere(const Messiah3dx *view,uint32_t mesh,
    const float world_center[3],float world_radius,float local_center[3],float *local_radius);
typedef struct {
    size_t record_offset,record_size,frames_offset,channels_offset,linked_mesh;
    uint16_t keyframe_count,channel_count,animation_id,last_keyframe;
    uint8_t state,mode,first_segment,last_segment;
    uint16_t frame;
} Messiah3dxObjectAnimation;
/* Original41db90 object e4 resource binding and initial field changes. Returns1
 * for a mesh without animation (output unchanged),0 success,-1 invalid data,
 * -2 budget exhaustion. Spans borrow immutable view data; no pointer relocation
 * or animation playback. Mesh/track references are validated before publication. */
int messiah_3dx_object_animation(const Messiah3dx *view,size_t mesh,size_t budget,
    Messiah3dxObjectAnimation *out);
/* Header metadata used by scene startup481091..4810c1. Caller chooses the
 * active scene/set first. 0: finite point, 1: X=-1 sentinel (output unchanged),
 * -1: truncated/nonfinite input. Does not validate full geometry or select a
 * scene entry. A zero X is a valid position. */
int messiah_3dx_spawn_point(const void *header,size_t size,float point[3]);
typedef struct {
    size_t record_offset,mesh,auxiliary_offset,payload_offset,payload_size,next;
    uint16_t flags;
    int16_t object_id;
    uint8_t active;
} Messiah3dxTrigger;
/* Original41d1e0 trigger loading/link resolution. Borrowed spans into immutable
 * opened view; mesh and next use SIZE_MAX when absent. Active flags follow
 * original0x40/0x2000/0x2bf gates; signed-negative object IDs have no mesh.
 * First matching object+0xd0 ID wins. Missing required reference returns -1
 * instead of the original null dereference. Budget bounds scans. Outputs are
 * unchanged on failure: -1 invalid/missing reference, -2 exhausted budget.
 * This exposes data, not execution of trigger scripts or animation records. */
int messiah_3dx_trigger(const Messiah3dx *view,size_t index,size_t budget,
    Messiah3dxTrigger *out);
/* Geometry used by43f720, resolved from original41d1e0 resource spans.
 * kind0: plane trigger with absent geometry;1:sphere;2:five planes.
 * Immutable initial data only; dynamic trigger changes are separate. */
typedef struct {
    uint32_t kind;
    float position[3],radius,planes[5][4];
} Messiah3dxTriggerGeometry;
/* Same bounded link validation as messiah_3dx_trigger. Finite coordinates/planes;
 * sphere radius preserves nonfinite original values (some real records use NaN).
 * Failure preserves output; an unresolved nonzero resource is not empty. */
int messiah_3dx_trigger_geometry(const Messiah3dx *view,size_t index,size_t budget,
    Messiah3dxTriggerGeometry *out);
/* Original41d310 camera list, header1a records of16 bytes. Resolves preceding
 * trigger payloads and header18 metadata; preserves original sequential order.
 * Caller owns points. Both points and count stay unchanged on failure.
 * -1 invalid/nonfinite data; -2 capacity or traversal budget exhausted. */
int messiah_3dx_camera_points(const Messiah3dx *view,MessiahTriggerCameraPoint *points,
    size_t capacity,size_t *count,size_t budget);
typedef struct {
    uint8_t name[16];float position_bounds[2],target_bounds[2];
    MessiahCameraTracks tracks;
} MessiahCameraSequence;
/* Original45d850 name selection, default C locale (ASCII case folding).
 * Optional NUL-terminated name is bounded by name_size; NULL uses index.
 * First match wins; missing name retains supplied index. Selected index must
 * be in range. Atomic outputs; -1 invalid input/index, -2 search budget.
 * No script mutation/free, scene ownership or mode transition. */
int messiah_camera_sequence_select(const MessiahCameraSequence *sequences,size_t count,
    const uint8_t *name,size_t name_size,size_t budget,size_t *index,uint8_t *matched);
/* Original41d380: header1c sequences80, header1e prepared keys48. Serialized
 * pointer slots are presence markers; key runs are packed position then target
 * per sequence, ignoring marker numeric values. Caller owns disjoint arrays;
 * tracks borrow returned keys. Counts/arrays unchanged on failure. 0/-1/-2
 * invalid/budget or capacity. Input view from3dx_open. No tangent regeneration. */
int messiah_3dx_camera_sequences(const Messiah3dx *view,MessiahCameraSequence *sequences,
    size_t sequence_capacity,MessiahCameraKey *keys,size_t key_capacity,
    size_t *sequence_count,size_t *key_count,size_t budget);


typedef struct {
    size_t record_offset,mesh,next;
    uint32_t serialized_reference;
    uint16_t selector,object_id;
    uint8_t lookup;
} Messiah3dxBinding;
/* Header+22 counts 152-byte records immediately after the 128-byte header.
 * Original41d0e0 links these;41d160 resolves record+142 against object+208
 * only when both word+140 and word+142 differ from65535. Missing match is a
 * valid absent mesh, unlike trigger references. Skipped lookup preserves the
 * opaque serialized word+144, never treated as a native pointer. Semantic
 * meaning of the remainder of each record is not decoded. 0 success,
 * -1 invalid, -2 budget; output unchanged on failure. */
int messiah_3dx_binding(const Messiah3dx *view,size_t index,size_t budget,
    Messiah3dxBinding *out);
typedef struct { size_t record_offset,first;uint16_t count,flags; } Messiah3dxGroup;
typedef struct { size_t record_offset,links_offset,auxiliary_offset,group;uint8_t links; } Messiah3dxGroupNode;
/* Original41d4f0 group loading. Header36 groups of16B, header38 total28B nodes;
 * groups are followed by each group's node block then each node's u32 global
 * node indices and optional280B data (group.flags&1). Cycles are permitted.
 * Validates aggregate count and references before writing either output array.
 * Requires opened immutable view;0 success,-1 invalid,-2 capacity/budget.
 * Output arrays must be disjoint from each other and the immutable input.
 * Budget counts groups,nodes,links on each of the two passes. No execution. */
int messiah_3dx_groups(const Messiah3dx *view,Messiah3dxGroup *groups,size_t group_capacity,
    Messiah3dxGroupNode *nodes,size_t node_capacity,size_t budget);
int messiah_3dx_group_link(const Messiah3dx *view,const Messiah3dxGroupNode *node,
    size_t index,size_t *target);
typedef struct {
    size_t header_offset,cells_offset,count;
    float origin[3];
    uint32_t parameter,dimensions[3];
} Messiah3dxGrid;
/* Original41d650: optional32B header, then dimension product *4 cell bytes.
 * Headerword12 is the signed integer cell size used by46b630; spatial
 * ordering is x fastest, then y, then z. Cell channel semantics remain separate. Serialized+28 is never a pointer.
 * 0 success,1 absent,-1 malformed,-2 group-scan budget exhausted. Output
 * unchanged unless success. Cell accessor returns opaque u32 by flat index. */
int messiah_3dx_grid(const Messiah3dx *view,size_t budget,Messiah3dxGrid *out);
int messiah_3dx_grid_cell(const Messiah3dx *view,const Messiah3dxGrid *grid,
    size_t index,uint32_t *out);
typedef struct { size_t base;int32_t cell[3];long double fraction[3]; } Messiah3dxGridPosition;
/* Original46b630..46b855 coordinate preparation. parameter is signed-positive
 * cell size; dimensions >=2. Negative relative coordinates clamp0. Upper
 * boundary selects dimension-2 with fraction0, exactly as original. x fastest,
 * then y, then z. Extended fractions retained for subsequent interpolation.
 * 0 success,-1 invalid/unsafe coordinates; output unchanged on failure. */
int messiah_3dx_grid_position(const Messiah3dxGrid *grid,const float position[3],
    Messiah3dxGridPosition *out);
/* Original46b630..46bd6c: sample the first three cell bytes. Each XY plane
 * is quantized to a byte before Z interpolation. Excludes channel gains,
 * dynamic contributions and final saturation. 0 success,-1 invalid input;
 * output unchanged on failure. */
int messiah_3dx_grid_sample(const Messiah3dx *view,const Messiah3dxGrid *grid,
    const float position[3],float out[3]);
typedef struct {
    float gain[3],contribution[3],maximum,last_below_maximum;
} Messiah3dxLightState;
/* Service corresponding to original4ce3c0(context,0,position,out,radius).
 * Return0 on success. External service effects must be staged by the caller. */
typedef int (*Messiah3dxLightRefresh)(void *context,const float position[3],
    float radius,float contribution[3]);
/* Full46b630 arithmetic with explicit globals and optional dynamic service.
 * refresh!=0 requires service; otherwise cached contribution is still added.
 * Excess above255 is subtracted from other channels in original order; no
 * lower clamp. last_below_maximum compares against maximum, not itself.
 * 0 success,-1 invalid input/service failure. State/output commit on success. */
int messiah_3dx_grid_light(const Messiah3dx *view,const Messiah3dxGrid *grid,
    const float position[3],float radius,int refresh,Messiah3dxLightRefresh service,
    void *context,Messiah3dxLightState *state,float out[3]);
#endif
