#include "test.h"
#include "fixture.h"
TEST(DriverVideo_CoreGraphicsBlitsRGB565){TestPlatformState st;auto os=make_os(st);st.blits=0;auto&s=*os->state_;s.graphics.begin_frame();s.graphics.pixel(10,11,0xF800);pocketos::driver_video_present(*os);EXPECT_EQ(st.blits,1);EXPECT_EQ(st.last_x,10);EXPECT_EQ(st.last_y,11);EXPECT_EQ(st.last_w,1);EXPECT_EQ(st.last_h,1);EXPECT_EQ(st.last_stride,368);EXPECT_EQ(s.hw.video_bytes_last,2u);}
