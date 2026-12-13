# PocketOS qualification ledger — 2026-12-13

## Reproducible evidence, not release sign-off

Frozen tested revision: [889b0e030f9fd896d62e9a8071a7e818d37d686e](https://github.com/vincentteuben/PocketOS/commit/889b0e030f9fd896d62e9a8071a7e818d37d686e).

All three GitHub Actions workflows were verified completed/success on that revision:
- [Interactive WASM #19](https://github.com/vincentteuben/PocketOS/actions/runs/49171759443): 31 original app launches, original framebuffer/pixel transport, APPSTORE background pixel oracle, Chromium and WebKit tablet emulation, browser audio PCM queue, storage, IndexedDB cache install/reload/corruption recovery, local package HTTP.
- [PocketOS acceptance #35](https://github.com/vincentteuben/PocketOS/actions/runs/49171759494): native baseline/ATUM regression and FOUNTAIN.
- [RAITH Linux #33](https://github.com/vincentteuben/PocketOS/actions/runs/49171759394): optimized, sanitize and sanitize-sdl jobs all succeeded, including PCM and full hosted acceptance.

The qualified browser artifact is PocketOS-interactive-candidate, artifact ID 16700482208, on interactive run #19. Download from the run's Artifacts section while available. The archive contains the standalone HTML and read-only loopback APPSTORE server. Do not equate this evidence with later commits or a physical device pass.

Keyboard support and real browser keyboard-event regression were added after the frozen revision. Their full workflow acceptance must be established separately before promoting them.

## Release gates still open

| Gate | Evidence needed |
|---|---|
| Physical iPad | Cold Safari start, touch/rotation/focus, audible audio, storage/reload, actual motion permissions and axes. |
| Physical Ubuntu | Actual display and audio, input, persistence and prolonged session per RAITH Linux target ledger. |
| Native ChatGPT | Cold host launch of actual compiled package; standalone browser fallback is not native host success. |
| Web RAITH computer | Replace direct guest device adapters with qualified full RAITH computer contracts for input/audio/storage; preserve pixel oracle and capability boundaries. |
| ATUM installer | Independently trusted package installation; current cache requires byte-for-byte match against embedded images. CRC is not authenticity. |
| APPSTORE and DOMOTICA | Full package screenshot oracle and configured, explicitly authorized real DOMOTICA backend; no real control endpoint ships. |
| Hardware capabilities | Qualify gamepad, orientation, available sensors and timing on real targets; unsupported functions must remain marked unavailable. |

Physical tests must record the exact revision, device, OS/browser, outcome and observed limitations. Use the existing [iPad protocol](../src/platform/atum/interactive/README.md#physical-ipad-acceptance-manual) and [RAITH Linux ledger](../src/platform/raith_linux/README.md#g8-acceptance-ledger).

Do not tag a final G8 release from automated results alone. Protect the pixels.
