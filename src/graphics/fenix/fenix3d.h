#pragma once
// Fenix 3D engine (C) Vincent Teuben 2024. MIT within PocketOS,
// by explicit authorization of its original author.
#include <stdint.h>
#include <stddef.h>
namespace fenix {
struct vertex_3d_t {float x,y,z;};
struct vertex_2d_t {float u,v;};
struct triangle_point_t {vertex_3d_t pos;vertex_2d_t tc;};
struct triangle_face_t {triangle_point_t v0,v1,v2;vertex_3d_t normal;};
struct transformation_t {
    vertex_3d_t translate{0,0,0},rotate{0,0,0},scale{1,1,1};
};
struct model_t {uint32_t nof_triangles;const triangle_face_t* triangles;transformation_t trans;};
struct surface_t {uint16_t* data;size_t capacity;int width,height,stride;};
struct texture_t {const uint16_t* data;size_t capacity;int width,height;};
struct camera_t {vertex_3d_t pos{0,0,-5};float focal_length=50,sensor_height=36,near_plane=.05f;};
struct config_t {bool show_textures=true,backface_culling=true,flat_shading=true;float intensity=1.f;};
struct render_stats_t {uint32_t triangles_rendered=0,triangles_skipped=0;};
// The depth buffer is optional. If supplied, capacity must be width*height
// floats; it is cleared each call. Without depth, caller supplies convex
// culled or correctly preordered geometry. The caller clears the surface.
// Near-plane clipping is performed before projection; render stats count
// original input faces, even when a clipped face becomes two triangles.
bool fenix3d_render_model(const config_t&,surface_t, const model_t&,const texture_t*,
                         const camera_t&,float* depth=nullptr,size_t depth_capacity=0,
                         render_stats_t* stats=nullptr);
}
