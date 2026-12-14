// The real Demo renderer; no board-specific API or second application runtime.
#if POCKET_OS_APP_SPECTACLE
static Spectacle* spectacle_show = nullptr;
static uint32_t spectacle_start = 0;
static int spectacle_chapter = -1;
static bool spectacle_failed = false;
#ifndef SPECTACLE_CARDPUTER
static uint16_t* spectacle_pixels = nullptr;
#endif
static void spectacle_exit(PocketOSAppContext&) {
    delete spectacle_show;
    spectacle_show = nullptr;
#ifndef SPECTACLE_CARDPUTER
#ifdef SPECTACLE_TAB5
    std::free(spectacle_pixels);
    Show::release();
#else
    delete[] spectacle_pixels;
#endif
    spectacle_pixels = nullptr;
#endif
}
static void spectacle_init(PocketOSAppContext& c) {
    spectacle_exit(c);
    spectacle_start = c.millis();
    spectacle_chapter = -1;
    spectacle_show = new(std::nothrow) Spectacle(Show::texture_w, Show::texture_h);
    spectacle_failed = !spectacle_show || !spectacle_show->valid();
#ifndef SPECTACLE_CARDPUTER
#ifndef SPECTACLE_TAB5
    spectacle_pixels = new(std::nothrow) uint16_t[Show::W * Show::H];
    spectacle_failed = spectacle_failed || !spectacle_pixels;
#endif
#endif
    if (!spectacle_failed) {
        spectacle_show->enable_position_cache(false);
        spectacle_show->enable_fast565(false);
        c.console_write("SPECTACLE | app init | 10 chapters");
    }
}
struct SpectacleFrame { double seconds; int width, height; };
static bool spectacle_render(void* user, uint16_t* output) {
    const auto& frame = *static_cast<SpectacleFrame*>(user);
#ifdef SPECTACLE_CARDPUTER
    return Show::frame(*spectacle_show, frame.seconds, output);
#else
#ifdef SPECTACLE_TAB5
    // At native 720p the compositor writes directly into Core's PSRAM
    // framebuffer; only rotated modes need a separate scaling surface.
    if (frame.width == Show::W && frame.height == Show::H)
        return Show::frame(*spectacle_show, frame.seconds, output);
    if (!spectacle_pixels)
        spectacle_pixels = static_cast<uint16_t*>(heap_caps_aligned_alloc(
            16, size_t(Show::W)*Show::H*sizeof(uint16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (!spectacle_pixels) return false;
#endif
    if (!Show::frame(*spectacle_show, frame.seconds, spectacle_pixels)) return false;
    // Keep the original 16:9 show, letterboxed in the guest framebuffer.
    int w = frame.width, h = w * Show::H / Show::W;
    if (h > frame.height) { h = frame.height; w = h * Show::W / Show::H; }
    if (w <= 0 || h <= 0) return false;
    const int left = (frame.width - w) / 2, top = (frame.height - h) / 2;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
            output[(top+y)*frame.width+left+x] =
                spectacle_pixels[(y*Show::H/h)*Show::W+x*Show::W/w];
    return true;
#endif
}
static void spectacle_update(PocketOSAppContext& c) {
    const uint32_t elapsed = (c.millis()-spectacle_start) % (Show::duration*1000u);
    SpectacleFrame frame{elapsed/1000.0, c.width(), c.height()};
#ifdef SPECTACLE_CARDPUTER
    const bool rendered = !spectacle_failed && c.draw_rgb565_frame(Show::W, Show::H, spectacle_render, &frame);
#else
    const bool rendered = !spectacle_failed && c.draw_rgb565_frame(c.width(), c.height(), spectacle_render, &frame);
#endif
    if (rendered) {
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
