# Technical debt — clean-crown sprint, 2026-12-19

Baseline: `c023bcbbff5e6c1e202642e560a67d6813e1cbb7`.
The quick gate is `sh build.sh fast`; cold measurement uses `sh build.sh fast clean`.
Use the protected maintainer PR and full CI. Physical device acceptance is separate.

| Debt | Status | Acceptance / remaining work |
| --- | --- | --- |
| TD-01 Legacy HTTP request size | Fixed truncation overread | Real adapter rejects oversized authority/request before connecting. Still synchronous HTTP only; bounded asynchronous transport and TLS remain. |
| TD-02 TODO/legacy storage | Partial | No automatic overwrite on load; readable corrupt or partial DB protected; native legacy temp/flush/replace. A false/zero legacy read is ambiguous, so explicit edits may still replace unavailable data. Introduce status-bearing read and portable versioned codec before declaring data-loss prevention complete. Test interruption and migration on hardware. |
| TD-03 ABI handle identity | Fixed handle reuse | Per-instance registered identity, null guards, bounded ABI service strings, HTTP denial status; complete permissions and precise storage result mapping still need review. |
| TD-04 TODO reminders | Open | Persist calendar deadlines, background alert delivery, reboot and clock-unavailable acceptance. |
| TD-05 IPC and registry | Partial | Bounded IPC reads and uint32 wrap regression; registry overflow handling still open. |
| TD-06 App translation units | Open | Split individual apps with a stable shared utility interface; move mutable app globals into instance state; do not break feature-profile builds. |
| TD-07 Contracts | Open | Keep canonical pins and validate all target adapters before eliminating offline copies. |
| TD-08 Native Store | Open | Verify package schema, trust and scoped installation; existing Store web path remains independent. |
| TD-09 DOMOTICA | Partial | Empty default endpoints; opt-in deployment configuration, unsuccessful native requests do not select a scene. Async and HTTPS remain. |
| TD-10 Responsive UI | Open | Shared render/hit-test geometry across all device profiles; preserve controls in CONTROLS.md. |
| TD-11 RIDDIM | Open | Preserve V1/V2 and device capability compatibility until real audio regression tests pass. |
| TD-12 Warnings and test traceability | Partial | Strict GCC fast/legacy build and new regression tests; API coverage map remains open. |
| TD-13 Archive | Partial | Ignore generated build directories; remove only identical duplicate design blobs, keeping originals and alternate distinct artwork; historical documentation cleanup remains. Git history retains old objects. |
| TD-14 System app | Open | Consolidate diagnostics in a swipeable System app while retaining IDs and console compatibility; update controls and target acceptance. |

DOMOTICA deployments must explicitly define the `POCKETOS_DOMOTICA_*_URL` macros
outside committed sources. If previously checked-in defaults were actual credentials,
rotate them; deletion from current source does not remove them from Git history.
