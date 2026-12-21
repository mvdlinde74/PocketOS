#pragma once
#include "core/boot_logo_filter.h"

// Hand-authored 2x2 palette RLE: one red pixel, three transparent pixels.
// On enlargement, centre samples interpolate each axis at 0,64,192,256.
// The RGB565 red channel is 31; intermediate levels are 23,7 then 17,5,1.
// Full framebuffer, guard words and independent damage assertions included.
TEST(BootWordmark_FilteredRGB565AndClipping) {
    constexpr uint16_t colors[16]={0xFFFF,0xF800};
    constexpr uint16_t runs[]={17,48};
    PrimitiveFrame<4,4> f;
    pocketos::boot_logo::FilterWork work;
    EXPECT_EQ(pocketos::boot_logo::filter_scratch_bytes,1024u);
    EXPECT_TRUE(pocketos::boot_logo::draw_filtered(f.graphics,runs,2,2,2,0,0,4,4,colors,&work));
    EXPECT_EQ(work.decoded_pixels,4u);EXPECT_EQ(work.destination_samples,16u);
    constexpr uint16_t expected[]={
        0xF800,0xB800,0x3800,0,
        0xB800,0x8800,0x2800,0,
        0x3800,0x2800,0x0800,0,
        0,0,0,0};
    f.expect(expected);
    auto damage=f.graphics.damage();
    EXPECT_TRUE(damage.valid);
    EXPECT_EQ(damage.x,0);EXPECT_EQ(damage.y,0);
    EXPECT_EQ(damage.w,3);EXPECT_EQ(damage.h,3);

    PrimitiveFrame<3,3> clipped;
    EXPECT_TRUE(pocketos::boot_logo::draw_filtered(clipped.graphics,runs,2,2,2,-1,-1,4,4,colors,&work));
    EXPECT_EQ(work.decoded_pixels,4u);EXPECT_EQ(work.destination_samples,9u);
    constexpr uint16_t crop[]={0x8800,0x2800,0, 0x2800,0x0800,0, 0,0,0};
    clipped.expect(crop);
    damage=clipped.graphics.damage();
    EXPECT_TRUE(damage.valid);EXPECT_EQ(damage.w,2);EXPECT_EQ(damage.h,2);
}

TEST(BootWordmark_TransparentPaletteAndMalformedRuns) {
    constexpr uint16_t colors[16]={0xFFFF,0xF800};
    // Two pixels horizontally on blue: source index zero must use actual
    // destination RGB565, never the palette's white background.
    constexpr uint16_t runs[]={16,17};
    PrimitiveFrame<4,2> f;
    f.graphics.clear(0x001F);f.graphics.begin_frame();
    EXPECT_TRUE(pocketos::boot_logo::draw_filtered(f.graphics,runs,2,2,1,0,0,4,2,colors));
    constexpr uint16_t expected[]={0x001F,0x3817,0xB807,0xF800,
                                   0x001F,0x3817,0xB807,0xF800};
    f.expect(expected);

    f.graphics.begin_frame();
    constexpr uint16_t transparent[]={32};
    EXPECT_TRUE(pocketos::boot_logo::draw_filtered(f.graphics,transparent,1,2,1,0,0,4,2,colors));
    constexpr uint16_t truncated[]={17};
    constexpr uint16_t too_long[]={49};
    constexpr uint16_t zero_run[]={0,32};
    EXPECT_FALSE(pocketos::boot_logo::draw_filtered(f.graphics,truncated,1,2,1,0,0,4,2,colors));
    EXPECT_FALSE(pocketos::boot_logo::draw_filtered(f.graphics,too_long,1,2,1,0,0,4,2,colors));
    EXPECT_FALSE(pocketos::boot_logo::draw_filtered(f.graphics,zero_run,2,2,1,0,0,4,2,colors));
    pocketos::boot_logo::FilterWork work;
    EXPECT_TRUE(pocketos::boot_logo::draw_filtered(f.graphics,runs,2,2,1,-10,0,4,2,colors,&work));
    EXPECT_EQ(work.decoded_pixels,0u);EXPECT_EQ(work.destination_samples,0u);
    EXPECT_FALSE(f.graphics.damage().valid);
    f.expect(expected);
}

TEST(BootWordmark_ApprovedRleWorkBudget) {
    // All approved slices remain valid and require only a single decode of
    // their RLE rows, no matter how much the original asset is enlarged.
    using namespace pocketos;
    const int w=1600,h=960;
    std::vector<uint16_t> fb(size_t(w)*h,0x001F);
    Graphics g;g.attach(fb.data(),fb.size(),w,h);
    for(const auto& slice:boot_logo::SLICES){
        const int sw=slice.right-slice.left;
        const int dw=sw*2,dh=boot_logo::HEIGHT*2;
        boot_logo::FilterWork work;
        EXPECT_TRUE(boot_logo::draw_filtered(g,slice.runs,slice.run_count,
            sw,boot_logo::HEIGHT,slice.left*2,20,dw,dh,boot_logo::PALETTE,&work));
        EXPECT_EQ(work.decoded_pixels,size_t(sw)*boot_logo::HEIGHT);
        EXPECT_EQ(work.destination_samples,size_t(dw)*dh);
    }
}
