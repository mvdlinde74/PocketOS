#include "test.h"
#include "fixture.h"
TEST(DefaultApps_ContainsOnlyVideoAndRenders){TestPlatformState st;auto os=make_os(st);size_t n=0;PocketOSApp*apps=pocket_os_default_apps(n);EXPECT_EQ(n,1u);EXPECT_STREQ(apps[0].id,"VIDEO");EXPECT_EQ(apps[0].quick_action_count,2);EXPECT_EQ(os->state_->current_app,0);EXPECT_STREQ(os->state_->apps[os->state_->current_app].id,"VIDEO");PocketOSAppContext c(os.get(),apps[0].id);os->state_->graphics.begin_frame();if(apps[0].update)apps[0].update(c);EXPECT_TRUE(os->state_->graphics.damage().valid);}
