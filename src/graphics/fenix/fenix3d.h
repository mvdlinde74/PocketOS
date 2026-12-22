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
struct surface_t {
    uint16_t* data;size_t capacity;int width,height,stride;
    // Optional tile of a larger view: the camera projects to view_width x
    // view_height and this surface receives the part starting at origin_x/y.
    // Zero means the surface is the whole view. A small depth buffer can then
    // serve a large frame, one horizontal band at a time. Tiles that also split
    // the width match exactly only with perspective_step 1.
    // Views, surfaces and origins are limited to 2^20 pixels per axis.
    int view_width=0,view_height=0,origin_x=0,origin_y=0;
};
struct texture_t {const uint16_t* data;size_t capacity;int width,height;};
struct camera_t {
    vertex_3d_t pos{0,0,-5};float focal_length=50,sensor_height=36,near_plane=.05f;
    vertex_3d_t rotate{0,0,0}; // camera orientation, same X/Y/Z order as models
};
struct config_t {
    bool show_textures=true,backface_culling=true,flat_shading=true;float intensity=1.f;
    // World-space direction towards the light, of any length. Zero keeps the
    // original headlight, which follows the camera. Ambient is the share of light in full shadow.
    vertex_3d_t light{0,0,0};float ambient=0.f;
    // False keeps earlier depth values, so several models share one scene.
    bool clear_depth=true;
    // Pixels between exact perspective divides; linear in between. 1 is exact.
    int perspective_step=1;
};
// A projected, near-clipped face. A convex clipped triangle is at most
// four vertices; retain source order and exact float coordinates.
struct prepared_face_t {
    triangle_point_t points[4];
    uint32_t light;
    unsigned count;
    float min_y,max_y;
};
// Caller-owned scratch, reused every frame; no allocation or texture copy.
// Capacity of model.nof_triangles suffices, even with near-plane clipping.
struct prepared_model_t {
    prepared_face_t* faces;
    size_t capacity,count=0;
    int view_width=0,view_height=0;
};
bool fenix3d_prepare_model(const config_t&,int view_width,int view_height,
                           const model_t&,const camera_t&,prepared_model_t&);
bool fenix3d_render_prepared(const config_t&,surface_t,const prepared_model_t&,
                            const texture_t*,float* depth=nullptr,size_t depth_capacity=0);
struct render_stats_t {uint32_t triangles_rendered=0,triangles_skipped=0;};
// The depth buffer is optional. If supplied, capacity must be width*height
// floats; it is cleared each call unless clear_depth is false. Without depth, caller supplies convex
// culled or correctly preordered geometry. The caller clears the surface.
// Near-plane clipping is performed before projection; render stats count
// original input faces, even when a clipped face becomes two triangles.
bool fenix3d_render_model(const config_t&,surface_t, const model_t&,const texture_t*,
                         const camera_t&,float* depth=nullptr,size_t depth_capacity=0,
                         render_stats_t* stats=nullptr);
}
