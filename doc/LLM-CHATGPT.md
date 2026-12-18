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

## Run locally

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

[LLM-ChatGPT](https://github.com/vincentteuben/PocketOS/actions/workflows/llm-chatgpt.yml)
runs automatically after successful main WASM build and Pages publication, or
via Run workflow on main. The artifact `LLM-ChatGPT-evidence` contains
`report.json`, `report.md` and per-stage images and results (7-day retention).
The external live workflow is intentionally separate from deterministic
PR checks: provider availability must not be misreported as a code regression.
The staged Chromium/WebKit tests and oracle unit tests are independent
implementation evidence, not proof of cold ChatGPT success.
