/* Host-only playable prototype rendering; original assets stay local. */
#include "play_actor.h"
#include "messiah_model_mesh.h"
#include "messiah_pose.h"
#include "messiah_actor.h"
#include <SDL_opengl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
struct PlayActor {void *blobs[5];size_t sizes[5];MessiahModel *model;
    MessiahAnimation animation;MessiahAnimationSequence sequence;float scale,actor_scale,foot_height,*poses;GLuint *textures;int bounds_known;};
static void *read_blob(const char *path,size_t *size) {
    FILE *f=fopen(path,"rb");if (!f) return NULL;
    if (fseek(f,0,SEEK_END)) {fclose(f);return NULL;}
    long n=ftell(f);if (n<=0 || n>256*1024*1024) {fclose(f);return NULL;}
    rewind(f);void *p=malloc((size_t)n);
    if (!p || fread(p,1,(size_t)n,f)!=(size_t)n) {free(p);fclose(f);return NULL;}
    fclose(f);*size=(size_t)n;return p;
}

void play_actor_destroy(PlayActor *a) {
    if (!a) return;
    if (a->textures && a->model) glDeleteTextures((GLsizei)messiah_model_get(a->model)->texture_count,a->textures);
    free(a->textures);free(a->poses);messiah_model_destroy(a->model);
    for(unsigned i=0;i<5;++i)free(a->blobs[i]);
    free(a);
}
PlayActor *play_actor_create(const char *app) {
    PlayActor *a=calloc(1,sizeof *a);if (!a) return NULL;
    const char *paths[]={"pc/actors/bob/Mod/Test/bob.dcr","pc/actors/bob/Mod/Test/BOB.000max","pc/anim.idx","pc/anim.dta","Messiah.cmp"};
    for (unsigned i=0;i<5;++i) {
        char path[4096];int n=snprintf(path,sizeof path,"%s/%s",app,paths[i]);
        if(n<0 || (size_t)n>=sizeof path)goto fail;
        a->blobs[i]=read_blob(path,a->sizes+i);if(!a->blobs[i])goto fail;
    }
    MessiahActorModelSpec spec;MessiahAnimationArchive archive;
    if (messiah_actor_model_spec(a->blobs[4],a->sizes[4],1439,&spec) ||
        messiah_model_create_cached(a->blobs[0],a->sizes[0],a->blobs[1],a->sizes[1],spec.resource_scale,8,0x40,spec.material_flags,1000000,&a->model) ||
        messiah_animation_archive_open(&archive,a->blobs[2],a->sizes[2],a->blobs[3],a->sizes[3]) ||
        messiah_animation_find(&archive,"PC\\ACTORS\\BOB\\XXX\\BBRNIDLE.SKE",&a->animation) ||
        messiah_animation_sequence_open(&a->sequence,&a->animation,1))goto fail;
    MessiahActorCore core;MessiahCmpActor definition;
    if(messiah_actor_core_from_cmp(a->blobs[4],a->sizes[4],1439,&definition,&core))goto fail;
    a->actor_scale=core.scale;printf("play Bob: actor_scale=%g resource_scale=%g\n",core.scale,spec.resource_scale);
    const MessiahModelView *v=messiah_model_get(a->model);float height;
    memcpy(&height,v->geometry+8,4);
    if(messiah_pose_animation_scale(height,&a->sequence,&a->scale) || !a->sequence.field0)goto fail;
    a->poses=calloc(v->node_count*12,sizeof(float));a->textures=calloc(v->texture_count,sizeof(GLuint));
    if(!a->poses || !a->textures)goto fail;
    glGenTextures((GLsizei)v->texture_count,a->textures);glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    for (size_t t=0;t<v->texture_count;++t) {
        const MessiahDcrMaterialTexture *tex=v->textures+t;size_t count=(size_t)tex->width*tex->height;
        if (!count || tex->pixel_offset>v->cache_size || count>v->cache_size-tex->pixel_offset ||
            tex->palette_offset>v->cache_size || v->cache_size-tex->palette_offset<768) goto fail;
        uint32_t palette[256];
        if (messiah_dcr_palette_argb(v->cache+tex->palette_offset,
            v->cache_size-tex->palette_offset,24,palette,256)) goto fail;
        uint8_t *rgb=malloc(count*4);if (!rgb) goto fail;
        for (size_t i=0;i<count;++i) {
            uint32_t color=palette[v->cache[tex->pixel_offset+i]];
            rgb[i*4]=(uint8_t)(color>>16);rgb[i*4+1]=(uint8_t)(color>>8);
            rgb[i*4+2]=(uint8_t)color;rgb[i*4+3]=(uint8_t)(color>>24);
            /* Original4268f0 quantizes RGB to555; upload40bd55 keys packed0.
             * RGB remains full precision in this diagnostic viewer. */
            if (messiah_model_color_key_enabled(v->material_flags,0) && !messiah_dcr_argb_rgb555(color)) rgb[i*4+3]=0;
        }
        glBindTexture(GL_TEXTURE_2D,a->textures[t]);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,tex->width,tex->height,0,GL_RGBA,GL_UNSIGNED_BYTE,rgb);free(rgb);
    }

    return a;
fail:play_actor_destroy(a);return NULL;
}
int play_actor_draw(PlayActor *a,const float position[3],float yaw,unsigned tick) {
    const MessiahModelView *v=messiah_model_get(a->model);MessiahModelMesh *mesh=NULL;
    MessiahPoseState state={0};state.flags=1;state.world[0]=state.world[4]=state.world[8]=1;
    state.packed_frame=(tick%(a->sequence.field0*2u))*32768u;
    int rc=messiah_pose_evaluate(v->geometry+v->node_offset,v->geometry_size-v->node_offset,v->node_count,
        &a->sequence,0,a->scale,NULL,0,1,NULL,1024*1024,&state,a->poses,v->node_count*12,NULL,0);
    if(rc){fprintf(stderr,"play pose status=%d nodes=%zu samples=%u tick=%u\n",rc,v->node_count,a->sequence.sample_count,tick);return -1;}
    rc=messiah_model_mesh_create(a->model,a->poses,v->node_count,1,16*1024*1024,&mesh);
    if(rc){fprintf(stderr,"play mesh status=%d\n",rc);return -1;}
    if(!a->bounds_known) {
        if(!mesh->point_count){messiah_model_mesh_destroy(mesh);return -1;}
        a->foot_height=mesh->points[0].position[1]*a->actor_scale;
        for(size_t i=1;i<mesh->point_count;++i) {
            float y=mesh->points[i].position[1]*a->actor_scale;if(y<a->foot_height)a->foot_height=y;
        }
        a->bounds_known=1;printf("play Bob: initial foot height=%g\n",a->foot_height);
    }
    glPushMatrix();glTranslatef(position[0],position[1]-a->foot_height,position[2]);glRotatef(yaw,0,1,0);glScalef(a->actor_scale,a->actor_scale,a->actor_scale);
    glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.5f);glColor3f(1,1,1);
        for (size_t part=0;part<v->part_count;++part) {
            unsigned texture=v->parts[part].texture;if (texture>=v->texture_count) {glPopMatrix();messiah_model_mesh_destroy(mesh);return -1;}
            const MessiahDcrMaterialTexture *tex=v->textures+texture;glBindTexture(GL_TEXTURE_2D,a->textures[texture]);
            glBegin(GL_TRIANGLES);
            for (size_t t=0;t<mesh->triangle_count;++t) if (mesh->triangles[t].part==part)
                for (unsigned j=0;j<3;++j) {
                    const MessiahSkinPoint *p=mesh->points+mesh->triangles[t].index[j];
                    glTexCoord2f(p->uv[0]/tex->width,p->uv[1]/tex->height);glVertex3fv(p->position);
                }
            glEnd();
        }

    glDisable(GL_ALPHA_TEST);glPopMatrix();messiah_model_mesh_destroy(mesh);return 0;
}
