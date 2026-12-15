# PocketOS agent instructions

## Controls and target consistency

CONTROLS.md is the authoritative user-facing control map. Every change to
input, gesture defaults, key bindings, physical button mappings, host window
controls or console routing must update the affected section of CONTROLS.md
and the relevant regression tests in the same commit.

Do not create competing control tables in target READMEs. Link to CONTROLS.md
and retain target-specific setup and acceptance evidence. Distinguish shared
SILK actions from app-specific, physical and host-specific actions. Report
unsupported mappings and distinguish implemented, CI verified and hardware
verified. Keep Ubuntu/Windows desktop semantics aligned; any intentional
difference must be documented. Never infer physical acceptance from CI.

Preserve existing platform and contract compatibility unless the change is
explicitly approved. Use pinned dependencies, verify actual CI, and never
claim a push or test has succeeded before checking evidence.
