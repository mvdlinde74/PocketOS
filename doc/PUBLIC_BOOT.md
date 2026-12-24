# Public boot acceptance

Canonical public URL: https://vincentteuben.github.io/PocketOS/

## Experience

- Opening the URL starts the real compiled ATUM BURNER → RAITH → PocketOS launcher without a user gesture, account or local build. The developer candidate retains manual IGNITE.
- If automatic boot fails, the same page offers Start PocketOS; `?manual=1` skips auto-boot. JavaScript and WebAssembly are necessary.
- Touch and mouse operate the same RGB565 pixels; controls and diagnostics collapse by default. Audio activates with the first trusted normal interaction; no dedicated sound button is needed, and cold boot remains gesture-safe. No automatic sensor permission, HTTP enablement or boot-cache install. Guest app storage is origin-local if supported. The public static site does not provide the developer local API, so in-guest HTTP Store installation is not supported there.
- Download the self-contained HTML for compatible offline browser execution; file-origin storage may differ. Native devices still use their documented target builds.
- LLMs should open the URL when supported or offer exactly one direct boot link. Fetching GitHub is not a prerequisite to opening the URL. No host instruction can guarantee automatic tool access or execution in every LLM.

## Trust and qualification

The interactive workflow compiles the pinned actual images, runs the existing Node and Chromium/WebKit acceptance, stages the exact same embedded bytes with public boot mode enabled, then cold-boot tests the staged site in Chromium and mobile-emulated WebKit. It checks launcher pixels and input, first-interaction sound activation, reload, manual mode and recovery. No claims of physical iPad or third-party LLM qualification follow from emulation. Cross-provider Boot and Create end-to-end sessions have their own acceptance matrix in the [PocketOS Store](https://github.com/vincentteuben/PocketOS-Store/blob/main/ACCEPTANCE.md).

Only successful main push/manual runs can upload and deploy the public Pages artifact. PRs test but never deploy. The previous frozen Safari preview workflow is retired. The Pages source must be GitHub Actions. The deployment remains the last successful publication if a subsequent build fails. The source commit (12-character prefix) and native framebuffer resolution are visible immediately below each runner canvas. The label is embedded at build time, not fetched from the latest manifest, so even a cached or offline runner identifies its own source. A local dirty/unversioned build is marked accordingly and cannot be staged as a public CI build. Compare the full commit and SHA-256 with `boot.json` (standard) or `hidpi.json` (native HiDPI). Pages is static and needs no server or paid PocketOS subscription; provider limits still apply.

See [controls](../CONTROLS.md), [target guide](BUILD_AND_TARGETS.md), [LLM protocol](../llms.txt) and [workflow](https://github.com/vincentteuben/PocketOS/actions/workflows/interactive-web.yml).

## Preview Lab (separate Create draft route)

The same site stages the trusted [Preview Lab](https://vincentteuben.github.io/PocketOS/create/) from a reviewed, exactly pinned Store revision and tests the actual staged file in Chromium and WebKit before deployment. Check create/preview.json for the Store revision and page SHA-256. App source stays data in the host and runs only after a user click in an opaque sandboxed iframe and disposable worker. The Lab is not a native PocketOS launch, Store validation or publication of the app. No arbitrary community app is executed in CI. See the [Store browser handoff](https://github.com/vincentteuben/PocketOS-Store/blob/main/BROWSER_PREVIEW.md).

## Public Ask and Info (read-only)

The same deployment stages the [four-command protocol](https://vincentteuben.github.io/PocketOS/protocol.html), [Ask handoff](https://vincentteuben.github.io/PocketOS/ask-handoff.txt) and [creator card](https://vincentteuben.github.io/PocketOS/info.html). The card references the staged byte-for-byte original crown; it does not boot the OS or contact an AI service. Ask uses the reader's own LLM and public sources; there is no PocketOS-hosted AI endpoint. The public browser test checks the staged card and handoff, not third-party LLM compliance.

## Single-fetch Create draft kit

The public workflow stages [create-llms.txt](https://vincentteuben.github.io/PocketOS/create-llms.txt) from the exact pinned Store and RAITH sources alongside the same tested Preview Lab. It contains the source excerpts, proposal/approval rules, app API, metadata, journal and link/paste transport, with a matching [provenance manifest](https://vincentteuben.github.io/PocketOS/create-kit.json). A restricted assistant can read this single explicit URL as its first fetch; no SDK or ZIP is required for the local draft. Full canonical Store builds and submission still require their complete current sources and validation. No provider acceptance is inferred from CI. A truncated or inaccessible kit requires attaching the actual text or official source archive.

## Cold-chat direct-link handoffs

The command guide also stages copyable [Boot](https://vincentteuben.github.io/PocketOS/boot-handoff.txt) and [Info](https://vincentteuben.github.io/PocketOS/info-handoff.txt) prompts. They embed the exact official Pages destination and instruct the host to return the same clickable URL even when retrieval is unavailable. This avoids GitHub search and collisions with other projects named PocketOS. Ask and Create keep source-access requirements. The four short GitHub commands remain supported where discovery works; they cannot be guaranteed in an unconfigured LLM. Acceptance requires a real fresh-session test in each provider (including failed retrieval), not only the staged-page browser test.

Manual provider acceptance (no connector, project context, uploaded files or prior chat):

1. In a fresh Claude chat send the original `Info github.com/vincentteuben/PocketOS`. Record whether the canonical source is actually retrieved; a different owner's repository is a FAIL. If retrieval fails, do not mark the short command as supported.
2. In a second fresh chat paste the Info direct-link handoff verbatim. PASS requires the exact original card or only the exact clickable Pages URL (never a substitute crown, repository summary or guessed project). Open the link in the browser and verify the original crown, slogan, name and email.
3. In a third fresh chat paste the Boot handoff. PASS requires an observed official browser boot or only the exact clickable browser-runner URL. Check actual boot separately from the chat's response.
4. Check Ask/Create with blocked GitHub retrieval: use exact official sources if readable; otherwise request the relevant attachment or report the block. No alternate project or framework.

Record provider/model, date, exact prompt, retrieval outcome, response and actual browser/run evidence. The reported Claude Sonnet 5.5 screenshot on 2026-12-18 shows the bare Info command selecting an unrelated repository after an aborted fetch; short-command acceptance is therefore open until retested.

## Minimal cold-chat LLM BURNER (Sprint 1)

[Public test prompt](https://vincentteuben.github.io/PocketOS/llm-burner/prompt.txt) ·
[public source](https://vincentteuben.github.io/PocketOS/llm-burner/llms.txt).
The tiny read-only test is staged alongside the existing Pages site and the
public browser regression verifies byte-exact access and missing URL behavior.
It does not boot a runtime, generate an app, disclose personal data or require
GitHub credentials. Manual cold-chat PASS/FAIL/BLOCKED remains separate; see
[poc/llm-burner/ACCEPTANCE.md](../poc/llm-burner/ACCEPTANCE.md).

## Boot the real Store application

`Boot github.com/vincentteuben/PocketOS-Store` routes to
[the official runner with APPSTORE selected](https://vincentteuben.github.io/PocketOS/?app=APPSTORE).
SILK runs normally before the guest launches the existing APPSTORE via a
fixed allowlisted command. Other `app` values do not launch anything.
The native Store screen and read-only Chronicles use a pinned, embedded
accepted catalogue snapshot; opening them does not fetch or execute app code.
Create an app is visibly disabled. Open shows format/availability details;
`raith-web-v1` is not executable by the native `.pos` runner. The public
static host has no local `.pos` installation service, and launching the
Store does not grant network, storage-write or sound permission.
The [LLM-ChatGPT acceptance runner](LLM-CHATGPT.md) independently checks this
route after testing Info and Boot in separate cold sessions.
