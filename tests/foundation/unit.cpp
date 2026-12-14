// First recovery batch from PocketOS V1.1 RC1; assertions retained.
#include "test.h"
#include "pocketos/internal.h"
#include "abi/application.h"
#include "runtime/app_instance.h"

TEST(CoreRegistry_ValueAndCapacity){using namespace pocketos;FixedRegistry<2> r;EXPECT_TRUE(r.set("/a",PocketOSValue::integer(7),1));EXPECT_TRUE(r.set("/b",PocketOSValue::boolean(true),2));EXPECT_FALSE(r.set("/c",PocketOSValue::real(3),3));EXPECT_EQ(r.get_int("/a"),7);EXPECT_TRUE(r.get_bool("/b"));EXPECT_EQ(r.size(),2u);EXPECT_STREQ(r.nth(0)->path,"/a");EXPECT_TRUE(registry_hash("abc")!=0);EXPECT_TRUE(value_equal(PocketOSValue::integer(1),PocketOSValue::integer(1)));EXPECT_FALSE(value_equal(PocketOSValue::integer(1),PocketOSValue::integer(2)));}

TEST(Graphics_PixelsLinesShapes){using namespace pocketos;uint16_t fb[32*32]={};Graphics g;g.attach(fb,32*32,32,32);EXPECT_TRUE(g.ready());g.begin_frame();g.pixel(1,1,0x1234);EXPECT_EQ(fb[33],0x1234);g.line(0,0,3,0,0xFFFF);for(int x=0;x<4;++x)EXPECT_EQ(fb[x],0xFFFF);g.rect(5,5,4,4,0x001F);EXPECT_EQ(fb[5*32+5],0x001F);EXPECT_EQ(fb[8*32+8],0x001F);g.fill_rect(10,10,3,2,0xF800);EXPECT_EQ(fb[10*32+10],0xF800);EXPECT_EQ(fb[11*32+12],0xF800);g.circle(16,16,4,0x07E0);EXPECT_EQ(fb[16*32+20],0x07E0);g.fill_circle(24,24,2,0xFFE0);EXPECT_EQ(fb[24*32+24],0xFFE0);g.triangle(1,20,5,20,3,16,0xAAAA);EXPECT_EQ(fb[20*32+1],0xAAAA);g.fill_triangle(8,20,12,20,10,16,0xBBBB);EXPECT_EQ(fb[19*32+10],0xBBBB);EXPECT_TRUE(g.damage().valid);}
TEST(Graphics_RGB565Image){using namespace pocketos;uint16_t fb[16]={};Graphics g;g.attach(fb,16,4,4);const uint16_t pixels[]={0xF800,0x07E0,0x001F,0xFFFF};const PocketOSSurface surface{PocketOSSurfaceFormat::RGB565,2,2,sizeof(pixels),pixels};const PocketOSImage image{PocketOSImageType::RGB565,&surface};g.image(image,1,1,1,0);EXPECT_EQ(fb[5],0xF800);EXPECT_EQ(fb[6],0x07E0);EXPECT_EQ(fb[9],0x001F);EXPECT_EQ(fb[10],0xFFFF);}

TEST(FontRenderer_Supports1Bpp2Bpp4BppAnd8Bpp) {
    using namespace pocketos;
    const PocketOSSurfaceFormat formats[] = {
        PocketOSSurfaceFormat::Mask1Bpp,
        PocketOSSurfaceFormat::Mask2Bpp,
        PocketOSSurfaceFormat::Mask4Bpp,
        PocketOSSurfaceFormat::Mask8Bpp
    };
    const uint8_t pixels[] = {0x80, 0xC0, 0xF0, 0xFF};
    const uint8_t advance[] = {1};
    for (int i = 0; i < 4; ++i) {
        uint16_t framebuffer[] = {0};
        Graphics graphics;
        graphics.attach(framebuffer, 1, 1, 1);
        const PocketOSSurface atlas{formats[i], 1, 1, 1, &pixels[i]};
        const PocketOSFont font{'A', 'A', 1, 1, 1, 1, advance, &atlas};
        graphics.text(font, 0, 0, 1, 0xFFFF, "A");
        EXPECT_EQ(framebuffer[0], 0xFFFF);
    }
}
TEST(FontRenderer_BlendsIntermediate2BppCoverage) {
    using namespace pocketos;
    uint16_t framebuffer[] = {0};
    const uint8_t pixel[] = {0x40};
    const uint8_t advance[] = {1};
    const PocketOSSurface atlas{PocketOSSurfaceFormat::Mask2Bpp, 1, 1,
                                sizeof(pixel), pixel};
    const PocketOSFont font{'A', 'A', 1, 1, 1, 1, advance, &atlas};
    Graphics graphics;
    graphics.attach(framebuffer, 1, 1, 1);
    graphics.text(font, 0, 0, 1, 0xFFFF, "A");
    EXPECT_EQ(framebuffer[0], mix565(0, 0xFFFF, 85));
}
TEST(ApplicationABI_RejectsTruncatedAndUnsupportedVersions) {
    PocketOSApplicationAbi abi{};
    EXPECT_EQ(pocketos_application_abi_validate(nullptr), POCKETOS_ABI_INVALID_ARGUMENT);
    EXPECT_EQ(pocketos_application_abi_validate(&abi), POCKETOS_ABI_INVALID_ARGUMENT);
    abi.struct_size = sizeof(abi);
    abi.version = POCKETOS_APP_ABI_VERSION + 1;
    EXPECT_EQ(pocketos_application_abi_validate(&abi), POCKETOS_ABI_UNSUPPORTED_VERSION);
}
static bool runtime_tick(PocketOSAppInstance&, PocketOSApplicationAbi&) { return true; }
TEST(ApplicationRuntime_ValidatesBackendBounds) {
    const char package[] = "POS1\nEND\n";
    PocketOSAppInstance app{};
    app.backend = PocketOSAppBackend::PosPackage;
    app.definition = package;
    app.definition_size = sizeof(package) - 1;
    app.tick = runtime_tick;
    EXPECT_TRUE(pocket_os_runtime_valid(app));
    app.definition_size = 769;
    EXPECT_FALSE(pocket_os_runtime_valid(app));
    app.struct_size = 1;
    EXPECT_FALSE(pocket_os_runtime_valid(app));
}
int main(){return run_tests();}
