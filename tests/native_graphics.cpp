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
static void raster_coverage_fixture(){
    uint16_t storage[32];for(auto& x:storage)x=Guard;
    pocketos_graphics::RGB565Display d(storage+1,30,5,5,6);
    Rasta r(d);r.clear(B);r.fill_circle_aa(2,2,1,R);
    constexpr uint16_t A=0x7800,C=0x1800;
    // Original 8x8 grid, independent axis and corner coverage.
    const uint16_t disk[]={B,B,B,B,B,B,C,A,C,B,B,A,R,A,B,B,C,A,C,B,B,B,B,B,B};
    assert(graphics_test::matches_rgb565(storage+1,30,5,5,6,disk));
    r.clear(B);r.line_aa(1,2,3,2,R);
    constexpr uint16_t E=0xe000;
    const uint16_t stroke[]={B,B,B,B,B,B,B,B,B,B,B,E,R,E,B,B,B,B,B,B,B,B,B,B,B};
    assert(graphics_test::matches_rgb565(storage+1,30,5,5,6,stroke));
    for(int y=0;y<5;++y)assert(storage[6+y*6]==Guard);
    assert(storage[0]==Guard&&storage[31]==Guard);

    // Qualify span acceleration structurally, not with a flaky wall-clock
    // threshold. The filled interior must not fall back to per-pixel drawing.
    struct CountingDisplay:Display {
        int spans=0,pixel_writes=0,covered=0;
        CountingDisplay():Display(128,128,PixelFormat::RGB565){}
        void set_pixel(int x,int y,uint32_t)override{
            assert(x>=0&&x<128&&y>=0&&y<128);++pixel_writes;
        }
        uint32_t get_pixel(int,int)const override{return B;}
        const void* pixels()const override{return nullptr;}
        void fill_span(int x,int y,int width,uint32_t)override{
            assert(x>=0&&width>0&&x+width<=128&&y>=0&&y<128);
            ++spans;covered+=width;
        }
    } counted;
    Rasta(counted).fill_circle_aa(64,64,50,R);
    assert(counted.spans>=90&&counted.covered>7300&&counted.pixel_writes<1000);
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
static void fenix_near_clip_fixture(){
    uint16_t storage[22];for(auto& x:storage)x=Guard;
    pocketos_graphics::RGB565Display d(storage+1,20,4,4,5);
    d.clear(B);
    // With focal scale 2 and near Z=1, the retained vertices project to
    // (0,0),(4,0),(4,2),(0,2). The behind-near vertex is discarded.
    fenix::triangle_face_t face{{{-2,2,2},{0,0}},{{2,2,2},{1,0}},
                               {{0,-2,0},{.5f,1}},{0,0,-1}};
    fenix::model_t m{1,&face,{}};
    fenix::surface_t surf{storage+1,20,4,4,5};
    fenix::camera_t cam{{0,0,0},2,2,1};
    fenix::config_t cfg{};cfg.flat_shading=false;cfg.backface_culling=false;
    const uint16_t texels[]={R,G,W,B,W};
    fenix::texture_t tex{texels,5,1,5};
    float depth[16];fenix::render_stats_t stats{};
    assert(fenix::fenix3d_render_model(cfg,surf,m,&tex,cam,depth,16,&stats));
    // At the two pixel-center rows, reciprocal-Z interpolation gives V=.2
    // and V=3/7. The sampled rows of a 5-high texture are therefore 0 and 1.
    const uint16_t expected[]={R,R,R,R,G,G,G,G,B,B,B,B,B,B,B,B};
    assert(graphics_test::matches_rgb565(storage+1,20,4,4,5,expected));
    assert(stats.triangles_rendered==1&&stats.triangles_skipped==0);
    for(int x=0;x<4;++x)assert(depth[x]>depth[4+x]&&depth[4+x]>=1);

    // One retained and two rejected vertices: retained triangular polygon.
    d.clear(B);
    face={{{0,-2,2},{0,0}},{{-2,2,0},{0,0}},{{2,2,0},{0,0}},{0,0,-1}};
    fenix::texture_t white{&W,1,1,1};
    assert(fenix::fenix3d_render_model(cfg,surf,m,&white,cam,nullptr,0,&stats));
    const uint16_t triangle[]={B,B,B,B,B,B,B,B,W,W,W,W,B,W,W,B};
    assert(graphics_test::matches_rgb565(storage+1,20,4,4,5,triangle));
    assert(stats.triangles_rendered==1);

    d.clear(B);m.trans.translate.z=-3;
    assert(fenix::fenix3d_render_model(cfg,surf,m,&white,cam,nullptr,0,&stats));
    const uint16_t blank[16]={};
    assert(graphics_test::matches_rgb565(storage+1,20,4,4,5,blank));
    assert(stats.triangles_skipped==1);
    for(int y=0;y<4;++y)assert(storage[5+y*5]==Guard);
    assert(storage[0]==Guard&&storage[21]==Guard);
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
    raster_fixture();raster_coverage_fixture();vector_fixture();fenix_fixture();fenix_near_clip_fixture();
    crown_scene(800,480,argc>1?argv[1]:nullptr);
    crown_scene(480,800,nullptr);crown_scene(1600,960,nullptr);crown_scene(240,135,nullptr);crown_scene(368,448,nullptr);
    puts("Native graphics: exact RGB565 fixtures, depth, clipping, guards and animation PASS");
}
