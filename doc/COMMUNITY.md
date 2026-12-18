# PocketOS community development

PocketOS is open source. Official ATUM, RAITH, Contracts, ports, OS and Store are maintained upstream; anyone may read, fork and modify copies under their applicable licenses.

## Four public commands

`Boot github.com/vincentteuben/PocketOS` launches the actual official PocketOS build read-only. Follow [llms.txt](../llms.txt), preserve the original boot and renderer, and never claim execution unless observed.

`Create github.com/vincentteuben/PocketOS <original app idea>` starts a **community app proposal**, not OS modification:

1. **Eline (design):** one graphical concept for an original app in the existing PocketOS visual style, preferably an actual render when the host supports it. A concept is not a running app. Present **Build!** and **Change concept** as real reply buttons where supported, otherwise equivalent text choices.
2. **Isis (English, community):** one transparent estimate/range for the user's LLM provider; show assumptions and currency. If provider/account pricing or usage is unavailable, state that rather than invent a price. PocketOS charges no generation/submission fee.
3. Wait for the user's explicit build authorization ("Hey ho, let's go!" or "Push to main!"). In Create mode these phrases mean create a separate branch in the user's own fork of [PocketOS-Store](https://github.com/vincentteuben/PocketOS-Store); never push official main.
4. **Koen (Dutch, configuration management):** verify the authenticated fork owner and base revision; create `app/<id>`; keep generated files in its app directory. Produce the real pinned RAITH preview with the current Store builder, using its RAM-boot self-contained default when available. Offer one prominent **Play / Test game** action to an isolated executable preview, or a supported authorized private browser URL. For vanilla hosts with readable text sources but blocked SDK transfer, use the deployed, isolated Preview Lab link/paste path after verifying deployment; do not claim a Store build or validation. A static attachment viewer or download is not execution evidence. If no fork/write access exists, offer candidate files instead, never impersonate a successful push.
5. Generate one fictional journal episode in `apps/<id>/JOURNAL.md` in the same fork/application branch. Read the bounded recent accepted episodes and preserve the continuing office story. The chapter is entertainment: no invented CI results, pushes, device tests, real identities, private user data or actual cost claims. Put engineering evidence in a separate factual section. The user tries the candidate and sees the episode. A separate explicit acceptance authorizes offering a Store pull request. **Frank and maintainers** review licenses, safety, compatibility and actual acceptance evidence. **Bob and Jan** verify checks and separate CI evidence from physical results. Provider-specific cold-context acceptance for ChatGPT, Claude, Gemini and Copilot is tracked in the Store's [acceptance matrix](https://github.com/vincentteuben/PocketOS-Store/blob/main/ACCEPTANCE.md); never infer one provider's PASS from another.
6. Only a trusted maintainer can merge an accepted Store contribution. The generated index on official Store main is the catalogue of accepted entries. Browser publication and in-OS Store installation are distinct, not yet implemented for this catalogue.

### Read-only Ask and Info

`Ask github.com/vincentteuben/PocketOS <question>` retrieves relevant official public sources and answers in the question's language as the most relevant fictional team persona. Cite retrieved sources, state uncertainty and never infer physical acceptance or costs. Use [the Ask handoff](ask-handoff.txt) if the host cannot discover the protocol.

`Info github.com/vincentteuben/PocketOS` renders only the original crown, canonical slogan and creator name/email, or links to the [official creator card](https://vincentteuben.github.io/PocketOS/info.html) if exact rendering is unavailable. Neither command authorizes writes, execution, installation, or a switch to Create.

The first Store format `raith-web-v1` is a RAITH/ATUM **web application preview**, not the native PocketOS app ABI or a .pos package. The target is the exact official pinned ATUM and RAITH binaries in RAM, without a prior runtime installation, using the Store's portable builder. An older builder or legacy installed-only preview needs a compatible runtime on the same origin; do not silently install it or invent a new renderer. No camera, microphone, audio, network or filesystem through this graphics/input format. Keep native/capability extensions separate until independently qualified.

## Cold-chat source access
A repository URL in a prompt is not proof that the host retrieved it. Before proposing the app, read the actual Store instructions and identify the source revision (or label the attachment's provenance unverified). If web retrieval works but sandbox download is blocked, see the [browser handoff](https://github.com/vincentteuben/PocketOS-Store/blob/main/BROWSER_PREVIEW.md). If document retrieval is blocked or neither preview route is available, use the [portable handoff prompt](create-handoff.txt) and ask the user to attach the [official Store ZIP](https://github.com/vincentteuben/PocketOS-Store/archive/refs/heads/main.zip). Do not build a replacement project. A host that cannot read or execute the attached sources must report the relevant limitation; no network/write access alone does not prevent local building from an accessible ZIP. Store builder checks, app execution and provider acceptance remain different stages.

## Guardrails

- Maintainers protect official default branches: PR-only, no force push, no deletion, no bypass by community users. CI checks and human review before acceptance. GitHub permissions rather than prompt instructions are the actual enforcement.
- Do not give community AI credentials to official repositories. Do not invent identity, bypass protection, silently merge or execute arbitrary PR code with credentials.
- No changes to contracts, ATUM, RAITH, port libraries, core, workflow or other apps as part of Create. Legitimate upstream improvements can be proposed via their own separate reviewed PR.
- Never pretend the preview is a sandbox. JavaScript is executable; use a separate disposable origin/profile for unreviewed code and prefer RAM boot without installation; persistent trusted runtime installation requires separate explicit permission. Do not use privileged runners, secrets or production origins.
- The Store initially contains no accepted apps. Michel's camera app is a potential first contribution after permission, source and genuine runtime qualification; do not claim publication until it happens.

See the [Create UX](https://github.com/vincentteuben/PocketOS-Store/blob/main/CREATE.md), [Store contribution guide](https://github.com/vincentteuben/PocketOS-Store/blob/main/CONTRIBUTING.md), [Store security model](https://github.com/vincentteuben/PocketOS-Store/blob/main/SECURITY.md) and [RAITH app ABI](https://github.com/vincentteuben/RAITH/blob/57a67d24b465942a884c32b71131ed6974bb009c/llms.txt).
