# Create tester sprint — 2026-12-18

Owner direction: publish the three approved application candidates only after the existing independent review and required CI gates, then make the first-party Create path easier to test. No native runtime, contract or Store application ABI changes.

## Baseline (GitHub observation, 18 December)

- PocketOS main at `292768a225966585f58c53367280fde4cb676150`: 10 listed main workflows green.
- Store main: zero accepted listings; three open app PRs: #10 NEON MUNCH, #11 CROWN RELAY, #12 Two Islands Riddim (Team Dushi). #10 and #11 previously reported green validation; #12 action required. These are not publication results.
- GitHub 14-day traffic: PocketOS 5,196 clones (348 unique cloners), 48 views (7 unique visitors); Store 255 clones (116 unique cloners), 6 views (2 unique visitors). CI, agents and automated fetches can contribute; not counts of human testers or successful creations.
- No unknown contributor submission was observed. No reliable information about conversations that never submit a PR.

## Sprint list and owners (fictional team roles; evidence below is technical)

| Priority | Owner | Deliverable / exit gate |
| --- | --- | --- |
| P0 | Frank / Charaf / Jan | Check exact app PRs and CI; request independent review for owner-authored candidates; merge sequentially once rules pass; verify apps and catalogue on official main. |
| P0 | Eline / Lisa | One shareable mobile-first tester entry, explicit ChatGPT/Claude paths, editable app idea, copy prompt, manual clipboard and text-kit fallback, and direct official Preview Lab. |
| P0 | CP / Kevin | No silent telemetry. Voluntary structured stage report with provider, retrieval route, observed outcome, bounded reason and explicit report sharing; never send chat text, app source or the idea. |
| P0 | Bob / Jan | Chromium and WebKit staged public-page checks: provider switch, prompt, source fallback, report contents, copy fallback, reset and no horizontal overflow. Existing cold-boot and Lab tests remain. |
| P1 | Isis / Eline | Five unfamiliar testers each try a fresh chat. Record source, proposal, explicit approval, build, real play, journal, optional submission. No provider pricing or pass claims without evidence. |
| P1 | Senta / Frank | Review structured reports and triage repeated failure reasons. Count only submitted reports; do not infer a completion rate from clone traffic. |

## Tester flow

Share `https://vincentteuben.github.io/PocketOS/testers.html` **only after the tested Pages deployment has completed**. Pick provider, type an original idea, copy and paste into a new chat. The prompt requires the actual single-fetch kit, a proposal/cost estimate and explicit Build approval. If text retrieval fails, attach the downloaded kit; Store ZIP is for the full Store route. If inline execution is unsupported, follow the official isolated Preview Lab path. No replacement renderer.

Stop at any point and use the optional report. It is generated locally in the page; the tester can copy it privately or open a prefilled public GitHub issue. Opening the issue draft is an explicit action; submitting it requires a GitHub account and a separate user action. The report excludes free text, chat contents, app source, credentials and ideas. Session state is not persisted; switching providers clears the previous report. The site records only in-memory counts of copy success and chat/Lab link clicks, not execution or completion. It does not instrument the external LLM, nor collect hidden events, IPs or fingerprints. Ordinary GitHub Pages/third-party service requests have their usual independent service logging.

Report schema `pocketos.create-feedback.v1`: provider, route, seven stage outcomes (unknown/pass/fail/blocked/skipped), one categorical reason and three interaction counters. The outcomes are tester-reported, not machine-certified. Count a stage as passed only when the tester observed it; do not use clicks or cloned repositories as test success.

## Remaining acceptance

Fresh vanilla ChatGPT and Claude end-to-end trials with unfamiliar testers are still required. Automated page regressions do not establish third-party chat availability, full Store validation, native installation, pricing or physical device acceptance. Publishing is verified separately via the GitHub Pages deployment and its live URL. 
