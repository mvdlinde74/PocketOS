#include "graphics/rgb565_display.h"
#include "graphics/rasta/include/rasta.h"
#include "graphics/kehmra/include/kehmra.h"
#include "apps/fenix/scene.h"
#include "graphics_fixture.h"
#include <assert.h>
#include <stdio.h>
#include <vector>
#include <chrono>
#include <fstream>
#include <string>

using namespace pocketos_graphics::native;
constexpr uint16_t B=0x0000,R=0xf800,G=0x07e0,W=0xffff,Guard=0xa55a;
static void raster_fixture(){
    uint16_t storage[22];for(auto& x:storage)x=Guard;
    pocketos_graphics::RGB565Display d(storage+1,20,4,4,5);
    Rasta r(d);r.clear(B);r.fill_rect(-1,1,3,2,R);
    const uint16_t expected[]={B,B,B,B,R,R,B,B,R,R,B,B,B,B,B,B};
    assert(graphics_test::matches_rgb565(storage+1,20,4,4,5,expected));
    for(int i=0;i<4;++i)assert(storage[i*5+5]==Guard);
    assert(storage[0]==Guard&&storage[21]==Guard);
}
static void vector_fixture(){
    uint16_t storage[22];for(auto& x:storage)x=Guard;
    pocketos_graphics::RGB565Display r(storage+1,20,4,4,5);
    Rasta raster(r);raster.clear(B);
    pocketos_graphics::RGB565Display d(storage+1,20,4,4,5,true);
    Kehmra k(d);KehmraPaint p;p.fill=0x00ff00ff;
    k.rect(1,1,2,2,p);assert(k.status()==KehmraStatus::ok);
    // Geometry covers exactly four whole pixel cells, no antialiased edge fraction.
    const uint16_t expected[]={B,B,B,B,B,G,G,B,B,G,G,B,B,B,B,B};
    assert(graphics_test::matches_rgb565(storage+1,20,4,4,5,expected));
    assert(d.get_pixel(1,1)==0x00ff00ff);
    for(int i=0;i<4;++i)assert(storage[i*5+5]==Guard);
    assert(storage[0]==Guard&&storage[21]==Guard);
}
static void fenix_fixture(){
    uint16_t storage[22];for(auto& x:storage)x=Guard;
    for(int y=0;y<4;++y)for(int x=0;x<4;++x)storage[1+y*5+x]=B;
    const fenix::triangle_face_t face{{{-1,1,0},{0,0}},{{1,1,0},{1,0}},{{-1,-1,0},{0,1}},{0,0,-1}};
    fenix::model_t model{1,&face,{}};
    fenix::surface_t s{storage+1,20,4,4,5};
    fenix::camera_t cam{{0,0,-1},2,2,.05f};
    const fenix::texture_t tex{&W,1,1,1};
    fenix::config_t cfg{};cfg.flat_shading=false;
    fenix::render_stats_t stats{};
    float depth[16];
    assert(fenix::fenix3d_render_model(cfg,s,model,&tex,cam,depth,16,&stats));
    assert(stats.triangles_rendered==1&&stats.triangles_skipped==0);
    // Pixel centers with x+y <= 3 lie within the triangle.
    const uint16_t expected[]={W,W,W,W,W,W,W,B,W,W,B,B,W,B,B,B};
    assert(graphics_test::matches_rgb565(storage+1,20,4,4,5,expected));
    assert(!fenix::fenix3d_render_model(cfg,s,model,&tex,cam,depth,15));
    assert(!fenix::fenix3d_render_model(cfg,{storage+1,19,4,4,5},model,&tex,cam));
    for(int i=0;i<4;++i)assert(storage[i*5+5]==Guard);
    assert(storage[0]==Guard&&storage[21]==Guard);
    // A translated triangle behind the near plane does not draw.
    model.trans.translate.z=-2;
    assert(fenix::fenix3d_render_model(cfg,s,model,&tex,cam,nullptr,0,&stats));
    assert(stats.triangles_skipped==1);
    // Near red versus pre-ordered far white: depth is tested independently
    // using different 1x2 texture rows, constant UV per face.
    auto near=face,far=face;
    near.v0.tc=near.v1.tc=near.v2.tc={0,0};
    far.v0.tc=far.v1.tc=far.v2.tc={0,1};
    far.v0.pos={-2,2,1};far.v1.pos={2,2,1};far.v2.pos={-2,-2,1};
    const fenix::triangle_face_t pair[]={near,far};
    const uint16_t texels[]={R,W};
    fenix::texture_t colors{texels,2,1,2};
    model={2,pair,{}};
    assert(fenix::fenix3d_render_model(cfg,s,model,&colors,cam,depth,16));
    const uint16_t expected_depth[]={R,R,R,R,R,R,R,B,R,R,B,B,R,B,B,B};
    assert(graphics_test::matches_rgb565(storage+1,20,4,4,5,expected_depth));
}
static void crown_scene(int w,int h,const char* image){
    const size_t n=size_t(w)*h;
    std::vector<uint16_t> pixels(n+2,Guard);
    pocketos_fenix::Scene scene{w,h,.9f,3.14f/4.f,false};
    const auto start=std::chrono::steady_clock::now();
    for(int i=0;i<10;++i)assert(pocketos_fenix::render(&scene,pixels.data()+1));
    const auto elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()/10;
    const auto first=pixels;
    size_t background=0,painted=0;
    for(size_t i=1;i<=n;++i){if(pixels[i]==0x8410)++background;else ++painted;}
    assert(background>n/3&&painted>n/100);
    assert(pixels.front()==Guard&&pixels.back()==Guard);
    if(image){
        std::ofstream out(image,std::ios::binary);out<<"P6\n"<<w<<" "<<h<<"\n255\n";
        for(size_t i=1;i<=n;++i){
            const auto p=pixels[i];
            unsigned r=p>>11,g=(p>>5)&63,b=p&31;
            const char rgb[]={char(r<<3|r>>2),char(g<<2|g>>4),char(b<<3|b>>2)};
            out.write(rgb,3);
        }
    }
    scene.angle_x+=.5f;scene.angle_y+=.3f;
    assert(pocketos_fenix::render(&scene,pixels.data()+1));assert(pixels!=first);
    scene.paths=true;assert(pocketos_fenix::render(&scene,pixels.data()+1));
    bool red=false,green=false,gold=false;
    for(size_t i=1;i<=n;++i){red|=pixels[i]==R;green|=pixels[i]==G;gold|=pixels[i]==0xfea0;}
    assert(red&&green&&gold);assert(pixels.front()==Guard&&pixels.back()==Guard);
    printf("FENIX %dx%d: %.2f ms/frame (host only), RASTA + KEHMRA verification PASS\n",w,h,elapsed);
}
int main(int argc,char** argv){
    raster_fixture();vector_fixture();fenix_fixture();
    crown_scene(800,480,argc>1?argv[1]:nullptr);
    crown_scene(480,800,nullptr);crown_scene(1600,960,nullptr);crown_scene(240,135,nullptr);
    puts("Native graphics: exact RGB565 fixtures, depth, clipping, guards and animation PASS");
}
