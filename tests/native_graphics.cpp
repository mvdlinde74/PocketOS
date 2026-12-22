#include "graphics/rgb565_display.h"
#include "graphics/rasta/include/rasta.h"
#include "graphics/kehmra/include/kehmra.h"
#include "apps/fenix/scene.h"
#include "apps/fenix/island.h"
#include "graphics_fixture.h"
#include <algorithm>
#include <assert.h>
#include <float.h>
#include <math.h>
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
// Two faces that fill the whole 4x4 view: (-1,1)..(1,-1) at focal scale 2.
static const fenix::triangle_face_t square[]={
    {{{-1,1,0},{0,0}},{{1,1,0},{0,0}},{{-1,-1,0},{0,0}},{0,0,-1}},
    {{{1,1,0},{0,0}},{{1,-1,0},{0,0}},{{-1,-1,0},{0,0}},{0,0,-1}}};
static void fenix_camera_fixture(){
    uint16_t pixels[16]={};
    const fenix::surface_t s{pixels,16,4,4,4};
    const fenix::texture_t white{&W,1,1,1};
    fenix::config_t cfg{};cfg.flat_shading=false;
    // Screen corner (0,0), legs 4.2 pixels: no pixel centre lies on an edge.
    fenix::triangle_face_t face{{{-1,1,0},{0,0}},{{1.1f,1,0},{0,0}},{{-1,-1.1f,0},{0,0}},{0,0,1}};
    // Half a turn around Y, from the far side: left and right swap.
    fenix::camera_t cam{{0,0,1},2,2,.05f,{0,3.14159265f,0}};
    assert(fenix::fenix3d_render_model(cfg,s,{1,&face,{}},&white,cam));
    const uint16_t mirrored[]={W,W,W,W,B,W,W,W,B,B,W,W,B,B,B,W};
    assert(graphics_test::matches_rgb565(pixels,16,4,4,4,mirrored));
    // World and camera turned together about all three axes: nothing moves.
    for(auto& p:pixels)p=B;
    face.v0.pos.z=face.v1.pos.z=face.v2.pos.z=1;face.normal={0,0,-1};
    fenix::model_t model{1,&face,{}};
    model.trans.rotate={.7f,-1.1f,2.3f};
    cam={{0,0,0},2,2,.05f,{.7f,-1.1f,2.3f}};
    assert(fenix::fenix3d_render_model(cfg,s,model,&white,cam));
    const uint16_t upright[]={W,W,W,W,W,W,W,B,W,W,B,B,W,B,B,B};
    assert(graphics_test::matches_rgb565(pixels,16,4,4,4,upright));
}
static void fenix_light_fixture(){
    uint16_t pixels[16];
    const fenix::surface_t s{pixels,16,4,4,4};
    const fenix::texture_t white{&W,1,1,1};
    const fenix::camera_t cam{{0,0,-1},2,2,.05f};
    const auto check=[&](fenix::vertex_3d_t light,float ambient,uint16_t color){
        for(auto& p:pixels)p=B;
        fenix::config_t cfg{};cfg.light=light;cfg.ambient=ambient;
        assert(fenix::fenix3d_render_model(cfg,s,{2,square,{}},&white,cam));
        uint16_t expected[16];for(auto& p:expected)p=color;
        assert(graphics_test::matches_rgb565(pixels,16,4,4,4,expected));
    };
    check({0,0,0},0,W);           // original headlight, face-on
    check({0,0,-2},0,W);          // length of the direction is irrelevant
    check({0,0,1},0,B);           // lit from behind
    check({0,0,1},.5f,0x7bef);    // half of 31/63/31 is 15/31/15
    check({-3,0,-4},0,0xc658);    // cosine .8: 24/50/24
    check({0,0,-1e20f},0,W);      // squares would overflow
    check({0,0,1e-23f},0,B);      // squares would vanish
    // Headlight on a normal at cosine .8 to the view.
    auto slanted=std::vector<fenix::triangle_face_t>(square,square+2);
    for(auto& face:slanted)face.normal={.6f,0,-.8f};
    assert(fenix::fenix3d_render_model({},s,{2,slanted.data(),{}},&white,cam));
    for(const auto p:pixels)assert(p==0xc658);
    // The headlight turns with the camera: a wall seen straight on is bright.
    const fenix::triangle_face_t wall[]={
        {{{1,2,-2},{0,0}},{{1,2,2},{0,0}},{{1,-2,-2},{0,0}},{-1,0,0}},
        {{{1,2,2},{0,0}},{{1,-2,2},{0,0}},{{1,-2,-2},{0,0}},{-1,0,0}}};
    assert(fenix::fenix3d_render_model({},s,{2,wall,{}},&white,{{0,0,0},2,2,.05f,{0,1.57079633f,0}}));
    for(const auto p:pixels)assert(p==W);
}
static void fenix_shared_depth_fixture(int step){
    uint16_t pixels[16]={};float depth[16];
    const fenix::surface_t s{pixels,16,4,4,4};
    const fenix::texture_t red{&R,1,1,1},white{&W,1,1,1};
    const fenix::camera_t cam{{0,0,-1},2,2,.05f};
    fenix::config_t cfg{};cfg.flat_shading=false;cfg.perspective_step=step;
    const fenix::model_t near{1,square,{}};
    fenix::model_t far{2,square,{}};far.trans.translate.z=1;far.trans.scale={2,2,1};
    assert(fenix::fenix3d_render_model(cfg,s,near,&red,cam,depth,16));
    cfg.clear_depth=false;
    assert(fenix::fenix3d_render_model(cfg,s,far,&white,cam,depth,16));
    const uint16_t shared[]={R,R,R,R,R,R,R,W,R,R,W,W,R,W,W,W};
    assert(graphics_test::matches_rgb565(pixels,16,4,4,4,shared));
    cfg.clear_depth=true;
    assert(fenix::fenix3d_render_model(cfg,s,far,&white,cam,depth,16));
    for(const auto p:pixels)assert(p==W);
}
static void fenix_last_pixel_fixture(){
    // Faces that begin inside the last column or row, before its centre.
    uint16_t pixels[16]={};
    const fenix::surface_t s{pixels,16,4,4,4};
    const fenix::texture_t red{&R,1,1,1};
    fenix::config_t cfg{};cfg.flat_shading=false;
    const fenix::camera_t cam{{0,0,-1},2,2,.05f};
    // Both start at 3.2 on screen; their other corners are off screen.
    const fenix::triangle_face_t column{{{.6f,2,0},{0,0}},{{4,2,0},{0,0}},{{.6f,-4,0},{0,0}},{0,0,-1}};
    const fenix::triangle_face_t line{{{-2,-.6f,0},{0,0}},{{4,-.6f,0},{0,0}},{{-2,-4,0},{0,0}},{0,0,-1}};
    assert(fenix::fenix3d_render_model(cfg,s,{1,&column,{}},&red,cam));
    const uint16_t last_column[]={B,B,B,R,B,B,B,R,B,B,B,R,B,B,B,R};
    assert(graphics_test::matches_rgb565(pixels,16,4,4,4,last_column));
    for(auto& p:pixels)p=B;
    assert(fenix::fenix3d_render_model(cfg,s,{1,&line,{}},&red,cam));
    const uint16_t last_row[]={B,B,B,B,B,B,B,B,B,B,B,B,R,R,R,R};
    assert(graphics_test::matches_rgb565(pixels,16,4,4,4,last_row));
}
static void fenix_band_fixture(){
    // The lower-right 2x2 tile of the diagonal triangle, in a guarded buffer.
    uint16_t tile[]={Guard,B,B,Guard,B,B,Guard};
    const fenix::texture_t white{&W,1,1,1};
    fenix::config_t cfg{};cfg.flat_shading=false;
    const fenix::camera_t cam{{0,0,-1},2,2,.05f};
    fenix::surface_t s{tile+1,6,2,2,3,4,4,1,1};
    assert(fenix::fenix3d_render_model(cfg,s,{1,square,{}},&white,cam));
    const uint16_t expected[]={W,W,W,B};
    assert(graphics_test::matches_rgb565(tile+1,6,2,2,3,expected));
    assert(tile[0]==Guard&&tile[3]==Guard&&tile[6]==Guard);
    s.origin_x=(1<<25)-3;s.view_width=1<<26;
    assert(!fenix::fenix3d_render_model(cfg,s,{1,square,{}},&white,cam));
    s.origin_x=1;s.view_width=4;
    s.origin_y=-1;assert(!fenix::fenix3d_render_model(cfg,s,{1,square,{}},&white,cam));

    // Property: bands with one small depth buffer reproduce the full frame.
    constexpr int w=96,h=64,band=16;
    fenix::model_t cube{12,fenix::crown_cube_faces,{}};cube.trans.rotate={.9f,.8f,.3f};
    cfg=fenix::config_t{};cfg.backface_culling=false;
    for(const int step:{1,8}){
        cfg.perspective_step=step;
        std::vector<uint16_t> full(w*h),parts(w*h);
        std::vector<float> depth(w*h),strip(w*band);
        assert(fenix::fenix3d_render_model(cfg,{full.data(),full.size(),w,h,w},cube,&fenix::crown_texture,{},depth.data(),depth.size()));
        for(int y=0;y<h;y+=band)
            assert(fenix::fenix3d_render_model(cfg,{parts.data()+y*w,size_t(w*band),w,band,w,w,h,0,y},
                                               cube,&fenix::crown_texture,{},strip.data(),strip.size()));
        assert(full==parts);
    }
}
static void fenix_face_rows_fixture(){
    // A view of 4x8 in four bands of two rows, with one guard column. On
    // screen every face is the triangle (0,y) (4,y) (0,y+2): three pixels of
    // its first row and one of its second. Red starts at row 0, green at row
    // 3 and so lies in two bands, white at row 6. One white face lies below
    // the view and a blue one is turned away from the camera.
    constexpr uint16_t Blue=0x001f;
    const uint16_t ramp[]={R,G,W,Blue};
    const fenix::texture_t colors{ramp,4,4,1};
    const auto face=[](float row,int color,float facing){
        const fenix::vertex_2d_t tc{(color+.5f)/3,0};
        const float y=(4-row)/4;
        return fenix::triangle_face_t{{{-.5f,y,0},tc},{{.5f,y,0},tc},{{-.5f,y-.5f,0},tc},{0,0,facing}};
    };
    const fenix::triangle_face_t faces[]={face(0,0,-1),face(3,1,-1),face(9,2,-1),face(6,3,1),face(6,2,-1)};
    const fenix::model_t model{5,faces,{}};
    const fenix::camera_t cam{{0,0,-1},2,2,.05f};
    fenix::config_t cfg{};cfg.flat_shading=false;
    const uint16_t expected[]={
        R,R,R,B,
        R,B,B,B,
        B,B,B,B,
        G,G,G,B,
        G,B,B,B,
        B,B,B,B,
        W,W,W,B,
        W,B,B,B};
    constexpr int w=4,h=8,stride=5,band=2;
    const auto fresh=[](uint16_t (&frame)[2+h*stride]){
        for(auto& p:frame)p=Guard;
        for(int y=0;y<h;++y)for(int x=0;x<w;++x)frame[1+y*stride+x]=B;
    };
    const auto guarded=[](const uint16_t (&frame)[2+h*stride]){
        bool good=frame[0]==Guard&&frame[1+h*stride]==Guard;
        for(int y=0;y<h;++y)good=good&&frame[1+y*stride+w]==Guard;
        return good;
    };
    const auto part=[](uint16_t (&frame)[2+h*stride],int y){
        return fenix::surface_t{frame+1+y*stride,size_t(band*stride),w,band,stride,w,h,0,y};
    };
    uint16_t plain[2+h*stride],remembered[2+h*stride];
    float depth[w*band];
    fenix::face_rows_t rows[5];
    for(auto& r:rows)r={FLT_MAX,-FLT_MAX}; // stale: nowhere, until the first band has looked
    fresh(plain);fresh(remembered);
    const uint32_t drawn[]={1,2,1,1}; // red also reaches the top of row 2, where it has no pixel centre
    for(int y=0;y<h;y+=band){
        fenix::render_stats_t without,with;
        assert(fenix::fenix3d_render_model(cfg,part(plain,y),model,&colors,cam,depth,w*band,&without));
        assert(fenix::fenix3d_render_model(cfg,part(remembered,y),model,&colors,cam,depth,w*band,&with,{rows,5,y>0}));
        assert(with.triangles_rendered==drawn[y/band]&&with.triangles_skipped==5-drawn[y/band]);
        assert(without.triangles_rendered==with.triangles_rendered&&without.triangles_skipped==with.triangles_skipped);
        if(y)continue;
        // What the first band learned: the rows between which each face lies.
        assert(rows[0].low==0&&rows[0].high==2);
        assert(rows[1].low==3&&rows[1].high==5);
        assert(rows[2].low==9&&rows[2].high==11);
        assert(rows[3].low>rows[3].high);
        assert(rows[4].low==6&&rows[4].high==8);
    }
    assert(graphics_test::matches_rgb565(plain+1,h*stride,w,h,stride,expected));
    assert(graphics_test::matches_rgb565(remembered+1,h*stride,w,h,stride,expected));
    assert(guarded(plain)&&guarded(remembered));

    // Known rows are believed. Green is said to end above the third band and
    // loses its second row; white is said to start just below the view.
    rows[1]={3,3.5f};rows[4]={float(h),float(h)+2};
    fresh(remembered);
    for(int y=0;y<h;y+=band)
        assert(fenix::fenix3d_render_model(cfg,part(remembered,y),model,&colors,cam,depth,w*band,nullptr,{rows,5,true}));
    const uint16_t as_remembered[]={
        R,R,R,B,
        R,B,B,B,
        B,B,B,B,
        G,G,G,B,
        B,B,B,B,
        B,B,B,B,
        B,B,B,B,
        B,B,B,B};
    assert(graphics_test::matches_rgb565(remembered+1,h*stride,w,h,stride,as_remembered));
    assert(guarded(remembered));

    // Rows that are known must be there, and there must be room for every face.
    fresh(remembered);
    assert(!fenix::fenix3d_render_model(cfg,part(remembered,0),model,&colors,cam,depth,w*band,nullptr,{nullptr,5,true}));
    assert(!fenix::fenix3d_render_model(cfg,part(remembered,0),model,&colors,cam,depth,w*band,nullptr,{rows,4,false}));
    assert(!fenix::fenix3d_render_model(cfg,part(remembered,0),model,&colors,cam,depth,w*band,nullptr,{rows,4,true}));
    // A flattened model is refused as before, also when every face is passed by.
    fenix::model_t flat=model;flat.trans.scale.y=0;
    for(auto& r:rows)r={FLT_MAX,-FLT_MAX};
    assert(!fenix::fenix3d_render_model(cfg,part(remembered,0),flat,&colors,cam,depth,w*band));
    assert(!fenix::fenix3d_render_model(cfg,part(remembered,0),flat,&colors,cam,depth,w*band,nullptr,{rows,5,true}));
    for(int y=0;y<h;++y)for(int x=0;x<w;++x)assert(remembered[1+y*stride+x]==B);
    assert(guarded(remembered));

    // Property: with the memory, bands of every height reproduce the full
    // frame of a turning cube that is cut by the near plane, and count the
    // same faces.
    constexpr int vw=96,vh=64;
    cfg=fenix::config_t{};
    for(int turn=0;turn<24;++turn)for(const int rows_per_band:{1,5,16,64}){
        fenix::model_t cube{12,fenix::crown_cube_faces,{}};
        cube.trans.rotate={.9f+.37f*turn,.8f-.21f*turn,.3f+.11f*turn};
        fenix::camera_t near;near.pos={0,0,-1.9f-.05f*turn};
        cfg.backface_culling=turn%3!=0;
        std::vector<uint16_t> full(vw*vh),parts(vw*vh);
        std::vector<float> all(vw*vh),strip(vw*rows_per_band);
        fenix::face_rows_t memory[12];
        fenix::render_stats_t whole;
        assert(fenix::fenix3d_render_model(cfg,{full.data(),full.size(),vw,vh,vw},cube,&fenix::crown_texture,near,all.data(),all.size(),&whole));
        assert(whole.triangles_rendered>0);
        uint32_t rendered=0;
        for(int y=0;y<vh;y+=rows_per_band){
            fenix::render_stats_t with,without;
            const int rows_here=vh-y<rows_per_band?vh-y:rows_per_band;
            const fenix::surface_t s{parts.data()+y*vw,size_t(vw*rows_here),vw,rows_here,vw,vw,vh,0,y};
            assert(fenix::fenix3d_render_model(cfg,s,cube,&fenix::crown_texture,near,strip.data(),strip.size(),&with,{memory,12,y>0}));
            std::vector<uint16_t> scratch(vw*rows_here);
            fenix::surface_t t=s;t.data=scratch.data();
            assert(fenix::fenix3d_render_model(cfg,t,cube,&fenix::crown_texture,near,strip.data(),strip.size(),&without));
            assert(with.triangles_rendered==without.triangles_rendered&&with.triangles_skipped==without.triangles_skipped);
            rendered+=with.triangles_rendered;
        }
        assert(full==parts);
        assert(rendered>=whole.triangles_rendered);
    }
}
static void fenix_depth_clear_fixture(){
    // The depth still holds a frame that is nearer than anything. A white
    // square that is larger than the view must cover every pixel, for every
    // number of pixels from 1 to 27, and the next float of the depth, which
    // has room to spare, must stay.
    const fenix::texture_t white{&W,1,1,1};
    const fenix::camera_t cam{{0,0,-1},2,2,.05f};
    fenix::config_t cfg{};cfg.flat_shading=false;
    fenix::model_t wall{2,square,{}};wall.trans.scale={64,64,1};
    constexpr float Kept=-123;
    for(int h=1;h<=3;++h)for(int w=1;w<=9;++w){
        uint16_t pixels[29];float depth[28];
        for(auto& p:pixels)p=Guard;
        for(int i=0;i<w*h;++i)pixels[1+i]=B;
        for(auto& d:depth)d=0;
        depth[w*h]=Kept;
        assert(fenix::fenix3d_render_model(cfg,{pixels+1,size_t(w*h),w,h,w},wall,&white,cam,depth,28));
        for(int i=0;i<w*h;++i)assert(pixels[1+i]==W);
        assert(pixels[0]==Guard&&pixels[1+w*h]==Guard&&depth[w*h]==Kept);
    }
}
static void fenix_perspective_step_fixture(){
    // Same slanted face as the near-clip fixture. Depth is constant along each
    // row, so linear steps must give the hand-computed exact image.
    uint16_t pixels[16]={};float depth[16];
    const fenix::triangle_face_t face{{{-2,2,2},{0,0}},{{2,2,2},{1,0}},{{0,-2,0},{.5f,1}},{0,0,-1}};
    fenix::config_t cfg{};cfg.flat_shading=false;cfg.backface_culling=false;cfg.perspective_step=3;
    const uint16_t texels[]={R,G,W,B,W};
    const fenix::texture_t tex{texels,5,1,5};
    assert(fenix::fenix3d_render_model(cfg,{pixels,16,4,4,4},{1,&face,{}},&tex,{{0,0,0},2,2,1},depth,16));
    const uint16_t expected[]={R,R,R,R,G,G,G,G,B,B,B,B,B,B,B,B};
    assert(graphics_test::matches_rgb565(pixels,16,4,4,4,expected));

    // Texels between two divides. U runs from 0 to 1 across four pixels at one
    // depth, so the centres select texel .375, 1.125, 1.875 and 2.625.
    fenix::triangle_face_t strip[]={square[0],square[1]};
    strip[0].v1.tc.u=strip[1].v0.tc.u=strip[1].v1.tc.u=1;
    const uint16_t ramp[]={R,G,W,B};
    const fenix::texture_t row{ramp,4,4,1};
    assert(fenix::fenix3d_render_model(cfg,{pixels,16,4,4,4},{2,strip,{}},&row,{{0,0,-1},2,2,.05f}));
    const uint16_t columns[]={R,G,G,W,R,G,G,W,R,G,G,W,R,G,G,W};
    assert(graphics_test::matches_rgb565(pixels,16,4,4,4,columns));

    // Depth between two divides. The green wall recedes from Z 1 to Z 3; its
    // pixel centres lie at 1.09, 1.33, 1.71 and 2.4. The red one stays at 1.6.
    const fenix::triangle_face_t receding[]={
        {{{-1,1,1},{0,0}},{{3,3,3},{0,0}},{{-1,-1,1},{0,0}},{0,0,-1}},
        {{{3,3,3},{0,0}},{{3,-3,3},{0,0}},{{-1,-1,1},{0,0}},{0,0,-1}}};
    fenix::model_t flat{2,square,{}};flat.trans.translate.z=1.6f;flat.trans.scale={2,2,1};
    const fenix::texture_t green{&G,1,1,1},red{&R,1,1,1};
    const fenix::camera_t origin{{0,0,0},2,2,.05f};
    assert(fenix::fenix3d_render_model(cfg,{pixels,16,4,4,4},{2,receding,{}},&green,origin,depth,16));
    cfg.clear_depth=false;
    assert(fenix::fenix3d_render_model(cfg,{pixels,16,4,4,4},flat,&red,origin,depth,16));
    const uint16_t crossing[]={G,G,R,R,G,G,R,R,G,G,R,R,G,G,R,R};
    assert(graphics_test::matches_rgb565(pixels,16,4,4,4,crossing));
}
static void fenix_seam_property(){
    // A bumpy sheet larger than the view. The sheet has no openings, so any
    // background pixel is a crack between two faces that share an edge.
    constexpr int w=400,h=240,cells=16;
    std::vector<fenix::triangle_point_t> grid;
    for(int j=0;j<=cells;++j)for(int i=0;i<=cells;++i)
        grid.push_back({{-16+32.f*i/cells,-16+32.f*j/cells,.35f*sinf(i*1.7f+j)},{0,0}});
    std::vector<fenix::triangle_face_t> faces;
    for(int j=0;j<cells;++j)for(int i=0;i<cells;++i){
        const auto* p=&grid[size_t(j*(cells+1)+i)];
        faces.push_back({p[0],p[1],p[cells+1],{0,0,-1}});
        faces.push_back({p[1],p[cells+2],p[cells+1],{0,0,-1}});
    }
    fenix::config_t cfg{};cfg.backface_culling=false;cfg.flat_shading=false;cfg.show_textures=false;
    fenix::camera_t cam{};cam.focal_length=60;
    std::vector<uint16_t> pixels(size_t(w)*h);
    for(int k=0;k<110;++k){
        std::fill(pixels.begin(),pixels.end(),B);
        fenix::model_t m{uint32_t(faces.size()),faces.data(),{}};
        m.trans.rotate={.0013f*k,.0021f*k,.031f*k};
        assert(fenix::fenix3d_render_model(cfg,{pixels.data(),pixels.size(),w,h,w},m,nullptr,cam));
        for(const auto p:pixels)assert(p!=B);
    }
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
static void island_scene(int w,int h){
    static pocketos_fenix::Island scene;
    scene.restart();scene.yaw=.6f;
    const size_t n=size_t(w)*h;
    std::vector<uint16_t> pixels(n+2,Guard),bands(n+2,Guard);
    assert(scene.render(pixels.data()+1,w,h));
    assert(scene.render(bands.data()+1,w,h,size_t(w)*11));
    assert(pixels==bands); // Banded depth must not alter any visible pixel.
    assert(pixels.front()==Guard&&pixels.back()==Guard);
    assert(pixels[1]!=0x8410);
    scene.yaw+=.15f;scene.advance(.5f);
    assert(scene.render(bands.data()+1,w,h));
    assert(pixels!=bands);
    assert(!scene.render(bands.data()+1,w,h,size_t(w)-1));
    assert(bands.front()==Guard&&bands.back()==Guard);
}
static void island_sky_property(){
    // The sky is an ordered dither of two by two. Along a row two colours
    // take turns, and the pixel with the lower threshold (1/8 before 5/8 in
    // even rows, 3/8 after 7/8 in odd rows) is never the brighter one.
    // Every width from 1 to 20; the first eight rows of 40 hold only sky.
    static pocketos_fenix::Island scene;
    scene.restart();scene.yaw=.6f;
    int turns=0;
    for(int w=1;w<=20;++w){
        constexpr int h=40;
        std::vector<uint16_t> pixels(size_t(w)*h+2,Guard);
        assert(scene.render(pixels.data()+1,w,h));
        assert(pixels.front()==Guard&&pixels.back()==Guard);
        for(int y=0;y<8;++y){
            const uint16_t* const row=pixels.data()+1+y*w;
            for(int x=0;x<w;++x)assert(row[x]!=Guard&&(x<2||row[x]==row[x-2]));
            if(w<2)continue;
            const uint16_t low=row[y&1],high=row[1-(y&1)];
            assert((low>>11)<=(high>>11)&&((low>>5)&63)<=((high>>5)&63)&&(low&31)<=(high&31));
            turns+=low!=high;
        }
    }
    assert(turns>0);
}
int main(int argc,char** argv){
    raster_fixture();raster_coverage_fixture();vector_fixture();fenix_fixture();fenix_near_clip_fixture();
    fenix_camera_fixture();fenix_light_fixture();fenix_shared_depth_fixture(1);fenix_shared_depth_fixture(3);
    fenix_last_pixel_fixture();fenix_band_fixture();fenix_perspective_step_fixture();fenix_seam_property();
    crown_scene(800,480,argc>1?argv[1]:nullptr);
    crown_scene(480,800,nullptr);crown_scene(1600,960,nullptr);crown_scene(240,135,nullptr);crown_scene(368,448,nullptr);
    island_scene(800,480);island_scene(368,448);
    // Small enough for one band, where nothing is remembered: the reference
    // for the same frame in thirteen bands that pass faces by.
    island_scene(240,135);
    island_sky_property();
    fenix_face_rows_fixture();fenix_depth_clear_fixture();
    puts("Native graphics: exact RGB565 fixtures, depth, clipping, guards and animation PASS");
}
