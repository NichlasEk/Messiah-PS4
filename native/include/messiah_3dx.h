#ifndef MESSIAH_3DX_H
#define MESSIAH_3DX_H
#include <stddef.h>
#include <stdint.h>

typedef struct {
    char name[17];
    float position[3], matrix[9];
    uint32_t vertices, triangles, quads;
    size_t vertex_offset, triangle_offset, quad_offset;
} MessiahMesh;
typedef struct {
    char name[21];
    uint16_t width, height, bits;
    int32_t palette;
    uint8_t kind, external;
    size_t external_offset, external_size, pixel_offset, pixel_size;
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
int messiah_3dx_vertex(const Messiah3dx *view, uint32_t mesh, uint32_t vertex,
                       float local[3], double world[3]);
int messiah_3dx_polygon(const Messiah3dx *view, uint32_t mesh, int quad,
                        uint32_t polygon, uint16_t indices[4], float uv[8], int32_t *material);
#endif
