// First recovery batch from PocketOS V1.1 RC1; assertions retained.
#include "test.h"
#include "pocketos/internal.h"
#include "abi/application.h"
#include "runtime/app_instance.h"
#include "vm/vm.h"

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

 // Batch 2: original V1.1 RC1 tests/pocket_os_resources.cpp, assertions retained.
TEST(Resources_SystemTypographyUsesOnly16And32Px2BppFaces) {
    using namespace pocketos;
    const PocketOSTextStyle small = pocket_os_text_style(
        PocketOSTextSize::Small);
    const PocketOSTextStyle normal = pocket_os_text_style(
        PocketOSTextSize::Normal);
    const PocketOSTextStyle big = pocket_os_text_style(PocketOSTextSize::Big);

    EXPECT_TRUE(small.font != nullptr);
    EXPECT_TRUE(normal.font != nullptr);
    EXPECT_TRUE(big.font == normal.font);
    EXPECT_EQ(static_cast<int>(small.font->atlas->format), 2);
    EXPECT_EQ(static_cast<int>(normal.font->atlas->format), 2);
    EXPECT_EQ(small.font->cell_height, 17);
    EXPECT_EQ(normal.font->cell_height, 33);
    EXPECT_EQ(small.scale, 1);
    EXPECT_EQ(normal.scale, 1);
    EXPECT_EQ(big.scale, 2);
    EXPECT_TRUE(&pocket_os_system_font(PocketOSTextSize::Small) == small.font);
    EXPECT_TRUE(&pocket_os_system_font() == normal.font);

    uint16_t framebuffer[200 * 40] = {};
    Graphics graphics;
    graphics.attach(framebuffer, 200 * 40, 200, 40);
    EXPECT_EQ(graphics.text_width("Hello World!", PocketOSTextSize::Small),
              86);
    EXPECT_EQ(graphics.text_width("Hello World!", PocketOSTextSize::Normal),
              157);
    EXPECT_EQ(graphics.text_width("Hello World!", PocketOSTextSize::Big),
              314);
    EXPECT_EQ(graphics.text_height(PocketOSTextSize::Small), 17);
    EXPECT_EQ(graphics.text_height(), 33);
    EXPECT_EQ(graphics.text_height(PocketOSTextSize::Big), 66);
    graphics.text(0, 0, PocketOSTextSize::Normal, 0xFFFF, "Hello World!");
    int colored = 0, antialiased = 0;
    for (uint16_t pixel : framebuffer) {
        if (pixel != 0) ++colored;
        if (pixel != 0 && pixel != 0xFFFF) ++antialiased;
    }
    EXPECT_TRUE(colored > 300);
    EXPECT_TRUE(antialiased > 100);
}

TEST(Resources_ComponentIconsArePacked32x32OneBppMasks) {
    constexpr size_t COUNT = static_cast<size_t>(PocketOSIcon::Count);
    const void* previous = nullptr;
    for (size_t i = 0; i < COUNT; ++i) {
        const PocketOSImage& icon = pocket_os_icon(
            static_cast<PocketOSIcon>(i));
        EXPECT_TRUE(icon.type == PocketOSImageType::Mask);
        EXPECT_TRUE(icon.surface != nullptr);
        EXPECT_TRUE(icon.surface->format == PocketOSSurfaceFormat::Mask1Bpp);
        EXPECT_EQ(icon.surface->width, 32);
        EXPECT_EQ(icon.surface->height, 32);
        EXPECT_EQ(icon.surface->data_size, 128u);
        EXPECT_TRUE(icon.surface->data != nullptr);
        EXPECT_TRUE(icon.surface->data != previous);
        previous = icon.surface->data;
    }

    EXPECT_TRUE(pocket_os_driver_icon("VIDEO").surface ==
                pocket_os_icon(PocketOSIcon::Video).surface);
    EXPECT_TRUE(pocket_os_service_icon("DATETIME").surface ==
                pocket_os_icon(PocketOSIcon::DateTime).surface);
    EXPECT_TRUE(pocket_os_app_icon("ANIMATION").surface ==
                pocket_os_icon(PocketOSIcon::Animation).surface);
    EXPECT_TRUE(pocket_os_app_icon("GYROACCEL").surface ==
                pocket_os_icon(PocketOSIcon::Sensors).surface);
    EXPECT_TRUE(pocket_os_app_icon("ORIENTATION").surface ==
                pocket_os_icon(PocketOSIcon::Orientation).surface);
    EXPECT_TRUE(pocket_os_app_icon("CORE").surface ==
                pocket_os_icon(PocketOSIcon::Performance).surface);
    EXPECT_TRUE(pocket_os_app_icon("INPUT").surface ==
                pocket_os_icon(PocketOSIcon::Input).surface);
    EXPECT_TRUE(pocket_os_app_icon("AUDIO").surface ==
                pocket_os_icon(PocketOSIcon::Audio).surface);
    EXPECT_TRUE(pocket_os_app_icon("STORAGE").surface ==
                pocket_os_icon(PocketOSIcon::Storage).surface);
    EXPECT_TRUE(pocket_os_app_icon("FOUNTAIN").surface ==
                pocket_os_icon(PocketOSIcon::Animation).surface);
}

TEST(Resources_CrownKeepsNestedRGB565SurfaceAndRenders) {
    using namespace pocketos;
    const PocketOSImage& crown = pocket_os_crown_image();
    EXPECT_TRUE(crown.type == PocketOSImageType::RGB565);
    EXPECT_TRUE(crown.surface != nullptr);
    EXPECT_EQ(crown.surface->width, 64);
    EXPECT_EQ(crown.surface->height, 64);
    EXPECT_EQ(crown.surface->data_size, 64u * 64u * sizeof(uint16_t));

    uint16_t framebuffer[64 * 64] = {};
    Graphics graphics;
    graphics.attach(framebuffer, 64 * 64, 64, 64);
    graphics.image(crown, 0, 0, 1, 0);
    EXPECT_EQ(framebuffer[0], 0xFFFF);
    bool has_artwork = false;
    for (uint16_t pixel : framebuffer) if (pixel != 0xFFFF) has_artwork = true;
    EXPECT_TRUE(has_artwork);
}


 // Batch 3: recovered from RC1 tests/pocket_os_vm.cpp.
namespace { int vm_clears=0,vm_texts=0;
PocketOSAbiStatus vm_clear(PocketOSAbiAppHandle*,uint16_t){++vm_clears;return POCKETOS_ABI_OK;}
PocketOSAbiStatus vm_text(PocketOSAbiAppHandle*,int32_t,int32_t,uint32_t,uint16_t,const char*,size_t){++vm_texts;return POCKETOS_ABI_OK;}
}

TEST(VM_LoadValidateInstantiateAndRunHelloWorld) {
    const uint8_t package[]={ 'P','V','M','1', 16,0, 23,0, 0,0,4,0,19,0,19,0,
      1,0,0,0, 2,4,0,6,0,1,0xFF,0xFF,5,'H','e','l','l','o',0, 3,0,0,0 };
    PocketOSVm vm; EXPECT_TRUE(pocket_os_vm_load(vm,package,sizeof(package)));
    EXPECT_TRUE(pocket_os_vm_instantiate(vm));
    PocketOSAbiGraphicsApi gfx={sizeof(gfx),POCKETOS_APP_ABI_VERSION,vm_clear,nullptr,nullptr,nullptr,nullptr,vm_text};
    PocketOSAbiSystemApi sys{}; sys.struct_size=sizeof(sys);sys.version=POCKETOS_APP_ABI_VERSION;
    PocketOSAbiServiceApi svc{};svc.struct_size=sizeof(svc);svc.version=POCKETOS_APP_ABI_VERSION;
    PocketOSAbiIoApi io{};io.struct_size=sizeof(io);io.version=POCKETOS_APP_ABI_VERSION;
    PocketOSApplicationAbi abi={sizeof(abi),POCKETOS_APP_ABI_VERSION,reinterpret_cast<PocketOSAbiAppHandle*>(1),&sys,&svc,&gfx,&io};
    EXPECT_EQ(pocket_os_vm_run(vm,abi,PocketOSVmLifecycle::Init),PocketOSVmStatus::Halted);
    EXPECT_EQ(vm_clears,1); EXPECT_EQ(pocket_os_vm_run(vm,abi,PocketOSVmLifecycle::Update),PocketOSVmStatus::Halted); EXPECT_EQ(vm_texts,1);
}

// New negative tests; not counted as historical recovery.
TEST(VM_RejectsMalformedPackages) {
    uint8_t package[]={'P','V','M','1',0,0,1,0,0,0,0,0,0,0,0,0,0};
    PocketOSVm vm;
    EXPECT_FALSE(pocket_os_vm_load(vm,nullptr,0));
    EXPECT_EQ(vm.status,PocketOSVmStatus::InvalidPackage);
    EXPECT_FALSE(pocket_os_vm_load(vm,package,15));
    EXPECT_EQ(vm.status,PocketOSVmStatus::InvalidPackage);
    package[0]='X';
    EXPECT_FALSE(pocket_os_vm_load(vm,package,sizeof(package)));
    EXPECT_EQ(vm.status,PocketOSVmStatus::InvalidPackage);
    package[0]='P';
    package[8]=1;
    EXPECT_FALSE(pocket_os_vm_load(vm,package,sizeof(package)));
    EXPECT_EQ(vm.status,PocketOSVmStatus::InvalidPackage);
    package[8]=0;
    package[16]=0xFF;
    EXPECT_FALSE(pocket_os_vm_load(vm,package,sizeof(package)));
    EXPECT_EQ(vm.status,PocketOSVmStatus::InvalidInstruction);
    EXPECT_FALSE(pocket_os_vm_instantiate(vm));
}
TEST(VM_EnforcesMemoryAndPackageBounds) {
    uint8_t package[]={'P','V','M','1',0,2,1,0,0,0,0,0,0,0,0,0,0};
    PocketOSVm vm;
    EXPECT_TRUE(pocket_os_vm_load(vm,package,sizeof(package)));
    EXPECT_EQ(vm.memory_size,POCKETOS_VM_MEMORY_BYTES);
    vm.memory[POCKETOS_VM_MEMORY_BYTES-1]=0xAA;
    EXPECT_TRUE(pocket_os_vm_instantiate(vm));
    EXPECT_EQ(vm.memory[POCKETOS_VM_MEMORY_BYTES-1],0);
    package[4]=1;
    EXPECT_FALSE(pocket_os_vm_load(vm,package,sizeof(package)));
    EXPECT_EQ(vm.status,PocketOSVmStatus::MemoryBounds);
    package[4]=0;
    package[6]=2;
    EXPECT_FALSE(pocket_os_vm_load(vm,package,sizeof(package)));
    EXPECT_EQ(vm.status,PocketOSVmStatus::MemoryBounds);
    const uint8_t too_large[POCKETOS_VM_CODE_BYTES+1]={};
    EXPECT_FALSE(pocket_os_vm_load(vm,too_large,sizeof(too_large)));
    EXPECT_EQ(vm.status,PocketOSVmStatus::InvalidPackage);
}

int main(){return run_tests();}
