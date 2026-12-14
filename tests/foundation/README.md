# Foundation unit recovery — batch 1

Source: supplied PocketOS V1.1 RC1 archive, SHA-256 34dd87daac107ba950442b1ad41ddcc9da6b2f3d5df4a19e7791ca31db1911b2 (matches supplied checksum).

Seven recovered tests from historical tests/pocket_os_core_registry.cpp, pocket_os_graphics_primitives.cpp, pocket_os_resources.cpp and pocket_os_application_abi.cpp. Assertions are retained, the unused old fixture include is replaced by the current internal header, and the original compact harness has a registration bounds check added. These tests need no initialized physical platform. They link current production sources using the existing SDL2 profile without opening a window. No production code change.

Run: sh tests/foundation/build.sh or sh tests/foundation/build.sh sanitize. CI executes both. Do not claim success until the corresponding run completes.

Remaining: migrate historical deterministic platform/fixture from REPL to CONSOLE, restore the other tests and original display/serial profiles, then measure current coverage and link individual results to the API inventory. No claim of full recovery or hardware acceptance. Local environment cannot clone current main (GitHub DNS unavailable); current-source compilation is delegated to CI.
