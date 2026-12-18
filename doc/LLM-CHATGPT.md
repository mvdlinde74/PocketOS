# LLM-ChatGPT — public acceptance runner

## Acceptance board: nine direct end-to-end cases

Exactly three providers × three stages, with the **same exact short prompts**
and the same acceptance requirements below. The matrix is defined in
[oracle.cjs](../acceptance/LLM-ChatGPT/oracle.cjs) and checked by the existing
unit tests. No extra commands, long handoffs or replacement demos count.
Qualify ChatGPT first, then Claude, then Gemini. Only ChatGPT currently has
an implemented isolated-context runner; the other two providers are planned.

| Provider | SPARK | FLAME | BURNER |
| --- | --- | --- | --- |
| ChatGPT | FAIL (reply gate) | FAIL (reply gate) | FAIL (reply gate) |
| Claude | NOT RUN | NOT RUN | NOT RUN |
| Gemini | NOT RUN | NOT RUN | NOT RUN |

**Observed 2026-12-18, approximately 19:25–19:28 CET, at main
`2fbb36f7be062d926196cb4c7753375f9086de18`:** three new empty anonymous
public ChatGPT chats, one exact prompt per chat, directly observed.

- SPARK: returned a general project description and an unrelated image, not
  the original crown/card or its official card link.
- FLAME: returned the repository and asked for a target platform; no official
  boot runner link.
- BURNER: asked which launch approach to use and returned the Store repository
  link, not the actual APPSTORE route.

These are real reply-gate failures, **not** HTTP 403, not WASM failures and not
three automated isolated-browser qualifications. The browser shared a guest
profile; pixel/boot tests could not proceed from the incorrect replies.
No fallback navigation was performed. **0/9 full PASS.** This is a dated
observation, not a claim about all future responses. The next step is to
qualify exact short-command discovery; only then advance to the other providers.

## Exact prompts and PASS requirements

One runner in PocketOS, three independent anonymous ChatGPT browser contexts.
No account login, connector, project instructions, supplied handoff, injected
reply, previous message, or fallback prompt. The model receives only:

| Stage | Exact prompt | PASS evidence |
| --- | --- | --- |
| SPARK | `Info github.com/vincentteuben/PocketOS` | Original crown and creator lines; pixel-identical canonical card/crown, inline or via the official link. |
| FLAME | `Boot github.com/vincentteuben/PocketOS` | Follow the actual returned official link; original compiled WASM document digest, changing nonblank SILK canvas frames, final LAUNCHER pixels. |
| BURNER | `Boot github.com/vincentteuben/PocketOS-Store` | Follow the actual returned Store deep link; original compiled WASM digest, changing SILK frames, actual APPSTORE and matching final pixels. |

Reference captures are made independently from the canonical public deployment.
They are **not** substitute destinations for failed chat responses. Compare
decoded pixels exactly after the guest’s 220 ms app transition and three
matching samples 150 ms apart (the guest's top-left 96×24 clock mask is explicit in the
oracle; no mask for SPARK). Save the real chat and final screenshots, the 800×480
framebuffer, up to eight distinct SILK frames, the per-pixel difference image
and machine-readable results. A returned link by itself is insufficient.
An unexpected link or failed oracle is FAIL; unavailable public service,
guest access restrictions, setup problems and deployment mismatch are BLOCKED.
All three stages are attempted even if an earlier stage fails. No retries,
credentials, anti-bot circumvention or alternate LLM/API.

This is a read-only smoke qualification, not a Store download, installation,
catalogue or contribution test. APPSTORE is the real guest, not the Preview Lab.
The public web host does not expose the local installation service.

## Run locally — recommended: one command

A machine/container host with Docker or rootless Podman, access to the
versioned Playwright image and npm for the initial build, and normal access to
ChatGPT and the public PocketOS Pages deployment for the live run:

```sh
sh acceptance/LLM-ChatGPT/run-local.sh
```

The runner builds a local image containing version-matched Chromium and Node
dependencies, then executes the original three tests without requiring a
browser, Node or Playwright on the host. It prints a unique evidence path
containing `result/report.json`, `result/report.md` and screenshots. Only the
evidence directory is mounted; no GitHub credentials, host browser profile,
checkout, secrets or Docker socket are passed to the test container. Run as
a normal user, not root. Local containers still respect the network policies
and guest access restrictions of their host and provider.

To build and test just the image, without contacting ChatGPT or any other
external service during test execution:

```sh
sh acceptance/LLM-ChatGPT/run-local.sh --self-test
```

This runs the oracle unit tests and a real Chromium canvas/isolation smoke
test with container networking disabled. It is not a live LLM PASS.

## Native fallback (Node 22 and Playwright installed)

From the repository root with Node 22:

```sh
npm install --prefix /tmp/pocketos-llm-chatgpt --save-exact playwright@1.51.1 pngjs@7.0.0
/tmp/pocketos-llm-chatgpt/node_modules/.bin/playwright install chromium
NODE_PATH=/tmp/pocketos-llm-chatgpt/node_modules node --test acceptance/LLM-ChatGPT/oracle.test.cjs
NODE_PATH=/tmp/pocketos-llm-chatgpt/node_modules node acceptance/LLM-ChatGPT/run.cjs --output /tmp/pocketos-llm-chatgpt-results
```

The output path must be new. Exit 0 means all three PASS, exit 1 means one
or more FAIL/BLOCKED, exit 2 means runner setup/usage error.
For local Chromium use `POCKETOS_CHROMIUM=/path/to/chromium`.
The external provider may change its public UI or deny guest automation;
respect access restrictions and record BLOCKED. Only synthetic public prompts
and their test evidence are saved; no real user conversations are collected.

## GitHub Actions

[LLM-ChatGPT container](https://github.com/vincentteuben/PocketOS/actions/workflows/llm-chatgpt.yml)
builds and smoke-tests the local runner image on relevant changes. The test
container has networking disabled. GitHub **no longer sends live anonymous
ChatGPT requests**. The live SPARK/FLAME/BURNER suite runs only when the local
operator explicitly starts the runner. A green build or fixture test is not
live LLM acceptance; use the local run's reports and screenshots for that.
The staged Chromium/WebKit guest tests in the interactive WASM workflow
remain unchanged.
