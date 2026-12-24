# PocketGUI — reusable object components

The shared public classes in [pocketos/gui.h](../src/pocketos/gui.h)
implement PocketGUIObject and draw with PocketOSAppContext RGB565
primitives/theme tokens. Pure bounded state/geometry is in
[gui_models.h](../src/pocketos/gui_models.h) and
[knob_model.h](../src/pocketos/knob_model.h). No dependency on RIDDIM,
audio drivers, Song/Player, filesystem, heap allocation or hardware clocks
inside these widgets. Application controllers own state persistence,
focus, input routing, invalidation of external changes, and actual actions.
Use nonnegative bounds inside the display; widget coordinates are logical pixels.

## Components and API quick reference

| Class (namespace pocketos) | Model / data | Interaction |
| --- | --- | --- |
| PocketGUIKnob | Normalized 0..1 or configured linear/log numeric range, caller formats units | Tap, horizontal drag, focus/keys, reset, change callback |
| PocketGUIWaveformView | Borrowed uniform min/max sample bins (1..4096), exact source frame count/rate | Trim range, playhead, view window, marker callback |
| PocketGUIPianoKeyboard | MIDI range 0..127, up to 8 distinct held tokens | Press/release, glissando, focus navigation, cancel |
| PocketGUILevelMeter | 1 or 2 independent measured integer channels, caller clock | Horizontal/vertical, segmented or solid, peak and clip display |
| PocketGUIDataGrid | Virtual rows/columns, callbacks with stable row/column coordinates | Selection, focus, scroll, edit request/read-only, styles |
| PocketGUIToast | Caller-provided message, age and duration | Non-interactive timed notification pill |
| PocketGUITextView | Borrowed bounded plain-text bytes, measured line wrapping | Line scroll, page navigation, focus, font size and theme |

### Toast

Applications continue to call `context.alert(title, message, duration_ms, accent)`.
The native core wraps the request as a synchronous `PocketOSEventType::Notification`
and routes it through `Silk::dispatch` before app, PULSE or text-edit handling.
Silk copies source, title and message into bounded storage (11, 31 and 63
characters, plus terminators) and owns the active toast and FIFO ring of eight
waiting items. There is no allocation or borrowed string lifetime after dispatch.
If full, the newest request is rejected (internal saturating drop counter);
the visible and queued notifications keep their order. A queued toast starts its
own full duration when promoted at render time. No public alert signature changed.

`PocketGUIToast::render(context, bounds, message, accent, age, duration)` owns
the original native RGB565 drawing, including the 58-pixel pill, 18-pixel side
margins, original text fitting and centering, theme surface/text colors, and
last-1000-ms fade (or the entire duration for shorter toasts). It draws nothing
at expiry. Silk selects the centered or bottom placement when PULSE is open.
Source and title remain metadata, not visible additional text. This is a timed
notification queue, not a persistent notification history.

### Toggle

```cpp
PocketGUIToggle enabled({10, 20, 180, 108}, false, on_changed, user);
enabled.set_value(context, true);        // animate a programmatic change
enabled.set_value(context, false, false); // immediate synchronization
enabled.render(context);                // on the theme Background
// For a card: enabled.render_on(context, context.theme_color(PocketOSThemeColor::Surface));
```

The standard toggle uses the original Alarm capsule, white thumb, RGB565
color interpolation and 180 ms smoothstep in both directions. It owns its
logical value and timestamped visual transition; there is no scheduler pointer
to widget memory, so removal, copying and recycling cannot leave dangling
animation slots. It samples the PocketOS monotonic clock and global animations
setting when rendered or changed. The normal Core frame cadence renders the
motion; the input/change path invalidates immediately. A rapid reversal
samples the actual elapsed time and starts from there. Disabling animations
snaps to the logical state on the next render/change. A programmatic change
never invokes the callback; a visible Tap inside the full bounds changes the
logical state and calls it once. Keep the widget instance across frames to
animate it. The legacy stateless `context.gui_toggle` draws the same art at
the exact endpoint (no hidden global state). Alarm keeps one widget per
schedule slot and resets visual state on load/add/edit/delete; it owns
persistence and alarm scheduling, not switch rendering.

### Knob (#24)

```cpp
PocketGUIKnob cutoff({10, 20, 140, 120});
cutoff.configure(20, 20000, 0, 1000, KnobMapping::Logarithmic);
cutoff.set_callback(on_change, user); // PocketGUIValueFn receives domain value
cutoff.set_label("CUTOFF", "1000 Hz"); // caller owns formatted strings
cutoff.set_focused(true);
```

The existing `set_value/value` interface is normalized 0..1, even after
configuration; `set_domain_value/domain_value` uses numeric units.
Without configuration the original appearance, tap (+10% with wrap) and
100-logical-pixel horizontal drag are unchanged. Linear or positive
logarithmic domains can opt into a step anchored to minimum; step=0 means
continuous. Both endpoints remain reachable even if the last interval is
shorter. Ranges, limits and defaults must be finite and ordered; invalid
configuration preserves the old state. The bounded step count is at most
one million. Configured taps/keys use one domain step, or 10% normalized
travel for continuous controls. Arrows clamp rather than wrap. Activation
resets to the configured default; Escape clears assigned focus. Programmatic
updates and reset never invoke the callback; a consumed input that changes
the value invokes it exactly once. Controllers own formatting and external
invalidation; no hidden global focus or audio dependency. Disable, focus
loss, direct derived hide and explicit cancel end a drag; cancel before
hiding through a base reference or destroying the widget. Focused enabled
controls display a themed outline; disabled controls suppress interaction.

### WaveformView (#25)

```cpp
PocketGUIWaveformView wave({10, 20, 300, 100});
// Peaks must outlive the view and remain immutable while attached.
// Each bin covers an equal fraction of the source; aggregation is bounded.
WaveformPeak peaks[] = {{-32768, 32767}, {-8000, 10000}};
wave.set_data(peaks, 2, 48000, 48000);
wave.set_trim({1000, 40000});
wave.set_view({0, 48000});
wave.set_playhead(12000);
wave.set_callback(on_trim_changed, user);
```

Source frame ranges are half-open with at least one frame. Invalid settings
return false without mutation. set_data resets range/view/playhead; clear
detaches the borrowed source. The controller produces min/max bins off the
render thread, chooses view range for zoom/pan, and derives normalized values
with model().normalized(frame) if needed. No decoding, allocation, sample
playback or destructive trimming. Render aggregates bins on pixel boundaries
and clamps marker ordering. Keyboard focus is explicitly assigned by the
controller; no-data and disabled states do not modify trim.

### PianoKeyboard (#26)

```cpp
PocketGUIPianoKeyboard keys({10, 20, 400, 120});
keys.set_range(48, 72);
keys.set_callback(on_note, user);
// callback: void(void*, uint32_t token, uint8_t pitch, bool pressed)
keys.press(101, 60); // separate mapped physical input
keys.press(102, 60); // same pitch, separate voice identity
keys.release(101);
keys.cancel();        // release all, including 102
```

Black keys are drawn after white keys, with priority during hit-testing.
Edge black keys are clipped at a range boundary; an all-black range is
rejected. If a widget is too narrow for visible black keys, enlarge it or
narrow the range. Key labels are optional and omitted when they do not fit.
The vocabulary is MIDI C-4 = 60. Token 0 and the two highest uint32 tokens
are reserved (internal touch and navigation); the model has eight held slots.
A new pitch on the same token releases the previous pitch. Exhaustion returns
false, without stealing. Invalid range changes preserve active held notes.
Range changes, disable, direct derived hide, focus loss and explicit cancel
release held notes. The controller **must** call cancel before object
destruction, app exit, overlay takeover or hiding through a base reference;
it must keep callback targets alive and avoid callback reentry. Release is
not an audio command until the caller maps it to its backend. Native SILK has
one pointer, not multitouch; additional physical input mapping is external.
Tap-only/navigation activation is an immediate press/release pair; a consumer
can schedule a short note for instantaneous input. See CONTROLS.md.

### LevelMeter (#27)

```cpp
PocketGUILevelMeter meter({10, 20, 40, 160});
meter.configure({-9600, 0, -1200, -300, 500, 2400, true}, 2);
meter.set_orientation(PocketGUIOrientation::Vertical);
meter.set_labels("-96", "0");
meter.update(0, -1200, false, now_ms);
meter.update(1, -300, true, now_ms);
if (meter.tick(now_ms)) context.invalidate();
```

Each channel provides a measured scalar; integer scale units are caller
defined (example centidBFS, not DSP). Clip is an explicit measurement flag
latched until reset_peaks/unavailable/reconfigure. Hold and decay operate
on supplied monotonic modulo-32-bit milliseconds, with intervals below
2^31 ms. Zero decay holds the peak indefinitely; show_peak=false hides it.
Peak decay is in scale units/sec, bounded below the display floor and current
level. A saturated scale value isn't automatically a clip. No-data is
distinct from a measured minimum. The controller invalidates after updates
and calls tick as needed; the meter never polls hardware or sleeps. Normal,
warning, danger colors default to theme accent/amber/red or caller overrides.
Vertical labels are at top/bottom; horizontal labels at left/right.

### DataGrid (#28)

```cpp
PocketGUIDataGrid grid({10, 20, 600, 300});
grid.model().dimensions(256, 8);
grid.set_geometry(70, 32, 40, 32);
grid.set_source(read_text, on_grid_action, user);
grid.set_style(optional_style);
grid.model().scroll(32, 0);
grid.set_focused(true);
```

Text callback fills an immediate 64-byte buffer (component forces NUL).
DataGridLabel distinguishes cell, row header and column header. Invalid
header axis uses UINT32_MAX. DataGridStyle supplies optional RGB565 ink
and background for a cell/header. The action callback receives Select or
Activate with exact row/column coordinates, not a row ID or application
object; the consumer maps to stable IDs and opens an appropriate editor.
No direct mutation of data, assumed music syntax or text input policy.
Editing can be disabled or read-only. Complete visible cells only are
rendered (no iteration across entire source, no data ownership); resizing
clamps scrolling and selection is revealed on explicit keyboard/selection
navigation. User scrolling does not force the selection back on screen.
The application must keep its callback targets alive and invalidate when
external content changes. Callback work must be bounded and must not
reenter the object. App scroll buttons may call model().scroll/scroll_by
to avoid globally reserved vertical SILK swipes.

### TextView (read-only reader)

```cpp
PocketGUITextView reader({12, 72, 776, 320});
// Document source must outlive the reader attachment.
reader.set_text(document, document_bytes);
reader.set_text_size(PocketOSTextSize::Normal);
reader.set_focused(true);
reader.render(context);
// Controller's on-screen next-page button:
reader.page(context, +1);
```

Source bytes are borrowed and immutable while attached, with an explicit length
(not necessarily NUL-terminated) up to 128 KiB. Invalid source requests fail
without replacing the existing document; clear detaches it. Replacing the
document resets reading position. Width/font changes reflow around the current
source byte; height changes alter the visible page. Blank lines and CR/LF/CRLF
are preserved. Words wrap at measured glyph widths, with long words and extremely
wide lines split as needed to fit the 255-glyph display buffer. The native
bitmap font is ASCII, so common Latin accents, smart quotes and dashes are
transliterated for display and unsupported Unicode becomes one '?' per valid
codepoint (one per invalid byte). Source bytes are never rewritten. This is
plain text, not a Markdown/HTML interpreter or text editor.

Default colors use the active Background/Text/TextMuted theme slots. The
controller may override the background with set_background(rgb565) and restore
the theme background with use_theme_background(). The full glyph raster is
allowed for at the right edge, and only complete visible lines are rendered.
A zero/undersized viewport draws nothing. Scroll position is clamped so no
extra blank page follows the document end. at_start()/at_end(context) support
controller-owned page controls; position() is the top source-byte offset.

No allocation, filesystem access, global bindings or document-sized index.
Each line uses 256 stack bytes. The view's fixed-size recent-history ring has
64 offsets, with an additional 64 sparse checkpoints (one per 2 KiB of source).
Rendering measures only visible lines. Backward traversal reuses history or
refills it from a preceding known checkpoint or paragraph boundary; reflow
invalidates cached offsets and may scan the paragraph up to the reading position.
This bounds RAM and avoids repeated full-document scans in normal sequential
reading even for a long undivided paragraph.

Tap/drag begins focus; keyboard Up/Down scroll a line and Left/Right or
Previous/NextPage navigate by viewport. KeyEscape relinquishes focus. Horizontal
swipes beginning inside the reader page left/right; vertical drag scrolls while
delivered, but default SILK owns SwipeUp/SwipeDown at release. Apps should supply
explicit previous/next controls or reserve vertical gestures in their own
controller if needed, rather than silently changing the shared gesture mapping.
The controller owns source lifetime, event routing, and invalidation on document
or UI changes. No device-specific input adapter or physical acceptance is claimed.

## Buttons under a finger

`gui_button`, `PocketGUIButton` and `PocketGUIChoice` show the finger by
themselves; an app adds nothing. A button changes to the other accent colour
while a finger is down on it and lifting that finger would tap it. The rule
is the one of the tap itself (`Silk::app_touches`): within the tap distance of
the first contact, and not for a touch that belongs to PULSE or a transition.
It is direct feedback, not motion, so it also works with animations off.
Buttons in a console drawing have no tap and do not react.

## Acceptance

Run `sh tests/pocketgui.sh normal` and `sh tests/pocketgui.sh sanitize`.
This harness links the actual gui_objects.cpp renderer and routes real
PocketOSEvent sequences against a deterministic drawing recorder at 240,
800 and 1280 logical pixels, plus degenerate geometry. It checks bounds,
peak aggregation, selection limits, same-pitch token release, range
changes, actual SILK Tap-before-DragEnd order (including the existing
Knob regression), level clipping/hold/wrap, grid virtualization, focus,
read-only and drag versus edit, TextView Unicode fallback, wrap boundaries,
source-length limits, resize, both theme backgrounds, drag/keyboard/page navigation
and full forward/back traversal of a 128 KiB unbroken paragraph. It is not a full native renderer,
physical hardware, visual approval, audio/latency test or RIDDIM screen.
The Foundation CI script runs both test modes.
