/* Native host bring-up; OpenGL/SDL here are a host backend, not PS4 graphics. */
#include "messiah_3dx.h"
#include "messiah_stm.h"
#include "play_actor.h"
#include "play_input.h"
#include "messiah_scene_collision.h"
#include <SDL.h>
#include <SDL_opengl.h>
#include <dirent.h>
#include <sys/stat.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define PI 3.14159265358979323846
typedef struct {
    GLuint id;
    uint8_t *file, *rgb, *indices;
    MessiahStm stm;
    unsigned width, height, frame, updates;
    int animated;
} Texture;
static uint8_t *read_file(const char *path,size_t *size) {
    FILE *f=fopen(path,"rb"); uint8_t *data=NULL; long n;
    if(!f) return NULL;
    if(fseek(f,0,SEEK_END) || (n=ftell(f))<=0 || n>1073741824 || fseek(f,0,SEEK_SET)) goto done;
    data=malloc((size_t)n);
    if(data && fread(data,1,(size_t)n,f)!=(size_t)n) {free(data);data=NULL;}
    if(data)*size=(size_t)n;
done:
    fclose(f);return data;
}
static char *directory_of(const char *path) {
    const char *slash=strrchr(path,'/'); size_t n=slash?(size_t)(slash-path):1;
    if(slash==path)n=1;
    char *result=malloc(n+1);
    if(result) {memcpy(result,slash?path:".",n);result[n]=0;}
    return result;
}
static uint8_t *external_file(const char *directory,const uint8_t *raw,size_t length,size_t *size) {
    if(length<15 || raw[length-1] || memchr(raw,0,length-1) || strncasecmp((const char*)raw,"PC\\3DXPRJ\\",10))return NULL;
    const char *name=(const char*)raw+10;
    if(strchr(name,'/')||strchr(name,'\\')||strchr(name,':')||strlen(name)<5||strcasecmp(name+strlen(name)-4,".STM"))return NULL;
    DIR *dir=opendir(directory);struct dirent *entry;char *match=NULL;unsigned matches=0;
    if(!dir)return NULL;
    while((entry=readdir(dir))) if(!strcasecmp(entry->d_name,name)) {
        size_t n=strlen(directory)+strlen(entry->d_name)+2;
        char *path=malloc(n);struct stat st;
        if(!path)break;
        snprintf(path,n,"%s/%s",directory,entry->d_name);
        /* No external symlink traversal or ambiguous case-fold matches. */
        if(lstat(path,&st)==0 && S_ISREG(st.st_mode)) {++matches;free(match);match=path;} else free(path);
    }
    closedir(dir);
    uint8_t *data=matches==1?read_file(match,size):NULL;
    free(match);return data;
}
static void expand_rgb(Texture *t,const uint8_t *palette,const uint8_t *indices) {
    for(size_t i=0;i<(size_t)t->width*t->height;++i)memcpy(t->rgb+i*3,palette+indices[i]*3,3);
}
static int load_texture(Texture *t,const Messiah3dx *v,unsigned index,const char *directory) {
    const MessiahTexture *src=&v->textures[index];size_t size=0;
    t->width=src->width;t->height=src->height;
    if(src->external) {
        t->file=external_file(directory,v->data+src->external_offset,src->external_size,&size);
        if(!t->file || messiah_stm_open(&t->stm,t->file,size))return -1;
        if(t->width!=t->stm.width || t->height!=t->stm.height)return -1;
        t->animated=1;
    } else if(src->bits!=8) return -1;
    size_t count=(size_t)t->width*t->height;
    if(!count || count>16777216)return -1;
    t->rgb=malloc(count*3);t->indices=malloc(count);
    if(!t->rgb || !t->indices)return -1;
    if(t->animated) {
        if(messiah_stm_frame(&t->stm,0,t->indices,count))return -1;
        expand_rgb(t,t->file+t->stm.palette_offset,t->indices);
    } else expand_rgb(t,v->data+v->palette_offset+(size_t)src->palette*768,v->data+src->pixel_offset);
    return 0;
}
static void camera(double *matrix,const double *target,double distance,double yaw,double pitch) {
    yaw*=PI/180;pitch*=PI/180;
    double right[3]={cos(yaw),0,-sin(yaw)};
    double off[3]={sin(yaw)*cos(pitch),sin(pitch),cos(yaw)*cos(pitch)};
    double up[3]={off[1]*right[2],off[2]*right[0]-off[0]*right[2],-off[1]*right[0]};
    const double *axes[3]={right,up,off};
    memset(matrix,0,16*sizeof(*matrix));matrix[15]=1;
    for(unsigned r=0;r<3;++r) for(unsigned c=0;c<3;++c) {
        matrix[c*4+r]=axes[r][c];
        matrix[12+r]-=axes[r][c]*(target[c]+off[c]*distance);
    }
}
static int screenshot(const char *path,int w,int h) {
    /* Exclusive creation preserves previous captures. */
    FILE *f=fopen(path,"wbx");if(!f)return -1;
    size_t row=(size_t)w*3;uint8_t *pixels=malloc(row*(size_t)h);
    if(!pixels){fclose(f);return -1;}
    glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,pixels);
    fprintf(f,"P6\n%d %d\n255\n",w,h);
    int error=0;
    for(int y=h-1;y>=0;--y)if(fwrite(pixels+(size_t)y*row,1,row,f)!=row)error=1;
    free(pixels);if(fclose(f))error=1;return error?-1:0;
}
typedef struct {
    MessiahCollisionWorkspace scene,object;
    MessiahSceneMoveConfig config;
    float spawn[3],position[3],requested[3],previous[3];
    unsigned moves,contacts;
    int ready,active;
} CollisionProbe;

static void probe_free(CollisionProbe *p) {
    free(p->scene.nodes);free(p->scene.stack);free(p->scene.candidates);
    free(p->object.nodes);free(p->object.stack);free(p->object.candidates);
    memset(p,0,sizeof(*p));
}
static int probe_move(CollisionProbe *p,const Messiah3dx *view,const float target[3]) {
    MessiahCollisionMove move={0};
    memcpy(move.sweep.start,p->position,sizeof(p->position));
    memcpy(move.sweep.end,target,sizeof(p->position));move.sweep.radius=2;
    int result=messiah_scene_move(view,&p->config,&p->scene,&p->object,&move);
    if(result)return result;
    memcpy(p->previous,p->position,sizeof(p->position));
    memcpy(p->requested,target,sizeof(p->position));memcpy(p->position,move.position,sizeof(p->position));
    ++p->moves;p->contacts+=move.contacts;
    if(move.contacts)fprintf(stdout,"collision_probe move=%u contacts=%u queries=%u requested=%.6g,%.6g,%.6g actual=%.6g,%.6g,%.6g material=%u object=%u\n",
        p->moves,move.contacts,move.queries,target[0],target[1],target[2],p->position[0],p->position[1],p->position[2],move.association.material,move.association.object);
    return 0;
}
static int probe_workspace(CollisionProbe *p,const Messiah3dx *view) {
    size_t maximum=0;
    for(uint32_t i=0;i<=view->mesh_count;++i) {
        const uint8_t *tree;size_t bytes,count,consumed;
        if(messiah_3dx_collision_tree(view,i,&tree,&bytes))return -1;
        int result=messiah_collision_tree_load(tree,bytes,NULL,0,&count,&consumed);
        if(result!=0 && result!=-2)return -1;
        if(count>maximum)maximum=count;
    }
    if(!maximum || maximum>1000000)return -1;
    MessiahCollisionWorkspace *work[2]={&p->scene,&p->object};
    for(unsigned i=0;i<2;++i) {
        work[i]->nodes=calloc(maximum,sizeof(*work[i]->nodes));
        work[i]->stack=calloc(maximum,sizeof(*work[i]->stack));
        work[i]->candidates=calloc(maximum,sizeof(*work[i]->candidates));
        work[i]->node_capacity=work[i]->stack_capacity=work[i]->candidate_capacity=maximum;
        if(!work[i]->nodes || !work[i]->stack || !work[i]->candidates)goto fail;
    }
    p->config=(MessiahSceneMoveConfig){1,0,0,1,3,maximum,maximum,maximum};
    return 0;
fail:probe_free(p);return -1;
}
static int probe_init(CollisionProbe *p,const Messiah3dx *view) {
    if(probe_workspace(p,view))return -1;
    /* Bounded search for an observable initial contact, not a guessed actor spawn. */
    unsigned attempts=0;
    for(uint32_t mesh=0;mesh<view->mesh_count && attempts<1024;++mesh) {
        uint32_t count=view->meshes[mesh].triangles+view->meshes[mesh].quads;
        for(uint32_t leaf=0;leaf<count && leaf<8 && attempts<1024;++leaf,++attempts) {
            Messiah3dxCollisionPolygon poly;MessiahCollisionMove move={0};float center[3]={0};
            if(messiah_3dx_collision_prepare(view,mesh,(uint16_t)leaf,&poly))goto fail;
            double n=0;for(unsigned j=0;j<3;++j)n+=(double)poly.normal[j]*poly.normal[j];
            if(n<.5 || n>2)continue;
            n=sqrt(n);
            for(unsigned j=0;j<3;++j) {
                for(unsigned k=0;k<poly.corners;++k)center[j]+=poly.vertices[k][j]/poly.corners;
                move.sweep.start[j]=center[j]+(float)(8*poly.normal[j]/n);
                move.sweep.end[j]=center[j]-(float)(8*poly.normal[j]/n);
            }
            move.sweep.radius=2;
            int result=messiah_scene_move(view,&p->config,&p->scene,&p->object,&move);
            if(result)goto fail;
            if(!move.contacts)continue;
            /* move.sweep.start may be response-adjusted; reconstruct the input. */
            for(unsigned j=0;j<3;++j) {
                p->spawn[j]=p->position[j]=center[j]+(float)(8*poly.normal[j]/n);
                p->requested[j]=center[j]-(float)(8*poly.normal[j]/n);
            }
            p->ready=1;return 0;
        }
    }
fail:
    probe_free(p);return -1;
}
/* Explicit prototype controls, not reverse-engineered original locomotion. */
typedef struct {float velocity,yaw;int grounded;unsigned ticks,jumps,landings,resets;} PlayMotion;
static int play_step(CollisionProbe *p,const Messiah3dx *view,PlayMotion *motion,
    double yaw,float forward,float side,int jump) {
    PlayMotion next=*motion;float vx=(float)(cos(yaw*PI/180)*side-sin(yaw*PI/180)*forward);
    float vz=(float)(-sin(yaw*PI/180)*side-cos(yaw*PI/180)*forward);
    float length=sqrtf(vx*vx+vz*vz);if(length>1){vx/=length;vz/=length;}
    if(length>.01f)next.yaw=180+atan2f(vx,vz)*180/(float)PI;
    if(jump && next.grounded){next.velocity=260;next.grounded=0;++next.jumps;}
    next.velocity-=600.0f/60;
    MessiahCollisionMove move={0};memcpy(move.sweep.start,p->position,12);memcpy(move.sweep.end,p->position,12);
    move.sweep.end[0]+=vx*180/60;move.sweep.end[2]+=vz*180/60;
    move.sweep.end[1]+=next.velocity/60;move.sweep.radius=30;
    int rc=messiah_scene_move(view,&p->config,&p->scene,&p->object,&move);if(rc)return rc;
    int grounded=move.contacts && move.sweep.normal[1]>.55f && next.velocity<=0;
    if(next.velocity<=0) {
        MessiahCollisionMove floor={0};MessiahSceneMoveConfig ray=p->config;ray.mode=0;ray.iterations=1;
        memcpy(floor.sweep.start,move.position,12);memcpy(floor.sweep.end,move.position,12);
        floor.sweep.end[1]-=34;
        rc=messiah_scene_move(view,&ray,&p->scene,&p->object,&floor);if(rc)return rc;
        if(floor.contacts && floor.sweep.normal[1]>.55f) {
            grounded=1;move.position[1]=floor.position[1]+30;
        }
    }
    if(grounded){if(!next.grounded)++next.landings;next.velocity=0;}
    else if(move.contacts && move.sweep.normal[1]<-.55f && next.velocity>0)next.velocity=0;
    next.grounded=grounded;++next.ticks;
    memcpy(p->position,move.position,12);++p->moves;p->contacts+=move.contacts;
    if(p->position[1]<p->spawn[1]-1500){memcpy(p->position,p->spawn,12);next.velocity=0;next.grounded=0;++next.resets;}
    *motion=next;return 0;
}
static int play_camera_distance(CollisionProbe *p,const Messiah3dx *view,const double target[3],
    double yaw,double pitch,double requested,double *distance) {
    MessiahCollisionMove move={0};double y=yaw*PI/180,x=pitch*PI/180;
    double offset[3]={sin(y)*cos(x),sin(x),cos(y)*cos(x)};
    for(unsigned i=0;i<3;++i){move.sweep.start[i]=(float)target[i];move.sweep.end[i]=(float)(target[i]+offset[i]*requested);}
    move.sweep.radius=8;
    int rc=messiah_scene_move(view,&p->config,&p->scene,&p->object,&move);if(rc)return rc;
    /* Project the hit onto the intended camera ray, preventing slide around a wall. */
    double d=0;for(unsigned i=0;i<3;++i)d+=(move.position[i]-target[i])*offset[i];
    *distance=fmax(1,fmin(requested,d));return 0;
}
static void probe_draw(const CollisionProbe *p) {
    glDisable(GL_TEXTURE_2D);glDisable(GL_DEPTH_TEST);glLineWidth(2);
    glBegin(GL_LINES);
    glColor3f(1,.25f,.25f);glVertex3fv(p->previous);glVertex3fv(p->requested);
    glColor3f(.2f,1,.3f);glVertex3fv(p->previous);glVertex3fv(p->position);
    glEnd();glColor3f(1,.85f,.1f);
    for(unsigned axis=0;axis<3;++axis) {
        glBegin(GL_LINE_LOOP);
        for(unsigned i=0;i<48;++i) {
            float point[3];memcpy(point,p->position,sizeof point);
            point[(axis+1)%3]+=2*(float)cos(2*PI*i/48);point[(axis+2)%3]+=2*(float)sin(2*PI*i/48);
            glVertex3fv(point);
        }
        glEnd();
    }
    glPointSize(8);glBegin(GL_POINTS);glColor3f(.2f,.6f,1);glVertex3fv(p->spawn);
    glColor3f(1,.25f,.25f);glVertex3fv(p->requested);glEnd();
    glLineWidth(1);glColor3f(1,1,1);glEnable(GL_DEPTH_TEST);glEnable(GL_TEXTURE_2D);
}
int main(int argc,char **argv) {
    if(argc<2) {fprintf(stderr,"usage: %s model.3dx [frames=0] [diagnostic_fps=0] [capture.ppm] [--collision-demo]\n       or: scene.3dx --play APP_DIR [frames=0] [capture.ppm|-] [--demo]\n",argv[0]);return 2;}
    int play=argc>2 && !strcmp(argv[2],"--play"),play_demo=0;
    unsigned limit=0;double fps=0;char *end;const char *capture=NULL,*app=NULL;
    int demo=0;
    if(play) {
        if(argc<4 || argc>7)return 2;
        app=argv[3];fps=15;
        if(argc>4){unsigned long n=strtoul(argv[4],&end,10);if(!argv[4][0]||*end||n>1000000)return 2;limit=(unsigned)n;}
        if(argc>5 && strcmp(argv[5],"-"))capture=argv[5];
        if(argc>6){if(strcmp(argv[6],"--demo") || !limit)return 2;play_demo=1;}
        if(capture && !limit)return 2;
    } else {
        if(argc>2) {unsigned long n=strtoul(argv[2],&end,10);if(!argv[2][0]||*end||n>1000000)return 2;limit=(unsigned)n;}
        if(argc>3) {fps=strtod(argv[3],&end);if(!argv[3][0]||*end||!isfinite(fps)||fps<0||fps>1000)return 2;}
        if(argc>4){if(!limit)return 2;capture=argv[4];}
        demo=argc>5 && !strcmp(argv[5],"--collision-demo");
        if(argc>6 || (argc>5 && !demo))return 2;
    }
    PlayInput controller={0};int play_paused=0;
    PlayActor *bob=NULL;PlayMotion motion={0};double accumulator=0;int jump_pending=0;
    CollisionProbe probe={0};
    int result=1,initialized=0;size_t size=0;unsigned frames=0,animated=0;
    uint8_t *data=read_file(argv[1],&size);char *directory=directory_of(argv[1]);
    MessiahMesh *meshes=NULL;MessiahTexture *descs=NULL;Texture *textures=NULL;Messiah3dx view={0};
    SDL_Window *window=NULL;SDL_GLContext context=NULL;
    if(!data||size<128||!directory)goto cleanup;
    unsigned nm=data[2]|(unsigned)data[3]<<8,nt=data[16]|(unsigned)data[17]<<8;
    meshes=calloc(nm?nm:1,sizeof(*meshes));descs=calloc(nt?nt:1,sizeof(*descs));textures=calloc(nt?nt:1,sizeof(*textures));
    if(!meshes||!descs||!textures||messiah_3dx_open(&view,data,size,meshes,nm,descs,nt))goto cleanup;
    double lo[3]={INFINITY,INFINITY,INFINITY},hi[3]={-INFINITY,-INFINITY,-INFINITY},target[3],center[3],radius=0;
    uint64_t vertices=0,triangles=0;
    for(unsigned i=0;i<nm;++i) {
        vertices+=meshes[i].vertices;triangles+=meshes[i].triangles+(uint64_t)meshes[i].quads*2;
        for(unsigned j=0;j<meshes[i].vertices;++j) {
            float local[3];double world[3];messiah_3dx_vertex(&view,i,j,local,world);
            for(unsigned k=0;k<3;++k){lo[k]=fmin(lo[k],world[k]);hi[k]=fmax(hi[k],world[k]);}
        }
    }
    if(!vertices||!triangles)goto cleanup;
    for(unsigned k=0;k<3;++k){center[k]=target[k]=(lo[k]+hi[k])*.5;radius+=(hi[k]-lo[k])*(hi[k]-lo[k]);}
    radius=fmax(sqrt(radius)*.5,1);
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER))goto cleanup;
    initialized=1;SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);
    window=SDL_CreateWindow("Messiah native C | drag: orbit | wheel: zoom | WASD/QE | C: collision probe | Space: pause | arrows: step | Home: reset",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1100,800,SDL_WINDOW_OPENGL|SDL_WINDOW_RESIZABLE);
    if(!window || !(context=SDL_GL_CreateContext(window)))goto cleanup;
    SDL_GL_SetSwapInterval(1);glEnable(GL_DEPTH_TEST);glEnable(GL_TEXTURE_2D);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glClearColor(.07f,.09f,.12f,1);
    GLint max_texture;glGetIntegerv(GL_MAX_TEXTURE_SIZE,&max_texture);
    for(unsigned i=0;i<nt;++i) {
        Texture *t=&textures[i];
        if(load_texture(t,&view,i,directory) || t->width>(unsigned)max_texture || t->height>(unsigned)max_texture) {
            fprintf(stderr,"cannot load native material %u\n",i);goto cleanup;
        }
        animated+=(unsigned)t->animated;
        glGenTextures(1,&t->id);glBindTexture(GL_TEXTURE_2D,t->id);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,(GLsizei)t->width,(GLsizei)t->height,0,GL_RGB,GL_UNSIGNED_BYTE,t->rgb);
    }
    GLuint list=glGenLists(1);glNewList(list,GL_COMPILE);
    for(unsigned mat=0;mat<nt;++mat) {
        glBindTexture(GL_TEXTURE_2D,textures[mat].id);glBegin(GL_TRIANGLES);
        for(unsigned i=0;i<nm;++i)for(int q=0;q<2;++q)for(unsigned j=0;j<(q?meshes[i].quads:meshes[i].triangles);++j) {
            uint16_t ids[4];float uv[8];int32_t material;messiah_3dx_polygon(&view,i,q,j,ids,uv,&material);
            if(material!=(int32_t)mat)continue;
            const unsigned order[]={0,1,3,1,2,3};
            for(unsigned k=0;k<(q?6u:3u);++k) {
                unsigned corner=q?order[k]:k;float local[3];double world[3];
                messiah_3dx_vertex(&view,i,ids[corner],local,world);glTexCoord2fv(uv+corner*2);glVertex3dv(world);
            }
        }
        glEnd();
    }
    glEndList();
    double yaw=35,pitch=20,distance=radius*2.8,position=0;
    double last=(double)SDL_GetPerformanceCounter()/SDL_GetPerformanceFrequency();
    int running=1,paused=0;
    if(demo) {
        if(probe_init(&probe,&view) || probe_move(&probe,&view,probe.requested))goto cleanup;
        probe.active=1;distance=40;
        for(unsigned j=0;j<3;++j)target[j]=probe.position[j];
        SDL_SetWindowTitle(window,"Messiah collision probe | yellow: sphere | red: requested | green: actual | blue: start");
    }
    if(play) {
        if(probe_workspace(&probe,&view) || messiah_3dx_spawn_point(data,size,probe.spawn)){fprintf(stderr,"play: workspace/spawn failed\n");goto cleanup;}
        probe.spawn[1]+=60;memcpy(probe.position,probe.spawn,12);probe.ready=1;
        play_input_init(&controller);
        bob=play_actor_create(app);if(!bob){fprintf(stderr,"play: Bob load failed\n");goto cleanup;}
        distance=220;yaw=180;pitch=15;
        for(unsigned j=0;j<3;++j)target[j]=probe.position[j];
        SDL_SetWindowTitle(window,"Messiah prototype | WASD: move | Space: jump | drag: camera | R: respawn | Esc: exit");
        last=(double)SDL_GetPerformanceCounter()/SDL_GetPerformanceFrequency();
    }
    while(running) {
        double now=(double)SDL_GetPerformanceCounter()/SDL_GetPerformanceFrequency(),dt=now-last;last=now;
        SDL_Event event;
        while(SDL_PollEvent(&event)) {
            if(play)play_input_event(&controller,&event);
            if(event.type==SDL_QUIT)running=0;
            if(event.type==SDL_MOUSEMOTION&&(event.motion.state&SDL_BUTTON_LMASK)) {yaw+=event.motion.xrel*.3;pitch=fmax(-89,fmin(89,pitch+event.motion.yrel*.3));}
            if(event.type==SDL_MOUSEWHEEL) {
                double steps=event.wheel.preciseY?event.wheel.preciseY:event.wheel.y;
                if(event.wheel.direction==SDL_MOUSEWHEEL_FLIPPED)steps=-steps;
                distance=fmax(play?60:(probe.active?2:radius*.02),fmin(radius*100,distance*exp(-fmax(-100,fmin(100,steps))*.12)));
            }
            if(event.type==SDL_KEYDOWN&&!event.key.repeat) {
                if(event.key.keysym.sym==SDLK_ESCAPE)running=0;
                if(event.key.keysym.sym==SDLK_SPACE && play)jump_pending=1;
                if(event.key.keysym.sym==SDLK_p && play)controller.pause=1;
                if(event.key.keysym.sym==SDLK_c && !play) {
                    if(!probe.ready && probe_init(&probe,&view))fprintf(stderr,"No collision probe contact found in this scene\n");
                    if(probe.ready) {
                        probe.active=!probe.active;
                        if(probe.active) {
                            memcpy(probe.position,probe.spawn,sizeof probe.position);
                            memcpy(probe.previous,probe.spawn,sizeof probe.previous);
                            memcpy(probe.requested,probe.spawn,sizeof probe.requested);distance=40;
                            for(unsigned j=0;j<3;++j)target[j]=probe.position[j];
                        }
                        SDL_SetWindowTitle(window,probe.active?"Messiah collision probe | WASD/QE: move | R: reset | C: exit | no gravity":"Messiah native viewer | C: collision probe");
                    }
                }
                if(event.key.keysym.sym==SDLK_r && (probe.active || play)) {
                    motion.velocity=0;motion.grounded=0;++motion.resets;
                    memcpy(probe.position,probe.spawn,sizeof probe.position);memcpy(probe.previous,probe.spawn,sizeof probe.previous);
                    memcpy(probe.requested,probe.spawn,sizeof probe.requested);
                }
                if(event.key.keysym.sym==SDLK_SPACE && !play)paused=!paused;
                if(event.key.keysym.sym==SDLK_RIGHT){position=floor(position)+1;paused=1;}
                if(event.key.keysym.sym==SDLK_LEFT){position=fmax(0,floor(position)-1);paused=1;}
                if(event.key.keysym.sym==SDLK_HOME && !play){memcpy(target,center,sizeof(target));yaw=35;pitch=20;distance=probe.active?40:radius*2.8;}
            }
        }
        if(play) {
            play_input_poll(&controller);
            if(controller.pause){play_paused=!play_paused;controller.pause=0;}
            if(controller.reset){memcpy(probe.position,probe.spawn,12);motion.velocity=0;motion.grounded=0;++motion.resets;controller.reset=0;}
            if(controller.jump){jump_pending=1;controller.jump=0;}
            if(play_paused)jump_pending=0;
            else {yaw+=controller.look_x*120*fmin(dt,.1);pitch=fmax(-70,fmin(80,pitch+controller.look_y*90*fmin(dt,.1)));}
            SDL_SetWindowTitle(window,play_paused?"Messiah - paused | Options / P: resume":"Messiah | WASD / left stick: move | Space / Cross: jump | right stick: camera | Options / P: pause");
        }
        const Uint8 *keys=SDL_GetKeyboardState(NULL);double matrix[16];
        camera(matrix,target,distance,yaw,pitch);
        if(play) {
            accumulator+=play_paused?0:(play_demo?1.0/60:fmin(dt,.1));
            while(accumulator>=1.0/60) {
                float forward=keys[SDL_SCANCODE_W]-keys[SDL_SCANCODE_S]-controller.move_y,side=keys[SDL_SCANCODE_D]-keys[SDL_SCANCODE_A]+controller.move_x;
                int jump=jump_pending;jump_pending=0;
                if(play_demo){forward=motion.ticks>=60 && motion.ticks<150;side=0;jump=motion.ticks==90;}
                float old_position[3];memcpy(old_position,probe.position,12);
                unsigned old_resets=motion.resets;
                int step_status=play_step(&probe,&view,&motion,yaw,forward,side,jump);
                if(step_status){fprintf(stderr,"play: step %u failed %d at %g,%g,%g\n",motion.ticks,step_status,probe.position[0],probe.position[1],probe.position[2]);goto cleanup;}
                float travel=motion.resets==old_resets?hypotf(probe.position[0]-old_position[0],probe.position[2]-old_position[2]):0;
                play_actor_tick(bob,travel,motion.grounded);
                accumulator-=1.0/60;
            }
            for(unsigned k=0;k<3;++k)target[k]=probe.position[k];
        }
        float desired[3];int moving=0;
        for(unsigned k=0;k<3;++k) {
            double input=matrix[k*4]*(keys[SDL_SCANCODE_D]-keys[SDL_SCANCODE_A])-matrix[k*4+2]*(keys[SDL_SCANCODE_W]-keys[SDL_SCANCODE_S])+(k==1?(keys[SDL_SCANCODE_E]-keys[SDL_SCANCODE_Q]):0);
            if(input!=0)moving=1;
            if(probe.active)desired[k]=probe.position[k]+(float)(16*fmin(dt,.1)*input);
            else if(!play)target[k]+=radius*fmin(dt,.1)*input;
        }
        if(probe.active) {
            if(moving && probe_move(&probe,&view,desired))goto cleanup;
            for(unsigned k=0;k<3;++k)target[k]=probe.position[k];
        }
        if(!paused)position+=dt*fps;
        for(unsigned i=0;i<nt;++i)if(textures[i].animated) {
            Texture *t=&textures[i];unsigned frame=(unsigned)fmod(floor(position),t->stm.frames);
            if(frame==t->frame)continue;
            if(messiah_stm_frame(&t->stm,frame,t->indices,(size_t)t->width*t->height))goto cleanup;
            expand_rgb(t,t->file+t->stm.palette_offset,t->indices);t->frame=frame;++t->updates;
            glBindTexture(GL_TEXTURE_2D,t->id);glTexSubImage2D(GL_TEXTURE_2D,0,0,0,(GLsizei)t->width,(GLsizei)t->height,GL_RGB,GL_UNSIGNED_BYTE,t->rgb);
        }
        int w,h;SDL_GL_GetDrawableSize(window,&w,&h);if(w<1)w=1;if(h<1)h=1;
        glViewport(0,0,w,h);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glMatrixMode(GL_PROJECTION);glLoadIdentity();double near=play?1:(probe.active?.05:radius*.001),top=near*tan(25*PI/180),right=top*w/h;
        glFrustum(-right,right,-top,top,near,radius*220);
        double draw_distance=distance;
        if(play && play_camera_distance(&probe,&view,target,yaw,pitch,distance,&draw_distance))goto cleanup;
        camera(matrix,target,draw_distance,yaw,pitch);glMatrixMode(GL_MODELVIEW);glLoadMatrixd(matrix);glCallList(list);
        if(probe.active)probe_draw(&probe);
        if(play) {
            float feet[3]={probe.position[0],probe.position[1]-30,probe.position[2]};
            if(play_actor_draw(bob,feet,motion.yaw,motion.ticks)){fprintf(stderr,"play: Bob draw failed\n");goto cleanup;}
        }
        ++frames;
        if(play_demo && capture && (frames==80 || frames==110)) {
            char sample[4096];int n=snprintf(sample,sizeof sample,"%s.%s.ppm",capture,frames==80?"walk":"air");
            if(n<0 || (size_t)n>=sizeof sample || screenshot(sample,w,h))goto cleanup;
        }
        if(limit&&frames>=limit) {if(capture&&screenshot(capture,w,h))goto cleanup;running=0;}
        SDL_GL_SwapWindow(window);SDL_Delay(1);
    }
    /* Actual driver readback, including the final animated frames. */
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    for(unsigned i=0;i<nt;++i) {
        Texture *t=&textures[i];size_t count=(size_t)t->width*t->height*3;uint8_t *copy=malloc(count);
        if(!copy)goto cleanup;
        glBindTexture(GL_TEXTURE_2D,t->id);glGetTexImage(GL_TEXTURE_2D,0,GL_RGB,GL_UNSIGNED_BYTE,copy);
        int mismatch=memcmp(copy,t->rgb,count);free(copy);if(mismatch)goto cleanup;
        if(t->animated)printf("material=%u frame=%u uploads=%u\n",i,t->frame,t->updates);
    }
    if(glGetError()!=GL_NO_ERROR)goto cleanup;
    printf("native_C meshes=%u vertices=%llu triangles=%llu textures=%u animated=%u frames=%u readback=PASS renderer=%s diagnostic_fps=%g\n",nm,(unsigned long long)vertices,(unsigned long long)triangles,nt,animated,frames,glGetString(GL_RENDERER),fps);
    if(probe.ready && !play)printf("collision_probe moves=%u contacts=%u mode=%s\n",probe.moves,probe.contacts,demo?"demo":"interactive");
    if(play)printf("play_prototype ticks=%u jumps=%u landings=%u resets=%u grounded=%d position=%g,%g,%g contacts=%u\n",motion.ticks,motion.jumps,motion.landings,motion.resets,motion.grounded,probe.position[0],probe.position[1],probe.position[2],probe.contacts);
    if(play_demo && (motion.jumps!=1 || motion.landings!=2 || motion.resets || !motion.grounded ||
        hypot(probe.position[0]-probe.spawn[0],probe.position[2]-probe.spawn[2])<100)) {
        fprintf(stderr,"play: demo movement/jump/ground assertions failed\n");goto cleanup;
    }
    result=0;
cleanup:
    play_input_close(&controller);
    play_actor_destroy(bob);
    probe_free(&probe);
    if(result)fprintf(stderr,"Native viewer failed%s%s\n",initialized?": ":"",initialized?SDL_GetError():"");
    if(context)SDL_GL_DeleteContext(context);
    if(window)SDL_DestroyWindow(window);
    if(initialized)SDL_Quit();
    if(textures)for(unsigned i=0;i<view.texture_count;++i){free(textures[i].file);free(textures[i].rgb);free(textures[i].indices);}
    free(textures);free(descs);free(meshes);free(data);free(directory);return result;
}
