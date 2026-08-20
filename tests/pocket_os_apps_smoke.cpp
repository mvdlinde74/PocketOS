#include "test.h"
#include "fixture.h"
TEST(DefaultApps_RenderWithoutPlatformDrawingPrimitives){TestPlatformState st;auto os=make_os(st);size_t n=0;PocketOSApp*apps=pocket_os_default_apps(n);EXPECT_TRUE(n>=8);for(size_t i=0;i<n;++i){EXPECT_TRUE(strlen(apps[i].id)<=8);PocketOSAppContext c(os.get(),apps[i].id);os->state_->graphics.begin_frame();if(apps[i].update)apps[i].update(c);EXPECT_TRUE(os->state_->graphics.damage().valid);}}
