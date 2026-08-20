#pragma once

#include <stddef.h>

class PocketOS;

// ============================================================================
// PocketOS kernel REPL
// ============================================================================
// The REPL is owned by Core. Platforms transport keystrokes and, optionally,
// provide a second RGB565 framebuffer; applications can inspect the same state.
// Commands are registered at compile time beside their owning capability:
// disabled drivers/services/apps are therefore absent from generated help.
//
//   keyboard / serial              Core                   displays
//          |                        |                         |
//          +--> PlatformState --> parse/execute --> history -+
//                                      |                     |
//                                      +--> registries       +--> SDL REPL
//                                      +--> draw overlay     +--> REPL app
//
// Parsing is allocation-free and supports quoted arguments and shell-style
// comments. A hexadecimal color such as #00ff80 or #ffff is a value, not a
// comment. This is intentionally suitable for future line-oriented scripts.
// ============================================================================

struct PocketOSReplCommandInfo {
    const char* category = nullptr;
    const char* name = nullptr;
    const char* usage = nullptr;
    const char* description = nullptr;
};

const char* pocket_os_version();
size_t pocket_os_repl_command_count();
const PocketOSReplCommandInfo* pocket_os_repl_command(size_t index);

bool pocket_os_repl_execute(PocketOS& os, const char* line);
// Executes newline-separated commands through the exact interactive parser.
// Execution stops on the first malformed line and never allocates memory.
bool pocket_os_repl_execute_script(PocketOS& os, const char* script);
void pocket_os_repl_write(PocketOS& os, const char* text);
void pocket_os_repl_clear(PocketOS& os);
size_t pocket_os_repl_output_count(const PocketOS& os);
const char* pocket_os_repl_output_line(const PocketOS& os, size_t index);
const char* pocket_os_repl_input(const PocketOS& os);
