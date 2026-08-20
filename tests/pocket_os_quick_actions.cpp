#include "test.h"
#include "fixture.h"

TEST(VideoQuickActions_OpenRenderAndControlDriver) {
    TestPlatformState platform;
    auto os = make_os(platform);
    auto* state = os->state_;
    EXPECT_TRUE(pocketos::shell_launch_app(*os, "VIDEO"));
    PocketOSApp& app = state->apps[state->current_app];
    EXPECT_STREQ(app.id, "VIDEO");
    EXPECT_EQ(app.quick_action_count, 2);
    EXPECT_TRUE(app.quick_actions[0].kind == PocketOSQuickActionKind::Toggle);
    EXPECT_TRUE(app.quick_actions[1].kind == PocketOSQuickActionKind::Slider);

    PocketOSEvent event;
    event.type = PocketOSEventType::SwipeDown;
    event.y = 280;
    event.dy = 268;
    pocketos::dispatch_shell_event(*os, event);
    EXPECT_TRUE(state->quick_actions_open);

    state->graphics.begin_frame();
    pocketos::render_shell_overlay(*os);
    EXPECT_TRUE(state->graphics.damage().valid);

    event.type = PocketOSEventType::Tap;
    event.x = 97;
    event.y = 230;
    pocketos::dispatch_shell_event(*os, event);
    pocketos::ServiceContext theme(os.get(), "THEME");
    pocketos::service_theme_update(theme);
    EXPECT_TRUE(state->theme_dark);

    platform.brightness = -1;
    event.x = 333;
    event.y = 353;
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

TEST(LevelQuickAction_RendersAndInvokesButtonCard) {
    TestPlatformState platform;
    auto os = make_os(platform);
    auto* state = os->state_;
    EXPECT_TRUE(pocketos::shell_launch_app(*os, "LEVEL"));
    PocketOSEvent event;
    EXPECT_STREQ(state->apps[state->current_app].id, "LEVEL");

    event.type = PocketOSEventType::SwipeDown;
    event.y = 280;
    event.dy = 268;
    pocketos::dispatch_shell_event(*os, event);
    EXPECT_TRUE(state->quick_actions_open);
    state->graphics.begin_frame();
    pocketos::render_shell_overlay(*os);
    EXPECT_TRUE(state->graphics.damage().valid);

    event.type = PocketOSEventType::Tap;
    event.x = 97;
    event.y = 230;
    pocketos::dispatch_shell_event(*os, event);
    EXPECT_EQ(state->service_registry.get_int("/AUDIO/command"), 1);

    event.type = PocketOSEventType::SwipeUp;
    pocketos::dispatch_shell_event(*os, event);
    EXPECT_FALSE(state->quick_actions_open);
}

TEST(OrientationQuickAction_TogglesServiceLock) {
    TestPlatformState platform;
    auto os = make_os(platform);
    auto* state = os->state_;
    EXPECT_TRUE(pocketos::shell_launch_app(*os, "ORIENTATION"));
    PocketOSApp& app = state->apps[state->current_app];
    EXPECT_STREQ(app.id, "ORIENTATION");
    EXPECT_EQ(app.quick_action_count, 1);
    EXPECT_TRUE(app.quick_actions[0].kind == PocketOSQuickActionKind::Toggle);

    PocketOSAppContext context(os.get(), app.id);
    EXPECT_EQ(static_cast<int>(app.quick_actions[0].value(context)), 0);
    app.quick_actions[0].set_value(context, 1.0f);
    EXPECT_TRUE(state->service_registry.get_bool("/ORIENT/locked"));
    EXPECT_EQ(static_cast<int>(app.quick_actions[0].value(context)), 1);
    app.quick_actions[0].set_value(context, 0.0f);
    EXPECT_FALSE(state->service_registry.get_bool("/ORIENT/locked"));
}
