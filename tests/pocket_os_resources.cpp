#include "test.h"
#include "fixture.h"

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

TEST(Resources_SystemFontIs32Px2BppAndRendersAntialiasing) {
    using namespace pocketos;
    const PocketOSFont& font = pocket_os_system_font();
    EXPECT_EQ(static_cast<int>(font.atlas->format), 2);
    EXPECT_EQ(font.cell_height, 33);
    EXPECT_EQ(font.atlas->width, 496);
    EXPECT_EQ(font.atlas->height, 198);

    uint16_t framebuffer[200 * 40] = {};
    Graphics graphics;
    graphics.attach(framebuffer, 200 * 40, 200, 40);
    EXPECT_EQ(graphics.text_width("Hello World!", 1), 157);
    EXPECT_EQ(graphics.text_height(), 33);
    graphics.text(0, 0, 1, 0xFFFF, "Hello World!");
    int colored = 0, antialiased = 0;
    for (uint16_t pixel : framebuffer) {
        if (pixel != 0) ++colored;
        if (pixel != 0 && pixel != 0xFFFF) ++antialiased;
    }
    EXPECT_TRUE(colored > 300);
    EXPECT_TRUE(antialiased > 100);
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
