# Keyboard

**Status:** Partial / semantic adapter · [Contract header](https://github.com/vincentteuben/PocketOS-Contracts/blob/dfc745064b8c35850cfd7b109e4a51248aeea5d0/Keyboard.h) · [Index](CONTRACTS.md)

## Contract

`is_down(uint16_t key) const`, `read(Event&)`; USB HID usage IDs, ordered press/release events.

## PocketOS support

PocketOS maps native keys to INPUT movement, action counters, shell navigation and console text. RAITH desktop arrows, Space, Enter, Escape, F1–F10; Cardputer ADV raw key IDs and focus/page navigation; browser WASD/IJKL and actions; legacy SDL2 keyboard; Android optional virtual text keyboard support must be qualified. Not a universal raw HID queue. The native shared field editor uses the append-only
platform hardware_keyboard / field_text_focus flags and bounded ordered text
queue independently of CONSOLE. SILK dispatches TextInsert, TextErase, TextSubmit,
TextCancel and cursor movement to its PocketGUITextField; only submit/cancel
are delivered to the active application. Apps begin a session with
PocketOSAppContext::begin_text_edit and read text_edit_value on submit.
Focus is released before app exit, PULSE, or cancellation. Touch-only targets
render PocketGUIOnScreenKeyboard; browser hardware presence is an observation,
not a physical detection API. The initial text repertoire is printable ASCII,
with the existing font, no predictive dictionary or emoji font. See
[controls](../CONTROLS.md) for per-target limitations.

## Source

- [src/pocketos/platform.h](../src/pocketos/platform.h)
- [src/services/input.cpp](../src/services/input.cpp)
- [CONTROLS.md](../CONTROLS.md)

Source audit: `c729c6b`. Implementation status is not release qualification; see [CI](https://github.com/vincentteuben/PocketOS/actions).
