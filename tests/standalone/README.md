# Standalone historical acceptance

NULL and kiosk smoke tests recovered from V1.1 RC1; minimal settings and
adapter isolated from the existing RAITH NULL target. REPL renamed CONSOLE.
Settings compile checks cover every current target settings header, all
driver/service/app switches, and the historical invalid AIR configuration.
Run sh tests/standalone/build.sh [normal|sanitize].
This is host acceptance, not physical hardware or a freestanding ELF test.
The freestanding runtime/CRT-free target remains a separate recovery task.
