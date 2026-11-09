/* Diagnostic native actor preview. Timing/camera are viewer inputs, not gameplay. */
#include "messiah_model_mesh.h"
#include "messiah_pose.h"
#include "messiah_model_instance.h"
#include <ctype.h>
#include <SDL.h>
#include <SDL_opengl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void *read_blob(const char *path,size_t *size) {
    FILE *f=fopen(path,"rb");if (!f) return NULL;
    if (fseek(f,0,SEEK_END)) {fclose(f);return NULL;}
    long n=ftell(f);if (n<=0 || n>256*1024*1024) {fclose(f);return NULL;}
    rewind(f);void *p=malloc((size_t)n);
    if (!p || fread(p,1,(size_t)n,f)!=(size_t)n) {free(p);fclose(f);return NULL;}
    fclose(f);*size=(size_t)n;return p;
}
static int screenshot(const char *path,int w,int h) {
    SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,w,h,24,SDL_PIXELFORMAT_RGB24);
    if (!s) return -1;
    size_t stride=(size_t)w*3;uint8_t *pixels=malloc(stride*h);
    if (!pixels) {SDL_FreeSurface(s);return -1;}
    glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,pixels);
    for (int y=0;y<h;++y) memcpy((uint8_t *)s->pixels+(size_t)y*s->pitch,pixels+(h-1-y)*stride,stride);
    int rc=SDL_SaveBMP(s,path);free(pixels);SDL_FreeSurface(s);return rc;
}
int main(int argc,char **argv) {
    if (argc<6 || (argc>8 && argc!=10)) {
        fprintf(stderr,"usage: %s model.dcr cache.000max anim.idx anim.dta EXACT_ANIMATION [frames=300] [snapshot.bmp] [Messiah.cmp ACTOR_ID]\n",argv[0]);return 2;
    }
    char *end=NULL;unsigned long frames=argc>=7?strtoul(argv[6],&end,10):300;
    if (!frames || frames>36000 || (end && *end)) return 2;
    int result=1;void *blobs[5]={0};size_t sizes[5]={0};MessiahModel *model=NULL;
    MessiahModelMesh *mesh=NULL;float *poses=NULL;GLuint *textures=NULL;
    MessiahActorModelSpec spec={0};MessiahActorInstance actor={0};
    MessiahModelInstance *instance=NULL;
    SDL_Window *window=NULL;SDL_GLContext context=NULL;int sdl=0;
    for (unsigned i=0;i<4;++i) {blobs[i]=read_blob(argv[i+1],sizes+i);if (!blobs[i]) goto done;}
    uint16_t material_flags=0;float resource_scale=1;
    if (argc==10) {
        char *tail=NULL;long id=strtol(argv[9],&tail,10);
        if (!tail || *tail || id<INT16_MIN || id>INT16_MAX) goto done;
        blobs[4]=read_blob(argv[8],sizes+4);
        if (!blobs[4] || messiah_actor_model_spec(blobs[4],sizes[4],(int32_t)id,&spec)) goto done;
        const char *path=(const char *)blobs[4]+spec.model_path.offset;
        size_t n=spec.model_path.length;
        size_t hostlen=strlen(argv[1]);if (!n || n>hostlen) goto done;
        for (size_t i=0;i<n;++i) {
            unsigned char a=(unsigned char)path[i],b=(unsigned char)argv[1][hostlen-n+i];
            if (a=='\\') a='/';
            if (b=='\\') b='/';
            if (tolower(a)!=tolower(b)) goto done;
        }
        int rc=messiah_actor_instance_init(blobs[4],sizes[4],(int32_t)id,&actor);
        if (rc==-2) {
            actor.variables.data=malloc(actor.variables.size);
            if (!actor.variables.data) goto done;
            actor.variables.capacity=actor.variables.size;
            rc=messiah_actor_instance_init(blobs[4],sizes[4],(int32_t)id,&actor);
        }
        if (rc) goto done;
        material_flags=spec.material_flags;resource_scale=spec.resource_scale;
        printf("actor model: id=%ld header=%u scale=%g flags=%04x\n",id,spec.definition.header_id,resource_scale,material_flags);
    }
    if (messiah_model_create_cached(blobs[0],sizes[0],blobs[1],sizes[1],resource_scale,8,0x40,material_flags,1000000,&model)) goto done;
    if (argc==10) {
        /* Diagnostic quality index0, not a user/game graphics setting yet. */
        if (messiah_model_instance_create_for_actor(model,&spec,&actor,0,4*1024*1024,&instance)) goto done;
        const MessiahModelInstanceView *iv=messiah_model_instance_get(instance);
        printf("actor instance: quality=0 capacity=%u records=%zu vectors=%zu indices=%zu locals=%zu\n",
            spec.instance_capacity[0],iv->record_capacity,iv->vector_capacity,iv->index_capacity,actor.variables.count);
    }
    MessiahAnimationArchive archive;MessiahAnimation animation;MessiahAnimationSequence sequence;
    if (messiah_animation_archive_open(&archive,blobs[2],sizes[2],blobs[3],sizes[3]) ||
        messiah_animation_find(&archive,argv[5],&animation) ||
        messiah_animation_sequence_open(&sequence,&animation,1)) goto done;
    const MessiahModelView *v=messiah_model_get(model);
    float model_height,animation_scale;
    memcpy(&model_height,v->geometry+8,sizeof model_height);
    if (messiah_pose_animation_scale(model_height,&sequence,&animation_scale)) goto done;
    printf("pose scale: resource=%g model_height=%g animation_ratio=%g\n",resource_scale,model_height,animation_scale);
    if (sequence.sample_count!=v->node_count || sequence.track_count<2 || !sequence.field0) goto done;
    poses=calloc(v->node_count*12,sizeof *poses);textures=calloc(v->texture_count,sizeof *textures);
    if (!poses || !textures || SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS)) goto done;
    sdl=1;SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);
    window=SDL_CreateWindow("Messiah native model preview - diagnostic",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,960,720,SDL_WINDOW_OPENGL);
    if (!window || !(context=SDL_GL_CreateContext(window))) goto done;
    SDL_GL_SetSwapInterval(0);glGenTextures((GLsizei)v->texture_count,textures);glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    for (size_t t=0;t<v->texture_count;++t) {
        const MessiahDcrMaterialTexture *tex=v->textures+t;size_t count=(size_t)tex->width*tex->height;
        if (!count || tex->pixel_offset>v->cache_size || count>v->cache_size-tex->pixel_offset ||
            tex->palette_offset>v->cache_size || v->cache_size-tex->palette_offset<768) goto done;
        uint32_t palette[256];
        if (messiah_dcr_palette_argb(v->cache+tex->palette_offset,
            v->cache_size-tex->palette_offset,24,palette,256)) goto done;
        uint8_t *rgb=malloc(count*4);if (!rgb) goto done;
        for (size_t i=0;i<count;++i) {
            uint32_t color=palette[v->cache[tex->pixel_offset+i]];
            rgb[i*4]=(uint8_t)(color>>16);rgb[i*4+1]=(uint8_t)(color>>8);
            rgb[i*4+2]=(uint8_t)color;rgb[i*4+3]=(uint8_t)(color>>24);
            /* Original4268f0 quantizes RGB to555; upload40bd55 keys packed0.
             * RGB remains full precision in this diagnostic viewer. */
            if (messiah_model_color_key_enabled(v->material_flags,0) && !messiah_dcr_argb_rgb555(color)) rgb[i*4+3]=0;
        }
        glBindTexture(GL_TEXTURE_2D,textures[t]);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,tex->width,tex->height,0,GL_RGBA,GL_UNSIGNED_BYTE,rgb);free(rgb);
    }
    if (messiah_model_color_key_enabled(v->material_flags,0)) {
        glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,0.5f);
    }
    glEnable(GL_DEPTH_TEST);glEnable(GL_TEXTURE_2D);glDisable(GL_CULL_FACE);
    MessiahPoseState state={0};state.flags=1;state.world[0]=state.world[4]=state.world[8]=1;
    float center[3]={0},radius=1,yaw=180;int paused=0,quit=0;uint32_t tick=0;
    for (unsigned long frame=0;frame<frames && !quit;++frame) {
        Uint64 started=SDL_GetTicks64();SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type==SDL_QUIT) quit=1;
            if (event.type==SDL_KEYDOWN) {
                if (event.key.keysym.sym==SDLK_ESCAPE) quit=1;
                if (event.key.keysym.sym==SDLK_SPACE) paused=!paused;
                if (event.key.keysym.sym==SDLK_LEFT) yaw-=10;
                if (event.key.keysym.sym==SDLK_RIGHT) yaw+=10;
            }
        }
        state.packed_frame=(tick%(sequence.field0*2u))*32768u;
        if (messiah_pose_evaluate(v->geometry+v->node_offset,v->geometry_size-v->node_offset,v->node_count,
            &sequence,0,animation_scale,NULL,0,1,NULL,1024*1024,&state,poses,v->node_count*12,NULL,0) ||
            messiah_model_mesh_create(model,poses,v->node_count,1,16*1024*1024,&mesh)) goto done;
        if (!frame) {
            if (!mesh->point_count) goto done;
            float lo[3],hi[3];memcpy(lo,mesh->points[0].position,12);memcpy(hi,lo,12);
            for (size_t p=0;p<mesh->point_count;++p) for (unsigned j=0;j<3;++j) {
                float x=mesh->points[p].position[j];if (x<lo[j]) lo[j]=x;if (x>hi[j]) hi[j]=x;
            }
            for (unsigned j=0;j<3;++j) {center[j]=(lo[j]+hi[j])*0.5f;float r=(hi[j]-lo[j])*0.6f;if (r>radius) radius=r;}
            printf("preview: nodes=%zu points=%zu triangles=%zu textures=%zu animation_rows=%u bounds=(%g,%g,%g)-(%g,%g,%g)\n",
                v->node_count,mesh->point_count,mesh->triangle_count,v->texture_count,sequence.field0,lo[0],lo[1],lo[2],hi[0],hi[1],hi[2]);
        }
        int w,h;SDL_GL_GetDrawableSize(window,&w,&h);if (!w || !h) goto done;
        glViewport(0,0,w,h);glClearColor(0.08f,0.10f,0.14f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glMatrixMode(GL_PROJECTION);glLoadIdentity();double aspect=(double)w/h;
        glOrtho(-radius*aspect,radius*aspect,-radius,radius,-radius*8,radius*8);
        glMatrixMode(GL_MODELVIEW);glLoadIdentity();glRotatef(yaw,0,1,0);glTranslatef(-center[0],-center[1],-center[2]);
        glColor3f(1,1,1);
        for (size_t part=0;part<v->part_count;++part) {
            unsigned texture=v->parts[part].texture;if (texture>=v->texture_count) goto done;
            const MessiahDcrMaterialTexture *tex=v->textures+texture;glBindTexture(GL_TEXTURE_2D,textures[texture]);
            glBegin(GL_TRIANGLES);
            for (size_t t=0;t<mesh->triangle_count;++t) if (mesh->triangles[t].part==part)
                for (unsigned j=0;j<3;++j) {
                    const MessiahSkinPoint *p=mesh->points+mesh->triangles[t].index[j];
                    glTexCoord2f(p->uv[0]/tex->width,p->uv[1]/tex->height);glVertex3fv(p->position);
                }
            glEnd();
        }
        if (argc>=8 && frame+1==frames && screenshot(argv[7],w,h)) goto done;
        if (glGetError()!=GL_NO_ERROR) goto done;
        SDL_GL_SwapWindow(window);messiah_model_mesh_destroy(mesh);mesh=NULL;if (!paused) ++tick;
        Uint64 elapsed=SDL_GetTicks64()-started;if (elapsed<16) SDL_Delay((Uint32)(16-elapsed));
    }
    printf("preview complete: ticks=%u; diagnostic half-row per render tick, no actor/gameplay timing proof\n",tick);result=0;
done:
    if (result) fprintf(stderr,"model preview failed: %s\n",SDL_GetError());
    if (context && textures && model) glDeleteTextures((GLsizei)messiah_model_get(model)->texture_count,textures);
    if (context) SDL_GL_DeleteContext(context);
    if (window) SDL_DestroyWindow(window);
    if (sdl) SDL_Quit();
    free(textures);free(poses);messiah_model_mesh_destroy(mesh);
    messiah_model_instance_destroy(instance);messiah_model_destroy(model);free(actor.variables.data);
    for (unsigned i=0;i<5;++i) free(blobs[i]);
    return result;
}
