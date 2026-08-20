#include "test.h"
#include "fixture.h"

TEST(VideoQuickActions_OpenRenderAndControlDriver) {
    TestPlatformState platform;
    auto os = make_os(platform);
    auto* state = os->state_;
    PocketOSApp& app = state->apps[state->current_app];
    EXPECT_STREQ(app.id, "VIDEO");
    EXPECT_EQ(app.quick_action_count, 2);
    EXPECT_TRUE(app.quick_actions[0].kind == PocketOSQuickActionKind::Toggle);
    EXPECT_TRUE(app.quick_actions[1].kind == PocketOSQuickActionKind::Slider);

    PocketOSEvent event;
    event.type = PocketOSEventType::SwipeDown;
    pocketos::dispatch_shell_event(*os, event);
    EXPECT_TRUE(state->quick_actions_open);

    state->graphics.begin_frame();
    pocketos::render_shell_overlay(*os);
    EXPECT_TRUE(state->graphics.damage().valid);

    event.type = PocketOSEventType::Tap;
    event.x = 280;
    event.y = 125;
    pocketos::dispatch_shell_event(*os, event);
    pocketos::ServiceContext theme(os.get(), "THEME");
    pocketos::service_theme_update(theme);
    EXPECT_TRUE(state->theme_dark);

    platform.brightness = -1;
    event.x = 333;
    event.y = 270;
    pocketos::dispatch_shell_event(*os, event);
    pocketos::ServiceContext video_service(os.get(), "VIDEO");
    pocketos::service_video_update(video_service);
    pocketos::DriverContext video_driver(os.get(), "VIDEO");
    pocketos::driver_video_update(video_driver);
    EXPECT_EQ(state->display_brightness, 100);
    EXPECT_EQ(platform.brightness, 100);

    event.type = PocketOSEventType::SwipeUp;
    pocketos::dispatch_shell_event(*os, event);
    EXPECT_FALSE(state->quick_actions_open);
}
