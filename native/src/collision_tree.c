#include "messiah_collision.h"
#include <math.h>
#include <string.h>

static int finite_sphere(const float center[3],float radius) {
    return center && isfinite(center[0]) && isfinite(center[1]) &&
        isfinite(center[2]) && isfinite(radius) && radius>=0;
}

static uint32_t read32(const uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static float read_float(const uint8_t *p) {
    uint32_t bits=read32(p); float value;
    memcpy(&value,&bits,4); return value;
}
int messiah_collision_tree_load(const void *data,size_t size,MessiahCollisionNode *nodes,
    size_t capacity,size_t *count,size_t *consumed) {
    const uint8_t *bytes=data;
    size_t n;
    if (!count || !consumed) return -1;
    *count=0; *consumed=0;
    if (!data || size<4 || (!nodes && capacity)) return -1;
    n=read32(bytes);
    if (n>(size-4)/24) return -1;
    for (size_t i=0;i<n;++i) {
        const uint8_t *p=bytes+4+i*24;
        MessiahCollisionNode node;
        uint32_t left=read32(p+16),right=read32(p+20);
        for (unsigned j=0;j<3;++j) node.center[j]=read_float(p+j*4);
        node.radius=read_float(p+12);
        if (!finite_sphere(node.center,node.radius) || (left && (left>=n || right>=n))) return -1;
        node.left=left?left:SIZE_MAX; node.right=left?right:0;
        node.leaf=left?0:(uint16_t)right;
        if (i<capacity) nodes[i]=node;
    }
    *count=n; *consumed=4+n*24;
    return n>capacity?-2:0;
}

int messiah_collision_candidates(const MessiahCollisionNode *nodes,size_t node_count,
    size_t root,const float center[3],float radius,uint16_t *output,size_t capacity,
    size_t *stack,size_t stack_capacity,size_t budget,size_t *count) {
    size_t pending=0;
    if (!count) return -1;
    *count=0;
    if (!nodes || root>=node_count || !finite_sphere(center,radius) ||
        (!output && capacity) || (!stack && stack_capacity)) return -1;
    if (!stack_capacity) return -2;
    stack[pending++]=root;
    while (pending) {
        size_t index=stack[--pending];
        const MessiahCollisionNode *node;
        long double x,y,z,r,distance;
        if (!budget) return -2;
        --budget;
        if (index>=node_count) return -1;
        node=&nodes[index];
        if (!finite_sphere(node->center,node->radius)) return -1;
        z=(long double)center[2]-node->center[2];
        y=(long double)center[1]-node->center[1];
        x=(long double)center[0]-node->center[0];
        distance=(z*z+y*y)+x*x;
        r=(long double)node->radius+radius;
        if (r*r<=distance) continue;
        if (node->left==SIZE_MAX) {
            if (*count>=capacity) return -2;
            output[(*count)++]=node->leaf;
        } else {
            if (node->left>=node_count || node->right>=node_count) return -1;
            if (stack_capacity-pending<2) return -2;
            stack[pending++]=node->right;
            stack[pending++]=node->left;
        }
    }
    return 0;
}
