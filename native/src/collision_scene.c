#include "messiah_scene_collision.h"
#include "messiah_camera.h"
#include <string.h>
#include <math.h>

static int scene_object_query(const Messiah3dx *view,uint32_t mesh,uint32_t object,
    const float local_center[3],float local_radius,int32_t query_kind,uint8_t mode,
    MessiahCollisionWorkspace *workspace,size_t node_budget,size_t face_budget,
    MessiahCollisionSweep *sweep,MessiahCollisionFace *face,
    const MessiahSceneContactQuery *query,MessiahCollisionAssociation *association) {
    const uint8_t *tree;
    size_t size,count,consumed,candidates;
    int result,hit=0;
    MessiahCollisionSweep tentative;
    MessiahCollisionFace contact;
    MessiahCollisionAssociation tokens={0};
    if (!view || mesh>=view->mesh_count || !workspace || !sweep || !face ||
        !local_center || !isfinite(local_radius) || local_radius<0) return -1;
    for (unsigned i=0;i<3;++i) if (!isfinite(local_center[i])) return -1;
    if (messiah_3dx_collision_tree(view,mesh+1,&tree,&size)) return -1;
    result=messiah_collision_tree_load(tree,size,workspace->nodes,workspace->node_capacity,&count,&consumed);
    if (result) return result;
    if (!count) return 0;
    result=messiah_collision_candidates(workspace->nodes,count,0,local_center,local_radius,
        workspace->candidates,workspace->candidate_capacity,workspace->stack,
        workspace->stack_capacity,node_budget,&candidates);
    if (result) return result;
    if (candidates>face_budget) return -2;
    tentative=*sweep; contact=*face;if (association) tokens=*association;
    for (size_t i=0;i<candidates;++i) {
        result=query?messiah_scene_polygon_contact(view,mesh,workspace->candidates[i],query,&tentative,&contact,&tokens):
            messiah_scene_material_face(view,mesh,workspace->candidates[i],object,query_kind,mode,&tentative,&contact);
        if (result<0) return result;
        if (result) hit=1;
    }
    if (hit) { *sweep=tentative; *face=contact;if (association) *association=tokens; }
    return hit;
}

int messiah_scene_material_face(const Messiah3dx *view,uint32_t mesh,uint16_t leaf,
    uint32_t object,int32_t query_kind,uint8_t mode,
    MessiahCollisionSweep *sweep,MessiahCollisionFace *face) {
    Messiah3dxCollisionPolygon polygon;
    if (!sweep || !face || messiah_3dx_collision_polygon(view,mesh,leaf,&polygon) ||
        !view->textures || polygon.material<0 || (uint32_t)polygon.material>=view->texture_count) return -1;
    if (!messiah_collision_material_allows(view->textures[polygon.material].properties,query_kind,mode)) return 0;
    return messiah_scene_face(view,mesh,leaf,object,sweep,face);
}

int messiah_scene_face(const Messiah3dx *view,uint32_t mesh,uint16_t leaf,
    uint32_t object,MessiahCollisionSweep *sweep,MessiahCollisionFace *face) {
    Messiah3dxCollisionPolygon polygon;
    const MessiahMesh *m;
    uint8_t metadata[68]={0};
    const uint8_t *record,*special;
    if (!sweep || !face || messiah_3dx_collision_prepare(view,mesh,leaf,&polygon)) return -1;
    m=&view->meshes[mesh];
    /* prepare validated object and selected polygon spans. */
    if (polygon.corners==4) {
        record=view->data+m->quad_offset+((size_t)leaf-m->triangles)*68;
        memcpy(metadata,record,68);
    } else {
        record=view->data+m->triangle_offset+(size_t)leaf*55;
        memcpy(metadata,record,6);
        metadata[6]=metadata[7]=255;
        memcpy(metadata+56,record+43,12);
    }
    special=view->data+m->object_offset+0xe4;
    return messiah_collision_face(sweep,face,object,
        special[0] || special[1] || special[2] || special[3],metadata,
        polygon.vertices,polygon.corners,polygon.normal);
}

static int scene_query(const Messiah3dx *view,const float world_center[3],
    float world_radius,int32_t query_kind,uint8_t mode,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    size_t node_budget,size_t object_budget,size_t face_budget,
    MessiahCollisionSweep *sweep,MessiahCollisionFace *face,
    const MessiahSceneContactQuery *query,MessiahCollisionAssociation *association) {
    const uint8_t *tree;
    size_t size,count,consumed,candidates;
    int result,hit=0;
    MessiahCollisionSweep tentative;
    MessiahCollisionFace contact;
    MessiahCollisionAssociation tokens={0};
    if (!view || !view->data || !view->meshes || !world_center ||
        !isfinite(world_radius) || world_radius<0 || !scene_workspace ||
        !object_workspace || scene_workspace==object_workspace || !sweep || !face) return -1;
    for (unsigned i=0;i<3;++i) if (!isfinite(world_center[i])) return -1;
    if (messiah_3dx_collision_tree(view,0,&tree,&size)) return -1;
    result=messiah_collision_tree_load(tree,size,scene_workspace->nodes,
        scene_workspace->node_capacity,&count,&consumed);
    if (result) return result;
    if (!count) return 0;
    result=messiah_collision_candidates(scene_workspace->nodes,count,0,world_center,world_radius,
        scene_workspace->candidates,scene_workspace->candidate_capacity,scene_workspace->stack,
        scene_workspace->stack_capacity,node_budget,&candidates);
    if (result) return result;
    if (candidates>object_budget) return -2;
    tentative=*sweep;contact=*face;if (association) tokens=*association;
    while (candidates) {
        uint32_t mesh=scene_workspace->candidates[--candidates],flags;
        size_t offset;
        const uint8_t *p;
        float center[3],radius;
        if (mesh>=view->mesh_count) return -1;
        offset=view->meshes[mesh].object_offset;
        if (offset>view->size || view->size-offset<248) return -1;
        p=view->data+offset+204;
        flags=(uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
        if (flags&UINT32_C(0x4200)) continue;
        if (messiah_3dx_collision_local_sphere(view,mesh,world_center,world_radius,center,&radius)) return -1;
        result=scene_object_query(view,mesh,mesh+1,center,radius,query_kind,mode,
            object_workspace,node_budget,face_budget,&tentative,&contact,query,query?&tokens:NULL);
        if (result<0) return result;
        if (result) hit=1;
    }
    if (hit) { *sweep=tentative;*face=contact;if (association) *association=tokens; }
    return hit;
}

int messiah_scene_object_faces(const Messiah3dx *view,uint32_t mesh,uint32_t object,
    const float local_center[3],float local_radius,int32_t query_kind,uint8_t mode,
    MessiahCollisionWorkspace *workspace,size_t node_budget,size_t face_budget,
    MessiahCollisionSweep *sweep,MessiahCollisionFace *face) {
    return scene_object_query(view,mesh,object,local_center,local_radius,query_kind,mode,
        workspace,node_budget,face_budget,sweep,face,NULL,NULL);
}

int messiah_scene_faces(const Messiah3dx *view,const float world_center[3],
    float world_radius,int32_t query_kind,uint8_t mode,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    size_t node_budget,size_t object_budget,size_t face_budget,
    MessiahCollisionSweep *sweep,MessiahCollisionFace *face) {
    return scene_query(view,world_center,world_radius,query_kind,mode,scene_workspace,
        object_workspace,node_budget,object_budget,face_budget,sweep,face,NULL,NULL);
}

int messiah_scene_contacts(const Messiah3dx *view,const MessiahSceneContactQuery *query,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    size_t node_budget,size_t object_budget,size_t face_budget,
    MessiahCollisionSweep *sweep,MessiahCollisionFace *face,MessiahCollisionAssociation *association) {
    if (!query || !association) return -1;
    return scene_query(view,query->center,query->radius,query->kind,query->mode,scene_workspace,
        object_workspace,node_budget,object_budget,face_budget,sweep,face,query,association);
}

int messiah_scene_polygon_contact(const Messiah3dx *view,uint32_t mesh,uint16_t leaf,
    const MessiahSceneContactQuery *query,MessiahCollisionSweep *sweep,
    MessiahCollisionFace *face,MessiahCollisionAssociation *association) {
    Messiah3dxCollisionPolygon polygon;
    MessiahCollisionAssociation candidate;
    const MessiahMesh *m;
    const uint8_t *record,*special;
    uint8_t metadata[68]={0};
    if (!query || !sweep || !face || !association ||
        messiah_3dx_collision_prepare(view,mesh,leaf,&polygon) || !view->textures ||
        polygon.material<0 || (uint32_t)polygon.material>=view->texture_count) return -1;
    if (!messiah_collision_material_allows(view->textures[polygon.material].properties,query->kind,query->mode)) return 0;
    m=&view->meshes[mesh];
    if (polygon.corners==4) {
        record=view->data+m->quad_offset+((size_t)leaf-m->triangles)*68;
        memcpy(metadata,record,68);
    } else {
        record=view->data+m->triangle_offset+(size_t)leaf*55;
        memcpy(metadata,record,6);metadata[6]=metadata[7]=255;
        memcpy(metadata+56,record+43,12);
    }
    candidate.material=(uint32_t)polygon.material+1;candidate.object=mesh+1;candidate.owner=query->owner;
    special=view->data+m->object_offset+0xe4;
    return messiah_collision_polygon_contact(sweep,face,association,&candidate,
        special[0] || special[1] || special[2] || special[3],query->mode,metadata,
        polygon.vertices,polygon.corners,polygon.normal,query->center,query->radius,query->response_scale);
}

typedef struct {
    const Messiah3dx *view;
    const MessiahSceneMoveConfig *config;
    MessiahCollisionWorkspace *scene_workspace,*object_workspace;
} SceneMoveContext;

static int scene_move_query(void *opaque,const float center[3],float radius,
    MessiahCollisionSweep *sweep,MessiahCollisionFace *face,
    MessiahCollisionAssociation *association,uint32_t *material_flags) {
    SceneMoveContext *context=opaque;
    const MessiahSceneMoveConfig *config=context->config;
    const Messiah3dx *view=context->view;
    MessiahSceneContactQuery query={{center[0],center[1],center[2]},radius,sweep->scale,
        config->owner,config->kind,config->mode};
    int result=messiah_scene_contacts(view,&query,context->scene_workspace,context->object_workspace,
        config->node_budget,config->object_budget,config->face_budget,sweep,face,association);
    if (result==1) {
        const uint8_t *special;
        if (!association->material || association->material>view->texture_count ||
            !association->object || association->object>view->mesh_count) return -1;
        *material_flags=(uint32_t)config->owner_flags<<16 |
            view->textures[association->material-1].properties;
        special=view->data+view->meshes[association->object-1].object_offset+228;
        if (special[0] || special[1] || special[2] || special[3]) *material_flags|=UINT32_C(0x400);
    }
    return result;
}

int messiah_scene_move_prepared(const Messiah3dx *view,const MessiahSceneMoveConfig *config,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    MessiahCollisionMove *state,MessiahCollisionMotion *motion,
    const MessiahCollisionDirection *initial) {
    SceneMoveContext context={view,config,scene_workspace,object_workspace};
    if (!view || !config || !scene_workspace || !object_workspace || !state ||
        (state->sweep.radius==0 && config->mode)) return -1;
    return messiah_collision_move_prepared(state,config->iterations,scene_move_query,&context,motion,initial);
}

int messiah_scene_move(const Messiah3dx *view,const MessiahSceneMoveConfig *config,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    MessiahCollisionMove *state) {
    return messiah_scene_move_motion(view,config,scene_workspace,object_workspace,state,0);
}

int messiah_scene_move_motion(const Messiah3dx *view,const MessiahSceneMoveConfig *config,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    MessiahCollisionMove *state,MessiahCollisionMotion *motion) {
    return messiah_scene_move_prepared(view,config,scene_workspace,object_workspace,state,motion,0);
}

int messiah_scene_ground_check(const Messiah3dx *view,const MessiahSceneMoveConfig *config,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    const float base[3],const float offset[3],uint16_t feet_radius,
    MessiahCollisionMove *result,MessiahCollisionState *collision) {
    MessiahCollisionGroundSweep ground;
    MessiahCollisionMove next={0};
    MessiahCollisionState snapshot;
    int status;
    if (!config || !result || !collision || !feet_radius || config->kind!=0 ||
        config->mode!=1 || config->iterations!=1 ||
        messiah_collision_ground_sweep(base,offset,feet_radius,&ground)) return -1;
    memcpy(next.sweep.start,ground.start,sizeof ground.start);
    memcpy(next.sweep.end,ground.end,sizeof ground.end);
    next.sweep.radius=ground.radius;
    status=messiah_scene_move(view,config,scene_workspace,object_workspace,&next);
    if (status) return status;
    snapshot=*collision;
    snapshot.material_flags=next.material_flags;
    snapshot.valid|=MESSIAH_COLLISION_MATERIAL;
    *result=next;
    *collision=snapshot;
    return 0;
}

int messiah_scene_sight_ray(const Messiah3dx *view,const MessiahSceneMoveConfig *config,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    const float start[3],const float end[3],MessiahCollisionMove *result,int *blocked) {
    if (!config || !start || !end || !result || !blocked || config->mode ||
        config->iterations!=1 || (config->kind!=0 && config->kind!=1)) return -1;
    MessiahCollisionMove next={0};
    memcpy(next.sweep.start,start,sizeof next.sweep.start);
    memcpy(next.sweep.end,end,sizeof next.sweep.end);
    int status=messiah_scene_move(view,config,scene_workspace,object_workspace,&next);
    if (status) return status;
    *blocked=next.flags!=0;*result=next;return 0;
}

typedef struct {
    const MessiahCollisionScene *scenes;
    size_t count,selected;
    const MessiahSceneMoveConfig *config;
    MessiahCollisionWorkspace *scene_workspace,*object_workspace;
    size_t visits_left;
} WorldMoveContext;
static int world_move_query(void *opaque,const float center[3],float radius,
    MessiahCollisionSweep *sweep,MessiahCollisionFace *face,
    MessiahCollisionAssociation *association,uint32_t *material_flags) {
    WorldMoveContext *world=opaque;
    const MessiahSceneMoveConfig *config=world->config;
    const MessiahCollisionScene *last=NULL;
    uint32_t flags=0;int hit=0;
    size_t begin=world->selected==SIZE_MAX?0:world->selected;
    size_t end=world->selected==SIZE_MAX?world->count:begin+1;
    for (size_t i=begin;i<end;++i) {
        if (!world->visits_left) return -2;
        --world->visits_left;
        const MessiahCollisionScene *entry=world->scenes+i;
        if (!entry->enabled || !entry->loaded) continue;
        MessiahSceneContactQuery query={{center[0],center[1],center[2]},radius,sweep->scale,
            entry->owner,config->kind,config->mode};
        int status=messiah_scene_contacts(entry->view,&query,world->scene_workspace,
            world->object_workspace,config->node_budget,config->object_budget,
            config->face_budget,sweep,face,association);
        if (status<0) return status;
        if (status) {hit=1;last=entry;}
        /* Original42ae61 tests the accumulated material pointer, not whether
         * this scene improved the nearest hit. Later eligible owner flags
         * therefore accumulate even when their query misses. */
        if (last) {
            flags|=(uint32_t)entry->owner_flags<<16;
            if (!association->object || association->object>last->view->mesh_count) return -1;
            const uint8_t *p=last->view->data+
                last->view->meshes[association->object-1].object_offset+228;
            if (p[0] || p[1] || p[2] || p[3]) flags|=0x400;
        }
    }
    if (last) {
        if (!association->material || association->material>last->view->texture_count) return -1;
        flags|=last->view->textures[association->material-1].properties;
    }
    *material_flags=flags;return hit;
}
int messiah_world_move(const MessiahCollisionScene *scenes,size_t count,
    size_t selected,size_t scene_budget,const MessiahSceneMoveConfig *config,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    MessiahCollisionMove *result) {
    if ((!scenes && count) || !config || !scene_workspace || !object_workspace ||
        scene_workspace==object_workspace || !result ||
        (selected!=SIZE_MAX && selected>=count) ||
        (result->sweep.radius==0 && config->mode) ||
        (config->kind!=0 && config->kind!=1)) return -1;
    /* Includes duplicate-token validation work in the caller's budget. */
    for (size_t i=0;i<count;++i) {
        if (!scene_budget) return -2;
        --scene_budget;
        if (!scenes[i].owner || (scenes[i].enabled && scenes[i].loaded && !scenes[i].view)) return -1;
        for (size_t j=0;j<i;++j) {
            if (!scene_budget) return -2;
            --scene_budget;
            if (scenes[i].owner==scenes[j].owner) return -1;
        }
    }
    size_t visits=selected==SIZE_MAX?count:1;
    if (visits>scene_budget) return -2;
    WorldMoveContext context={scenes,count,selected,config,scene_workspace,object_workspace,scene_budget};
    return messiah_collision_move(result,config->iterations,world_move_query,&context);
}
int messiah_world_sight_ray(const MessiahCollisionScene *scenes,size_t count,
    size_t selected,size_t scene_budget,const MessiahSceneMoveConfig *config,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    const float start[3],const float end[3],MessiahCollisionMove *result,int *blocked) {
    if (!config || config->mode || config->iterations!=1 || !start || !end || !result || !blocked) return -1;
    MessiahCollisionMove next={0};
    memcpy(next.sweep.start,start,sizeof next.sweep.start);
    memcpy(next.sweep.end,end,sizeof next.sweep.end);
    int status=messiah_world_move(scenes,count,selected,scene_budget,config,
        scene_workspace,object_workspace,&next);
    if (status) return status;
    *blocked=next.flags!=0;*result=next;return 0;
}

typedef struct {
    const MessiahCollisionScene *scenes;size_t count,budget;
    const MessiahSceneMoveConfig *config;
    MessiahCollisionWorkspace *scene_workspace,*object_workspace;
} CameraClearanceWorld;
static int camera_clearance_ray(void *context,const float start[3],const float end[3],
    float response[3],uint32_t *flags) {
    CameraClearanceWorld *world=context;MessiahCollisionMove move={0};
    memcpy(move.sweep.start,start,sizeof move.sweep.start);
    memcpy(move.sweep.end,end,sizeof move.sweep.end);move.flags=*flags;
    int status=messiah_world_move(world->scenes,world->count,SIZE_MAX,world->budget,
        world->config,world->scene_workspace,world->object_workspace,&move);
    if (status) return status;
    memcpy(response,move.position,sizeof move.position);*flags=move.flags;return 0;
}
int messiah_world_camera_ground_ray(void *opaque,const float start[3],const float end[3],
    uint32_t *flags,float normal[3]) {
    MessiahCameraGroundWorld *context=opaque;
    if (!context || !context->config || context->config->mode || context->config->iterations!=1 ||
        context->config->kind<0 || context->config->kind>1 || context->selected>=context->count ||
        !start || !end || !flags || !normal) return -1;
    MessiahCollisionMove next=context->last;
    memcpy(next.sweep.start,start,sizeof next.sweep.start);memcpy(next.sweep.end,end,sizeof next.sweep.end);
    next.sweep.radius=0;next.sweep.lower=0;next.flags=*flags;
    int rc=messiah_world_move(context->scenes,context->count,context->selected,context->scene_budget,
        context->config,context->scene_workspace,context->object_workspace,&next);
    if (rc) return rc;
    context->last=next;*flags=next.flags;memcpy(normal,next.sweep.normal,sizeof next.sweep.normal);return 0;
}
int messiah_world_camera_clearance(const MessiahCollisionScene *scenes,size_t count,
    size_t scene_budget,const MessiahSceneMoveConfig *config,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    const float desired[3],float clearance,uint8_t skip_zero,float corrected[3],uint32_t *flags) {
    if (!config || config->kind<0 || config->kind>1 || config->mode || config->iterations!=1) return -1;
    CameraClearanceWorld context={scenes,count,scene_budget,config,scene_workspace,object_workspace};
    return messiah_camera_clearance(desired,clearance,skip_zero,camera_clearance_ray,&context,corrected,flags);
}

typedef struct {
    CameraClearanceWorld world;
    MessiahCollisionMove last;
} CameraObstacleWorld;
static int camera_obstacle_query(CameraObstacleWorld *context,const float start[3],
    const float end[3],float radius,uint8_t mode,uint32_t flags) {
    MessiahCollisionMove next=context->last;
    MessiahSceneMoveConfig config=*context->world.config;config.mode=mode;
    memcpy(next.sweep.start,start,sizeof next.sweep.start);
    memcpy(next.sweep.end,end,sizeof next.sweep.end);
    next.sweep.radius=radius;next.sweep.lower=0;next.flags=flags;
    int status=messiah_world_move(context->world.scenes,context->world.count,SIZE_MAX,
        context->world.budget,&config,context->world.scene_workspace,context->world.object_workspace,&next);
    if (status) return status;
    context->last=next;return 0;
}
static int camera_obstacle_sweep(void *opaque,const float start[3],const float end[3],
    MessiahCameraObstacleContact *contact) {
    CameraObstacleWorld *context=opaque;
    int status=camera_obstacle_query(context,start,end,5,1,0);if (status) return status;
    memcpy(contact->position,context->last.position,sizeof contact->position);
    memcpy(contact->direction,context->last.sweep.direction,sizeof contact->direction);
    contact->scale=context->last.sweep.scale;contact->fraction=context->last.sweep.upper;
    contact->flags=context->last.flags;return 0;
}
static int camera_obstacle_ray(void *opaque,const float start[3],const float end[3],
    float response[3],uint32_t *flags) {
    CameraObstacleWorld *context=opaque;
    int status=camera_obstacle_query(context,start,end,0,0,*flags);if (status) return status;
    memcpy(response,context->last.position,sizeof context->last.position);
    *flags=context->last.flags;return 0;
}
int messiah_world_camera_obstacle_clearance(const MessiahCollisionScene *scenes,size_t count,
    size_t scene_budget,const MessiahSceneMoveConfig *config,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    const float desired[3],const float reference[3],const float offset[3],const float current_target[3],
    float clearance,uint8_t skip_zero,MessiahCollisionMove *last_query,
    float corrected[3],float adjusted_target[3],uint32_t *flags) {
    if (!config || config->kind<0 || config->kind>1 || config->mode!=1 ||
        config->iterations!=1 || !last_query) return -1;
    CameraObstacleWorld context={{scenes,count,scene_budget,config,scene_workspace,object_workspace},*last_query};
    int status=messiah_camera_obstacle_clearance(desired,reference,offset,current_target,
        clearance,skip_zero,camera_obstacle_sweep,camera_obstacle_ray,&context,corrected,adjusted_target,flags);
    if (status) return status;
    *last_query=context.last;return 0;
}

int messiah_world_camera_step(const MessiahCollisionScene *scenes,size_t count,
    size_t scene_budget,const MessiahSceneMoveConfig *config,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    MessiahCameraUpdate *camera,const MessiahCameraUpdateControls *controls,
    MessiahCollisionMove *last_query,uint32_t *flags,uint8_t *snapped) {
    if (!camera || !controls || !last_query || !flags || !snapped || !config ||
        config->kind<0 || config->kind>1 || config->iterations!=1 ||
        !(camera->properties.valid&MESSIAH_CAMERA_GROUND_CLEARANCE)) return -1;
    MessiahCameraUpdate next=*camera;float corrected[3];uint32_t bits;uint8_t snap;
    const float *secondary=next.position_lock_known?
        (next.position_lock.enabled?next.position_lock.position:NULL):controls->secondary_position;
    if (messiah_camera_position_override(next.desired_position,controls->diagnostic,
        controls->primary_position!=NULL,controls->primary_position,
        secondary!=NULL,secondary)) return -1;
    CameraObstacleWorld context={{scenes,count,scene_budget,config,scene_workspace,object_workspace},*last_query};
    int alternative=controls->mode<0 && !controls->motion.fixed_smoothing &&
        !controls->alternative_bypass && !controls->motion.special_mode;
    int status;
    if (alternative) {
        float target[3];
        status=messiah_camera_obstacle_clearance(next.desired_position,next.reference,
            next.obstacle_offset,next.motion.target,next.properties.ground_clearance,
            controls->skip_zero_clearance,camera_obstacle_sweep,camera_obstacle_ray,
            &context,corrected,target,&bits);
        if (status) return status;
        memcpy(next.motion.target,target,sizeof target);
    } else {
        status=messiah_camera_clearance(next.desired_position,next.properties.ground_clearance,
            controls->skip_zero_clearance,camera_obstacle_ray,&context,corrected,&bits);
        if (status) return status;
    }
    MessiahCameraMotionControls motion=controls->motion;
    motion.threshold_scale=context.last.sweep.scale;motion.threshold_time=context.last.sweep.upper;
    status=messiah_camera_motion_step(&next.motion,corrected,next.desired_target,next.reference,&motion,&snap);
    if (status) return status;
    next.toggle_consumed=0;
    if (controls->debug_enabled && controls->toggle_requested) {
        if (!next.position_lock_known) {
            next.position_lock.enabled=controls->secondary_position!=NULL;
            if (controls->secondary_position)
                memcpy(next.position_lock.position,controls->secondary_position,sizeof next.position_lock.position);
        }
        uint8_t request=controls->toggle_requested;
        if (messiah_camera_position_lock_toggle(&next.position_lock,controls->debug_enabled,
            &request,next.motion.position)) return -1;
        next.position_lock_known=1;next.toggle_consumed=1;
    }
    if (!snap && messiah_camera_interpolate_properties(&next.properties,next.property_speed)) return -1;
    if (next.translation_mode==1) {
        for (unsigned i=0;i<3;++i) {
            if (!isfinite(next.translation[i])) return -1;
            next.motion.position[i]=(float)((long double)next.translation[i]+next.motion.position[i]);
            next.motion.target[i]=(float)((long double)next.translation[i]+next.motion.target[i]);
            if (!isfinite(next.motion.position[i]) || !isfinite(next.motion.target[i])) return -1;
        }
    }
    *camera=next;*last_query=context.last;*flags=bits;*snapped=snap;return 0;
}
