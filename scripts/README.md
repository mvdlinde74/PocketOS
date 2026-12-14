# PocketOS scripts

Recovered from PocketOS V1.1 RC1; all five .pos files are preserved verbatim.
The historical REPL is now CONSOLE. Scripts contain newline-separated commands,
comments, quoted strings and RGB/RGB565 colors. The interactive CONSOLE and
script runner share a parser. Scripts stop at the first invalid command.

- video_smoke.pos: representative 368x448 panel.
- acceptance_video.pos: universal probe inside 64x64.
- system_smoke.pos: Core, app and service controls.
- validation.pos: GUI and graphics examples.
- serial_smoke.pos: framebuffer-free command probe.

The Foundation suite runs scripts from the repository root using
pocket_os_console_execute_script. These trusted local scripts are not equivalent
to downloaded .pos packages, which have a graphics-only command allowlist.
Physical display and headless-target acceptance remain separate.
