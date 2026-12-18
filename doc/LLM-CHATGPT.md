# LLM-ChatGPT — public acceptance runner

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
