#include "fenix3d.h"
#include "../engine_runtime.h"
#include <float.h>

namespace fenix {
namespace {
// Fenix original X/Y/Z rotation order and model transforms.
struct Rotation {
    float cx,sx,cy,sy,cz,sz;
    explicit Rotation(vertex_3d_t r):cx(cosf(r.x)),sx(sinf(r.x)),
        cy(cosf(r.y)),sy(sinf(r.y)),cz(cosf(r.z)),sz(sinf(r.z)){}
    vertex_3d_t apply(vertex_3d_t v)const {
        const float y=v.y*cx-v.z*sx,z=v.y*sx+v.z*cx;
        const float x=v.x*cy+z*sy;
        return {x*cz-y*sz,x*sz+y*cz,-v.x*sy+z*cy};
    }
};
vertex_3d_t transform(vertex_3d_t v,const transformation_t& t,const Rotation& rotation){
    v=rotation.apply({v.x*t.scale.x,v.y*t.scale.y,v.z*t.scale.z});
    return {v.x+t.translate.x,v.y+t.translate.y,v.z+t.translate.z};
}
bool finite(vertex_3d_t v){return isfinite(v.x)&&isfinite(v.y)&&isfinite(v.z);}
bool project(vertex_3d_t& v,const camera_t& c,const surface_t& s){
    if(!finite(v)||v.z<c.near_plane)return false;
    // Original projection: square pixels, sensor height establishes focal scale.
    float focal=.5f*s.height*c.focal_length/c.sensor_height;
    v={s.width*.5f+v.x*focal/v.z,s.height*.5f-v.y*focal/v.z,v.z};
    return finite(v);
}
// Clip in camera space before projecting. The near plane can produce at
// most four vertices; interpolate UVs on the 3D edge (not in screen space).
// Order the intersection from low Z to high Z so shared edges compute the
// same position regardless of the adjacent face's winding.
bool intersect_near(triangle_point_t a,triangle_point_t b,float near_z,triangle_point_t& out){
    if(a.pos.z>b.pos.z){const auto tmp=a;a=b;b=tmp;}
    const float dz=b.pos.z-a.pos.z;
    if(!isfinite(dz)||dz<=0)return false;
    const float t=(near_z-a.pos.z)/dz;
    const float keep=1.f-t;
    out={{a.pos.x*keep+b.pos.x*t,a.pos.y*keep+b.pos.y*t,near_z},
         {a.tc.u*keep+b.tc.u*t,a.tc.v*keep+b.tc.v*t}};
    return finite(out.pos)&&isfinite(out.tc.u)&&isfinite(out.tc.v);
}
unsigned clip_near(const triangle_face_t& face,float near_z,triangle_point_t (&out)[4]){
    const triangle_point_t in[]={face.v0,face.v1,face.v2};
    for(const auto& v:in)
        if(!finite(v.pos)||!isfinite(v.tc.u)||!isfinite(v.tc.v))return 0;
    unsigned n=0;
    for(unsigned i=0;i<3;++i){
        const auto& a=in[(i+2)%3];const auto& b=in[i];
        const bool ai=a.pos.z>=near_z,bi=b.pos.z>=near_z;
        // Exact-plane vertices already occur in the retained polygon.
        if(ai!=bi&&a.pos.z!=near_z&&b.pos.z!=near_z){
            if(!intersect_near(a,b,near_z,out[n]))return 0;
            ++n;
        }
        if(bi)out[n++]=b;
    }
    return n;
}
float clamp(float x,float low,float high){return x<low?low:x>high?high:x;}
uint16_t modulate_color(uint16_t c,float intensity){
    intensity=clamp(intensity,0,1);
    const unsigned r=c>>11,g=(c>>5)&63,b=c&31;
    return uint16_t((unsigned(r*intensity)<<11)|(unsigned(g*intensity)<<5)|unsigned(b*intensity));
}
bool draw_textured_triangle_face(const config_t& cfg,surface_t s,const triangle_face_t& tf,
                                 const texture_t* tex,float* depth){
    const auto a=tf.v0.pos,b=tf.v1.pos,c=tf.v2.pos;
    const float denom=(b.y-c.y)*(a.x-c.x)+(c.x-b.x)*(a.y-c.y);
    if(!isfinite(denom)||fabsf(denom)<1e-6f)return false;
    const float lx=fmaxf(0,fminf(a.x,fminf(b.x,c.x))),hx=fminf(s.width-1.f,fmaxf(a.x,fmaxf(b.x,c.x)));
    const float ly=fmaxf(0,fminf(a.y,fminf(b.y,c.y))),hy=fminf(s.height-1.f,fmaxf(a.y,fmaxf(b.y,c.y)));
    if(lx>hx||ly>hy)return false;
    const int minX=int(lx),maxX=int(hx),minY=int(ly),maxY=int(hy);
    const float inv=1.f/denom,iz0=1.f/a.z,iz1=1.f/b.z,iz2=1.f/c.z;
    const float u0=tf.v0.tc.u*iz0,u1=tf.v1.tc.u*iz1,u2=tf.v2.tc.u*iz2;
    const float v0=tf.v0.tc.v*iz0,v1=tf.v1.tc.v*iz1,v2=tf.v2.tc.v*iz2;
    const float intensity=cfg.flat_shading?clamp(fabsf(tf.normal.z)*cfg.intensity,0,1):1;
    const bool textured=cfg.show_textures&&tex;
    for(int y=minY;y<=maxY;++y){
        const float py=y+.5f;
        for(int x=minX;x<=maxX;++x){
            const float px=x+.5f;
            // Original Fenix barycentric pixel-centre coverage and reciprocal depth.
            const float w0=((b.y-c.y)*(px-c.x)+(c.x-b.x)*(py-c.y))*inv;
            const float w1=((c.y-a.y)*(px-c.x)+(a.x-c.x)*(py-c.y))*inv;
            const float w2=1.f-w0-w1;
            if(w0<0||w1<0||w2<0)continue;
            const float z=1.f/(w0*iz0+w1*iz1+w2*iz2);
            const size_t di=size_t(y)*s.width+x;
            if(depth&&z>=depth[di])continue;
            uint16_t color=0x667b;
            if(textured){
                const float u=(w0*u0+w1*u1+w2*u2)*z,v=(w0*v0+w1*v1+w2*v2)*z;
                if(!isfinite(u)||!isfinite(v))continue;
                const int tx=int(clamp(u,0,1)*(tex->width-1)),ty=int(clamp(v,0,1)*(tex->height-1));
                color=tex->data[size_t(ty)*tex->width+tx];
            }
            if(depth)depth[di]=z;
            s.data[size_t(y)*s.stride+x]=modulate_color(color,intensity);
        }
    }
    return true;
}
}
bool fenix3d_render_model(const config_t& cfg,surface_t s,const model_t& model,const texture_t* tex,
                          const camera_t& cam,float* depth,size_t capacity,render_stats_t* stats){
    if(stats)*stats={};
    if(!s.data||s.width<=0||s.height<=0||s.stride<s.width||
       size_t(s.height)>s.capacity/size_t(s.stride)||(!model.triangles&&model.nof_triangles)||
       !isfinite(cam.focal_length)||cam.focal_length<=0||!isfinite(cam.sensor_height)||cam.sensor_height<=0||
       !isfinite(cam.near_plane)||cam.near_plane<=0||!finite(cam.pos)||!isfinite(cfg.intensity))return false;
    if(tex&&(!tex->data||tex->width<=0||tex->height<=0||size_t(tex->height)>tex->capacity/size_t(tex->width)))return false;
    size_t pixels=size_t(s.width)*s.height;
    if(depth){if(capacity<pixels)return false;for(size_t i=0;i<pixels;++i)depth[i]=FLT_MAX;}
    const Rotation rotation(model.trans.rotate);
    for(uint32_t i=0;i<model.nof_triangles;++i){
        triangle_face_t t=model.triangles[i]; // original mesh is immutable
        const auto scale=model.trans.scale;
        if(scale.x==0||scale.y==0||scale.z==0)return false;
        // Correct normal transform for non-uniform scaling; normals do not translate.
        t.normal=rotation.apply({t.normal.x/scale.x,t.normal.y/scale.y,t.normal.z/scale.z});
        const float n=sqrtf(t.normal.x*t.normal.x+t.normal.y*t.normal.y+t.normal.z*t.normal.z);
        bool draw=isfinite(n)&&n>0;
        if(draw){t.normal={t.normal.x/n,t.normal.y/n,t.normal.z/n};}
        if(draw){
            t.v0.pos=transform(t.v0.pos,model.trans,rotation);t.v1.pos=transform(t.v1.pos,model.trans,rotation);t.v2.pos=transform(t.v2.pos,model.trans,rotation);
            const auto v=t.v0.pos;
            if(cfg.backface_culling&&t.normal.x*(cam.pos.x-v.x)+t.normal.y*(cam.pos.y-v.y)+t.normal.z*(cam.pos.z-v.z)<=0)draw=false;
        }
        if(draw){
            const auto view=[&](vertex_3d_t p){return vertex_3d_t{
                p.x-cam.pos.x,p.y-cam.pos.y,p.z-cam.pos.z};};
            t.v0.pos=view(t.v0.pos);t.v1.pos=view(t.v1.pos);t.v2.pos=view(t.v2.pos);
            triangle_point_t polygon[4];
            unsigned count=clip_near(t,cam.near_plane,polygon);
            draw=false;
            bool projected=count>=3;
            for(unsigned j=0;j<count&&projected;++j)
                projected=project(polygon[j].pos,cam,s);
            // Fan-triangulate the convex clipped polygon. Keep rendering
            // stats in original model faces, not emitted triangles.
            if(projected)for(unsigned j=1;j+1<count;++j){
                const triangle_face_t clipped{polygon[0],polygon[j],polygon[j+1],t.normal};
                if(draw_textured_triangle_face(cfg,s,clipped,tex,depth))draw=true;
            }
        }
        if(stats){if(draw)++stats->triangles_rendered;else ++stats->triangles_skipped;}
    }
    return true;
}
}
