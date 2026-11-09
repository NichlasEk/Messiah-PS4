/* Host startup resource preflight. Geometry readiness is not scene activation. */
#include "messiah_scn.h"
#include "messiah_3dx.h"
#include "messiah_collision.h"
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

typedef struct {
    char *path;
    uint8_t *bytes;
    MessiahMesh *meshes;
    MessiahTexture *textures;
    Messiah3dx model;
    size_t tree_nodes;
} Scene;

static uint8_t *read_blob(const char *path,size_t *size) {
    FILE *f=fopen(path,"rb");
    if (!f) return NULL;
    if (fseek(f,0,SEEK_END)) {fclose(f);return NULL;}
    long n=ftell(f);
    if (n<0 || n>256*1024*1024) {fclose(f);return NULL;}
    rewind(f);
    uint8_t *p=malloc(n?(size_t)n:1);
    if (!p || fread(p,1,(size_t)n,f)!=(size_t)n) {free(p);fclose(f);return NULL;}
    fclose(f);*size=(size_t)n;return p;
}

/* Windows assets use case-insensitive filenames. Ambiguity is an error,
 * rather than dependence on directory iteration order on a Linux host. */
static char *resolve(const char *directory,const char *name) {
    if (strchr(name,'/') || strchr(name,'\\') || !strcmp(name,".") || !strcmp(name,"..")) return NULL;
    DIR *dir=opendir(directory);if (!dir) return NULL;
    char *path=NULL;struct dirent *entry;
    while ((entry=readdir(dir))) {
        if (strcasecmp(entry->d_name,name)) continue;
        if (path) {free(path);path=NULL;break;}
        size_t n=strlen(directory)+strlen(entry->d_name)+2;
        path=malloc(n);if (!path) break;
        snprintf(path,n,"%s/%s",directory,entry->d_name);
    }
    closedir(dir);return path;
}

static int prepare(Scene *scene) {
    size_t size=0;
    scene->bytes=read_blob(scene->path,&size);
    if (!scene->bytes || size<128) return -1;
    const uint8_t *p=scene->bytes;
    unsigned meshes=p[2]|(unsigned)p[3]<<8,textures=p[16]|(unsigned)p[17]<<8;
    scene->meshes=calloc(meshes?meshes:1,sizeof(*scene->meshes));
    scene->textures=calloc(textures?textures:1,sizeof(*scene->textures));
    if (!scene->meshes || !scene->textures || messiah_3dx_open(&scene->model,p,size,
        scene->meshes,meshes,scene->textures,textures)) return -1;
    for (unsigned i=0;i<=meshes;++i) {
        const uint8_t *tree;size_t bytes,count=0,consumed=0;
        if (messiah_3dx_collision_tree(&scene->model,i,&tree,&bytes)) return -1;
        int status=messiah_collision_tree_load(tree,bytes,NULL,0,&count,&consumed);
        if ((status && status!=-2) || count>1000000) return -1;
        MessiahCollisionNode *nodes=calloc(count?count:1,sizeof(*nodes));
        if (!nodes) return -1;
        status=messiah_collision_tree_load(tree,bytes,nodes,count,&count,&consumed);
        free(nodes);
        if (status) return -1;
        scene->tree_nodes+=count;
    }
    return 0;
}

int main(int argc,char **argv) {
    if (argc!=3) {fprintf(stderr,"Usage: %s level.scn 3dx-directory\n",argv[0]);return 2;}
    size_t size=0,prepared=0,spawns=0;int result=1;
    uint8_t *data=read_blob(argv[1],&size);MessiahScn view={0};Scene *scenes=NULL;MessiahScnInitial *states=NULL;
    if (!data || messiah_scn_open(data,size,&view)) {
        fprintf(stderr,"SCN invalid or unreadable: %s\n",argv[1]);goto done;
    }
    scenes=calloc(view.count?view.count:1,sizeof(*scenes));if (!scenes) goto done;
    states=calloc(view.count?view.count:1,sizeof(*states));if (!states) goto done;
    for (size_t i=0;i<view.count;++i)
        if (messiah_scn_initial(&view,i,SIZE_MAX,states+i)) goto done;
    MessiahScnRegistry registry={states,view.count,view.count?0:SIZE_MAX,view.count};
    for (size_t i=0;i<view.count;++i) {
        Scene *s=scenes+i;MessiahScnInitial *state=states+i;
        uint32_t token=0;
        if (messiah_scn_lookup(&registry,(const uint8_t *)state->entry.filename,
            strlen(state->entry.filename),&token) || token!=i+1) {
            fprintf(stderr,"Scene registry self-lookup failed: %s\n",state->entry.filename);goto done;
        }
        s->path=resolve(argv[2],state->entry.filename);
        if (!s->path) {fprintf(stderr,"Missing or ambiguous model: %s\n",state->entry.filename);goto done;}
        if (!state->entry.initial_load && !state->entry.initial_spawn) continue;
        if (prepare(s)) {fprintf(stderr,"Startup geometry invalid: %s\n",s->path);goto done;}
        ++prepared;
        printf("scene=%zu id=%u owner_flags=%u model=%s initial_load=%u initial_spawn=%u meshes=%u textures=%u tree_nodes=%zu enabled=%u loaded=%u\n",
            i,state->entry.id,state->entry.owner_flags,state->entry.filename,
            state->entry.initial_load,state->entry.initial_spawn,s->model.mesh_count,
            s->model.texture_count,s->tree_nodes,state->entry.enabled,state->loaded);
        if (state->entry.initial_spawn) {
            float point[3];int status=messiah_3dx_spawn_point(s->model.data,s->model.size,point);
            if (status<0) {fprintf(stderr,"Invalid spawn metadata: %s\n",s->path);goto done;}
            if (!status) {++spawns;printf("spawn_scene=%zu position=%.9g,%.9g,%.9g\n",i,point[0],point[1],point[2]);}
            else printf("spawn_scene=%zu position=absent\n",i);
        }
    }
    printf("PASS resource preflight: scenes=%u resolved=%u prepared=%zu spawn_points=%zu\n",
        view.count,view.count,prepared,spawns);
    puts("Resources retained together until exit. Scene postprocessing, activation, actor registration and scheduler remain pending.");
    result=0;
done:
    if (scenes) for (size_t i=0;i<view.count;++i) {
        free(scenes[i].textures);free(scenes[i].meshes);free(scenes[i].bytes);free(scenes[i].path);
    }
    free(states);free(scenes);free(data);return result;
}
