# Foundation unit recovery

Source: supplied PocketOS V1.1 RC1 archive, SHA-256 34dd87daac107ba950442b1ad41ddcc9da6b2f3d5df4a19e7791ca31db1911b2 (matches supplied checksum).

The RC1 combined suite contains 58 TEST declarations across 22 source files.
The recovered suite now contains 60 TEST declarations: those 58 historical
cases (including migrated current-baseline expectations) and two new VM
package-boundary cases. This is a count of cases, not API or line coverage.
The last verified green unit baseline had 58 cases (594084d); the final two
performance cases require CI. The performance test clocks are synthetic and
must not be interpreted as measured hardware speed.

Run: sh tests/foundation/build.sh or sh tests/foundation/build.sh sanitize.
CI executes both. The deterministic per-instance platform fixture uses the
current CONSOLE API. Historical app order/count, Silk boot appearance and
timing, custom icon resources and target identity have documented baseline
migrations in unit.cpp and Git history. No physical target acceptance implied.

The six display/serial profiles are a separate reconstructed suite under
acceptance/; the NULL, kiosk, freestanding and settings-compile standalone
tests still need recovery. API-to-test traceability and measured coverage
remain open. No claim of full recovery until both suites and standalone
checks pass. No local current-main compilation was performed.

Packed mask regression: 1/2/4/8bpp image, scaled image, font and sample
paths reject truncated, invalid-format, null, zero-sized and oversized
short-buffer descriptors without changing framebuffer pixels or damage.
Odd-sized valid masks retain their last packed sample. This checks descriptor
consistency; callers still own the validity and lifetime of backing pointers.
