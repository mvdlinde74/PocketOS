#pragma once

#include <stdint.h>

#include "pocketos/pocket_os.h"
#include "core/silk.h"

// ============================================================================
// PocketOS Core internal contract
// ============================================================================
// Core owns lifecycle, scheduling, optional framebuffer/app shell state and the
// four registries. A headless zero-app image still schedules drivers, services,
// logging and CONSOLE transport. Core never implements target hardware.
//
//     +---------+    +-----------+    +----------+    +---------+
//     | init()  | -> | schedule  | -> | render   | -> | present |
//     +---------+    +-----------+    +----------+    +---------+
//          |          drivers +       app + GUI        VIDEO driver
//          |          services        into RGB565      -> platform ABI
//          v
//     register target-selected components
//
// This header is implementation-facing. Applications use app.h/gui.h and do
// not receive PocketOS::State or any Core orchestration hook.
// ============================================================================

namespace pocketos {

enum class LogLevel : uint8_t;

// Register the target-selected lower layers before their init callbacks run.
void register_drivers(PocketOS& os);
void register_services(PocketOS& os);

// Translate raw platform input into shell/app events and draw shell overlays.
void update_shell(PocketOS& os);
void dispatch_shell_event(PocketOS& os, const PocketOSEvent& event);
void render_shell_overlay(PocketOS& os);
bool shell_launch_app(PocketOS& os, const char* app_id);
// Host Escape: true requests a normal simulator exit.
bool shell_escape(PocketOS& os);
void shell_host_home(PocketOS& os);
void shell_toggle_pulse(PocketOS& os);

// Advance fixed-capacity property animations without heap allocation.
void update_animations(PocketOS& os);
void animate(PocketOS& os, float* property, float target,
             uint32_t duration_ms, uint32_t delay_ms = 0);

// Stage component startup and render its progress before the first app frame.
void update_boot(PocketOS& os);
void render_boot(PocketOS& os);

// Initialize, consume platform input for, and render the kernel CONSOLE. The
// optional auxiliary framebuffer is independent from the main display. CONSOLE
// commands and scripts call public Core/app/service surfaces; persistent drawing
// is consoleayed as a shell overlay before quick actions and notifications.
void init_console(PocketOS& os);
void update_console(PocketOS& os);
void render_console_console(PocketOS& os);
void render_console_overlay(PocketOS& os);

// Publish read-only Core/app metadata into the service-facing registry bridge.
void publish_core_bridge(PocketOS& os);

// Append a bounded log record; the logging service handles external delivery.
void core_log(PocketOS& os, LogLevel level, const char* source,
              const char* format, ...);

} // namespace pocketos
