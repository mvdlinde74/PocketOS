// The real Demo renderer; no board-specific API or second application runtime.
#if POCKET_OS_APP_SPECTACLE
static Spectacle* spectacle_show = nullptr;
static uint32_t spectacle_start = 0;
static int spectacle_chapter = -1;
static bool spectacle_failed = false;
static void spectacle_exit(PocketOSAppContext&) {
    delete spectacle_show;
    spectacle_show = nullptr;
}
static void spectacle_init(PocketOSAppContext& c) {
    spectacle_exit(c);
    spectacle_start = c.millis();
    spectacle_chapter = -1;
    spectacle_show = new(std::nothrow) Spectacle(Show::texture_w, Show::texture_h);
    spectacle_failed = !spectacle_show || !spectacle_show->valid();
    if (!spectacle_failed) {
        spectacle_show->enable_position_cache(false);
        spectacle_show->enable_fast565(false);
        c.console_write("SPECTACLE | app init | 10 chapters");
    }
}
struct SpectacleFrame { double seconds; };
static bool spectacle_render(void* user, uint16_t* output) {
    return Show::frame(*spectacle_show, static_cast<SpectacleFrame*>(user)->seconds, output);
}
static void spectacle_update(PocketOSAppContext& c) {
    const uint32_t elapsed = (c.millis()-spectacle_start) % (Show::duration*1000u);
    SpectacleFrame frame{elapsed/1000.0};
    if (!spectacle_failed && c.draw_rgb565_frame(Show::W, Show::H, spectacle_render, &frame)) {
        const int chapter = elapsed / (Show::chapter_seconds*1000u);
        if (chapter != spectacle_chapter) {
            spectacle_chapter = chapter;
            char line[48];
            snprintf(line,sizeof line,"SPECTACLE | chapter %d/%d",chapter+1,Show::chapters);
            c.console_write(line);
        }
        return;
    }
    spectacle_failed = true;
    c.clear(0);
    c.center_text("SPECTACLE FAIL", 40, PocketOSTextSize::Small, 0xF800);
    c.center_text("BACKSPACE: HOME", 75, PocketOSTextSize::Small, 0xFFFF);
}
static bool spectacle_event(PocketOSAppContext& c,const PocketOSEvent& e) {
    return e.type==PocketOSEventType::SwipeDown && c.launch_app("LAUNCHER");
}
#endif
