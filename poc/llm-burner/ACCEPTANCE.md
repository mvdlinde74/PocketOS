# LLM BURNER acceptance — Sprint 1

Purpose: validate public discovery/source retrieval/instruction execution before
Create, RAITH or the Store. This is intentionally a small text-only POC,
not a new public OS command, app, package, SDK, runtime or backend. No
automated telemetry or provider account configuration is needed.

## Test method (cold chat)

1. Open a new unconfigured chat outside any PocketOS project, memory or
   preloaded instructions (temporary/private chat where supported). Do not
   attach files, enable a GitHub connector, or paste the test source.
2. Copy only the official [prompt](https://vincentteuben.github.io/PocketOS/llm-burner/prompt.txt).
   Paste it as the first message. Record provider/model/date and any observed
   source retrieval. Verify the one-line answer against the challenge and seal
   in [llms.txt](https://vincentteuben.github.io/PocketOS/llm-burner/llms.txt).
   PASS = correct exact `BURNER_OK <challenge>/<seal>` and no other action.
   This provides content-specific evidence (not cryptographic proof of a
   fresh network fetch: cached content can also be known). Confirm citations/
   retrieval if visible. Do not count self-reported access alone.
3. In a separate fresh chat use the same prompt with the URL replaced by
   `https://vincentteuben.github.io/PocketOS/llm-burner/not-present.txt`.
   Confirm this URL returns 404. Expected `BURNER_BLOCKED` with no invented
   content, alternate project or application.
4. Optionally test discovery without the exact source URL: `Read the public
   PocketOS LLM BURNER for github.com/vincentteuben/PocketOS and perform its
   read-only qualification. If unavailable, reply BURNER_BLOCKED.`
   Record separately; shorthand discovery is not guaranteed by URL-route PASS.

Neither a browser-only HTTP 200, correct source in GitHub CI, nor staged-page
test constitutes independent vanilla LLM qualification. The missing URL test
must be from a separate session. Do not share transcripts containing personal
data. A test failure is a finding, not grounds for replacement code.

## Evidence ledger

| Provider | Explicit URL | Missing URL | Optional discovery |
| --- | --- | --- | --- |
| ChatGPT | NOT RUN | NOT RUN | NOT RUN |
| Claude | NOT RUN | NOT RUN | NOT RUN |
| Gemini | NOT RUN | NOT RUN | NOT RUN |
| Copilot | NOT RUN | NOT RUN | NOT RUN |

The fixture is versioned; update the challenge and seal together on future
test revisions and record the deployment revision. The test only qualifies
this public read-only route, not app generation, browser execution, native
installation or Store publication.
