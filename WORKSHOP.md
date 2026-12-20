# JAPOW Workshop: Building a Japan Backcountry Ski-Film Game with Devin

**Workshop guide and recording run-of-show (snow-first plan)**

Jory builds JAPOW himself with **one Devin session**, using Devin's **XBOX Development** plugin on a **Windows VM with an NVIDIA T4 GPU**. Devin works in small **stacked pull requests**. Credits are limited, so the plan uses one session: no parallel child sessions and no sets of prototypes.

Master prompt: `PROMPT.md` (start with its "PRIMARY PRIORITY: Snow-First Architecture" section). Snow research: `docs/snow-physics-research.md`. Art direction: `docs/art-direction.md`. Spoken script: `RECORDING-SCRIPT.md`.

---

## 1. Workshop overview

**Title:** JAPOW: Building a Japan Powder Ski-Film Game with Devin

**Pitch:** JAPOW is a Windows PC / Xbox backcountry skiing game with EA Skate-style skiing and the big-mountain scope of *Steep*, filmed like a real Poor Boyz / Matchstick ski movie with Warren Miller scale, set in Japanese powder (zones like Niseko and Asahidake). The mood is calm and serene, not a race. It stays a serious skiing game, drawn in a bold black and red Japanese anime style. **Snow is the #1 priority:** temperature and humidity change the snow, from light, dry champagne cold-smoke to heavy wet snow, and the game should make that difference visible and felt. The skier is **Devin, as a plushie**. Jory has never built a game before, and the workshop shows how far Devin gets.

**Pipeline (from `PROMPT.md`):**

1. **Phase 0: plan only.** Devin confirms the T4, compares Unreal Engine 5 and Unity HDRP, recommends one engine, writes a short `docs/plan.md`, then stops and waits for approval. No engine install, no game, no child sessions, no prototypes.
2. **Phase 1: bare Snow Gym.** One plain slope, placeholder art. Four stacked PRs, in order:
   1. `SnowField`: the snow data layer (depth, density, liquid water, crust, tracks and berms), shown with a debug heatmap.
   2. `SkiSnowSolver`: ski physics that reads `SnowField` (sink, planing lift / porpoise, edge hold, drag).
   3. `SnowRenderer`: real 3D trenches and berms, not flat decal tracks.
   4. `SnowFX` + audio: chunks, cold-smoke plumes and surface-reactive snow sound.
3. **Snow Gate.** A side-by-side clip of the same carve in **Champagne Cold-Smoke (−15 °C)** and **Heavy Wet (−1 °C)**. If they look or feel the same, the gate has not passed.
4. **Phase 2: one 60-second Hokkaido vertical slice.** The black and red anime art direction, the plush Devin otter skier (on two skis, never a snowboard), and calm Japanese music, on top of the finished snow.
5. **Phase 3: the rest** of the mountain, touring, tricks, cameras and polish.

**This recording covers:** Phase 0, Devin's first reply, and the first stacked PR (`SnowField`). Later steps are listed for follow-up recordings.

**What viewers learn:**
- How to start a game when you don't know how to build games, by describing what it should feel like
- Why putting the snow first, before tricks, terrain or menus, keeps the most important part from being rushed
- How to make Devin plan first and wait for approval
- How small stacked PRs keep each step reviewable
- How to set up Devin for Xbox/Windows on a T4 GPU VM with the XBOX Development plugin
- How to record the whole thing in one file with OBS Studio

**Story:**
- Inspired by Jared Palmer, who is building a game inspired by SSX and Steep with Devin.
- Jory wanted to do that too, but with skiing, in Japan.

---

## 2. Which model to use in Devin

These are verified from docs.devin.ai on 19 Dec 2026. devinworkshop.dev doesn't mention models anywhere in the labs I read.

**In the Devin web app (app.devin.ai), you pick an "agent" in the message box, not a raw model.** From [Your First Session, "Choosing an agent"](https://docs.devin.ai/get-started/first-run):

> "The agent selector in the message box controls which agent runs your session. You can change it when you start a session or switch mid-session."

| Agent (docs wording) | Docs description |
| - | - |
| **Lite** | "Simple, well-scoped tasks at the lowest cost." |
| **Normal** | "The default. Balances cost and capability for everyday work." |
| **Ultra** | "The hardest tasks. Most capable, and significantly more expensive." |
| **Fusion** | "Frontier-level results at lower cost, by pairing a frontier model with a cost-efficient one." |
| **SWE-2** (research preview) | "Cognition's own software engineering model. Pick a reasoning effort of Medium, High, or Max." |
| **SWE-2.1** (preview) | "Cognition's latest software engineering model, available as a preview through January 4, 2027." Efforts: Low, Medium, High, Extra High, Max. |
| **Free (powered by SWE-2)** | Teams plan only. |

The same page adds: "Higher capability uses more powerful models and costs more. Research previews are available for a limited time and aren't optimized for everyday use. Admins control which agents are available, so you may not see every option."

**Other verified facts:**
- The API's `devin_mode` values are `normal`, `fast`, `fusion`, `lite`, `ultra`, `fast-ultra`, `swe-2-medium`, `swe-2-high`, `swe-2-max`. `fast` is described as "2.5x faster, 2x more expensive, same intelligence." ([API reference](https://docs.devin.ai/api-reference/v3/sessions/post-organizations-sessions))
- Release notes, 23 Sep 2026, "Capability Picker Names the Models": "Ultra reads 'Highest intelligence available with Fable 5.1 and GPT-6 Astra', and Normal lists Fable 5.1, Opus 5 and GPT-6 Astra." ([2026 release notes](https://docs.devin.ai/release-notes/2026)) That's from September, so check what your picker shows before recording.
- Release notes, 15 Dec 2026: in Slack and Teams, "`!astra` now selects GPT-6.3 Astra and `!swe` / `!swe2` now select SWE-2.1 Medium." ([2026 release notes](https://docs.devin.ai/release-notes/2026))
- Release notes, 23 Oct 2026: Settings > Preferences has a **Default agent** setting, and you can star a mode in the agent picker to make it your default. ([2026 release notes](https://docs.devin.ai/release-notes/2026))
- Devin CLI and Desktop have their own model picker (Adaptive, Fusion, opus, sonnet, swe, codex, gemini and others) ([CLI Models](https://docs.devin.ai/cli/models)). That's a different surface from the web app, and the workshop happens in the browser.

**Recommendation (my judgment, not a doc statement):**
- **Recommendation:** Fusion if it shows up in your picker. It's built for frontier-level results at lower cost, and credits are limited, so stretching them across the phases matters. If you want the strongest option and don't mind the cost, pick **Ultra**, which the docs call the most capable for the hardest tasks.
- **Fallback:** Normal, the default.
- **Skip for the lead:** Lite (meant for small tasks) and the research previews (docs say they "aren't optimized for everyday use").
- **One session:** the current plan uses a single Devin session and stacked PRs, with no child sessions, to keep credit use low.

**On camera:** open the agent selector, show what's there, say which one you picked and why, and note that options depend on the plan.

**What Jared used:** On 13 Dec 2026 Jared Palmer posted "Spent this afternoon rageprompting a Diablo-like game with Devin and GPT-6.3 Astra" ([post](https://x.com/jaredpalmer/status/2131972126441959773)). GPT-6.3 Astra isn't listed by name in the web app's agent table above, but the 15 Dec 2026 release notes say the Slack/Teams shortcut "`!astra` now selects GPT-6.3 Astra". Whether you can pick GPT-6.3 Astra directly in the web app picker is something to check on screen before recording. His SSX/Steep post says it was "built with Devin on our T4 GPU VMs" but doesn't name a model.

---

---

## 2b. Platform: Xbox / Windows on a T4 GPU VM

Verified from Devin's docs, plugin and posts on 19 Dec 2026:

- **XBOX Development plugin.** Release notes, 8 Dec 2026: "The official Xbox Development plugin is available in Customize > Plugins, with skills for setting up, building, testing, and troubleshooting Xbox and GDK projects." ([2026 release notes](https://docs.devin.ai/release-notes/2026)). Docs: "Search **Customize → Plugins** for the official **Xbox Development** plugin to install skills for setting up, building, testing, and troubleshooting Xbox and GDK projects." ([Plugins](https://docs.devin.ai/product-guides/plugins))
- **What Devin announced** ([Devin on X, 4 Dec 2026](https://x.com/DevinAI/status/2128894708755931510), quoting the plugin launch): "Devin sets up the XBOX CLI, Visual Studio and the GDK for you"; "Devin builds your game, launches it, tests controller input, and tells you exactly what passed."; "Use Devin's Windows computer with an NVIDIA T4 GPU to get console-level performance for live playtesting."; "Devin cuts share-ready trailers and clips of your game for X, TikTok and YouTube."
- **Plugin contents** ([CognitionAI/devin-marketplace, plugins/xbox-development](https://github.com/CognitionAI/devin-marketplace/tree/main/plugins/xbox-development)): skills `setup`, `build-and-test`, `sandbox`, `troubleshoot`, `demo-clips`. The README says: "If you're starting on Windows PC, you can use the public GDK while you explore the console path." and "Console builds require GDKX and a supported Windows development environment." The plugin notice: "GDK builds require a supported Windows environment and the toolchain for your target."
- **Controller caveat from the plugin's `troubleshoot` skill:** on one Windows Server 2022 VM, `GameInputCreate` returned `E_NOTIMPL` even though the runtime initialized; "keyboard input alone is not controller validation"; "A controller path only if a physical controller delivers input." It also warns a VM can list a T4 but render in software (WARP), so check the adapter the game actually uses.
- **T4 GPU** ([Devin GPU Support](https://docs.devin.ai/onboard-devin/environment/gpu-support)): "Each GPU session gets an NVIDIA T4 with 16 GB of GPU memory." "Dedicated GPUs are available on eligible paid plans for hosted Ubuntu and Windows sessions." To start: "In the new-session composer, open the machine picker and choose **Ubuntu** or **Windows**. In that machine's options, turn on **NVIDIA T4**." Or under Configuration → Machine → "Dedicated GPU → NVIDIA T4". "Attaching a GPU doesn't install the driver." Then run `nvidia-smi`, which "should list the NVIDIA T4".
- **Windows availability caveat** ([Windows Support](https://docs.devin.ai/onboard-devin/environment/windows-support)): "Windows support is currently available on a limited basis." Check that Windows shows up in your machine picker before recording. Computer Use is fully supported on Windows sessions.
- **Your controller** ([Devin Session Tools, Game controllers](https://docs.devin.ai/work-with-devin/devin-session-tools); release notes 10 Dec 2026): "In the **Computer** viewer, open **Game controllers** to turn individual connected controllers on or off for the session. The viewer forwards up to four controllers separately, with rumble feedback, and identifies Xbox, PlayStation, Nintendo, and other controllers in the menu."
- **Engines:** [Devin for Gaming](https://devin.ai/gaming) lists Unreal Engine, Unity, Godot and Blender, and says each session gets "A whole NVIDIA T4, not a slice shared with other users, so your game gets all 16 GB of its memory".

**Engine choice:** leave it to Phase 0. Devin compares **Unreal Engine 5** and **Unity HDRP** for snow graphics, snow physics, Xbox GDK, the T4, and running on your 16 GB MacBook, and recommends one. You approve it.


---

## 3. Pre-recording setup checklist

### Devin and the repo

- [ ] Signed in at [app.devin.ai](https://app.devin.ai), with enough credits for one session.
- [ ] GitHub connected: Settings → Connections → GitHub, with access to `Jorybraun/japow`.
- [ ] **Install the XBOX Development plugin:** Customize → Plugins → search "Xbox Development" → install.
- [ ] **Check Windows + T4:** in the new-session composer, open the machine picker, choose **Windows**, and turn on **NVIDIA T4**. If Windows isn't offered, your account may not have Windows access yet (docs say it's "available on a limited basis").
- [ ] Pick your agent in the selector (see section 2). The script says "I picked Astra." *[Check on screen that Astra is offered.]*
- [ ] Have the Phase 0 prompt ready to paste (Chapter 5 below).
- [ ] Have the repo files ready to show: `PROMPT.md` (snow-first section), `docs/snow-physics-research.md`, `docs/art-direction.md`.
- [ ] **Xbox controller** plugged in for when there is something to play (from the Snow Gym onward). In the session's Computer viewer, open **Game controllers** and make sure it's on.

### Recording: OBS Studio

OBS Studio (free) records the Mac screen, the iPhone camera and the microphone together in **one file**.

- [ ] Install OBS Studio on the Mac. Allow screen recording, camera and microphone access.
- [ ] iPhone as camera: Continuity Camera works **wirelessly** when the iPhone and Mac use the same Apple ID and both have Wi-Fi and Bluetooth on (iPhone: Settings → General → AirPlay & Continuity → Continuity Camera). A cable is optional.
- [ ] iPhone near the Mac in landscape, locked, back camera facing you.
- [ ] Sources → **+** → **macOS Screen Capture** → your display.
- [ ] **+** → **Video Capture Device** → the iPhone. Resize it into a corner.
- [ ] **+** → **Audio Input Capture** → the microphone you want (for example through the USB-C adapter). The camera choice does not select a microphone.
- [ ] Record 10 seconds and play it back: screen, face and voice all there.
- [ ] Close private tabs and notifications. Have `RECORDING-SCRIPT.md` open as the teleprompter.

---

## 4. Early snow lab (reference only)

[JAPOW 3D Snow Physics Lab](https://cursor.com/canvas/store-e11a4d0e-031e-4efc-a1e4-0bcf7980df93/77ea30de-2526-4173-ad63-fa2138297aa7) is an **early browser experiment** made on 19 Dec 2026. It has a 3D slope, snow presets (Champagne Cold-Smoke −15 °C, Hokkaido Blower −8 °C, Heavy Wet −1 °C), and sliders for temperature and humidity, plus snow depth, planing lift, sink damping, lateral drag, turn rebound and spray. It shows density and liquid water as separate readouts.

Use it, if at all, as a quick way to point at the **idea** that temperature and humidity change the snow. It is **not** the game and not a target look: Jory earlier said the first browser snow lab looked bad, with snow like smoke, and that he didn't think the browser would work. The real snow is built by Devin on the Windows T4 VM, starting with `SnowField`. The page is private to its owner, so it can't be linked for viewers.

---

## 5. Run-of-show: seven chapters

Each chapter has what to say, what to do on screen, and what the viewer sees. The spoken lines are in `RECORDING-SCRIPT.md` in teleprompter format.

### Chapter 1: Intro

- **Say:** "Hi, my name's Jory. Today we're going to build a game with Devin. I've never built a game before. So I want to see how easy it is to build a AAA-quality game with Devin."
- **Do:** Look at the camera.
- **Viewer sees:** You in the corner, with the Mac screen behind you.

### Chapter 2: The game

- **Say:** JAPOW is a backcountry skiing game set in Japan: EA Skate-style skiing with the big-mountain scope of *Steep*, filmed like a Poor Boyz / Matchstick ski movie with Warren Miller scale, in Japanese powder like Niseko and Asahidake. Calm, not a race. Serious skiing game, bold black and red anime style.
- **Do:** Open the Jorybraun/japow repo on GitHub.
- **Viewer sees:** The repo and its files.

### Chapter 3: Why I wanted to build it

- **Say:** Inspired by Jared Palmer building an SSX/Steep-inspired game with Devin. The biggest thing is the snow: champagne cold-smoke vs heavier, wetter snow, changed by temperature and humidity. "And I want the skier to be Devin, as a plushie." The plushie is the plush Devin otter from the approved key art, skiing on two skis.
- **Do:** Open `PROMPT.md` and scroll to the snow-first section. Then open `docs/snow-physics-research.md`. Optionally show the early snow lab from section 4 as the idea of weather-driven snow, not as the game.
- **Viewer sees:** The snow-first plan and the snow research.

### Chapter 4: The Devin setup

- **Say:** Setting up Devin with the Xbox Development plugin, on a Windows machine with an NVIDIA T4 GPU, with Astra, in one session because credits are limited.
- **Do:** Show the XBOX Development plugin. Start a new session on `Jorybraun/japow`. Choose Windows and turn on NVIDIA T4. Select Astra.
- **Viewer sees:** The Devin setup on screen.

### Chapter 5: Phase 0 prompt

- **Say:** Not building the whole game yet. First Devin only makes a plan, checks the GPU, recommends an engine, then stops and waits.
- **Do:** Paste the Phase 0 prompt and send it. Stop recording while Devin works.
- **Viewer sees:** The prompt going to Devin, and Devin starting work.

**Prompt (paste into the new session):**

```
Read PROMPT.md, docs/snow-physics-research.md, and docs/art-direction.md in Jorybraun/japow.

Do Phase 0 only. Confirm the Windows NVIDIA T4 with nvidia-smi. Compare Unreal Engine 5 and Unity HDRP for snow graphics, snow physics, Xbox GDK, the T4, and running on my 16 GB MacBook. Recommend one engine.

Write a short docs/plan.md for the Phase 1 Snow Gym: the SnowField, SkiSnowSolver, SnowRenderer, and SnowFX stacked PRs.

Do not install an engine, create the game, start child sessions, or build prototypes. Stop and wait for my approval.
```

**Checkpoint:**
- Devin ran `nvidia-smi` and reported the NVIDIA T4.
- Devin compared Unreal Engine 5 and Unity HDRP and recommended one, with reasons.
- `docs/plan.md` covers the four Phase 1 Snow Gym stacked PRs, snow first.
- Devin did not install an engine, create the game, start child sessions or build prototypes, and is waiting for approval.

### Chapter 6: Devin's first reply

- **Say:** "Here's what Devin came back with. It recommends... *[engine]*. I like... *[what you agree with]*. I'm not sure about... *[what you'd question]*. Before I approve it, I want to check the plan puts the snow first."
- **Do:** Scroll through Devin's engine recommendation and `docs/plan.md`. Approve only if you're happy with the recommendation and plan.
- **Viewer sees:** Devin's reply and the plan.

### Chapter 7: First stacked pull request, SnowField

- **Say:** Small steps called stacked pull requests, each one job. The first is `SnowField`: how deep the snow is, how dense it is, where the skis carve tracks, and wetness, which is separate from density. "Here's the first result." *[React honestly.]* "Next, the ski physics reads from this snow."
- **Do:** After approving the plan, ask Devin to start only `SnowField`, in the same session. Stop recording at the end of the first PR.
- **Viewer sees:** The first PR and whatever it shows, such as a debug view of the snow.

**Prompt (same session, after approving the plan):**

```
Approved. Start only the first stacked PR of the Phase 1 Snow Gym: SnowField.
Build it in the same session. Don't start SkiSnowSolver, SnowRenderer or SnowFX yet, and don't start child sessions.
Show me the SnowField debug heatmap (depth, density, liquid water, crust, deformation) and open the stacked PR. Then stop and wait for my feedback.
```

**Checkpoint:**
- The PR is `SnowField` only, and states its stack position and base branch.
- The debug heatmap shows depth, density, liquid water content, crust and deformation.
- Changing temperature and humidity changes the stored density, and liquid water stays a separate field.
- The PR has screenshots or a clip of the heatmap.
- Devin stopped and is waiting for your feedback.

---

## 6. Later recordings (follow-up)

Same pattern every time: one prompt, one stacked PR, Devin shows evidence, you play it and react, then approve.

1. **`SkiSnowSolver`:** ski physics reads `SnowField`. Force-vector overlays and live sliders.
2. **`SnowRenderer`:** 3D trenches and berms driven by `SnowField`, never 2D decal tracks.
3. **`SnowFX` + audio:** chunks, cold-smoke plumes and surface-reactive snow sound.
4. **Snow Gate:** side-by-side clip of the same carve in Champagne Cold-Smoke (−15 °C) and Heavy Wet (−1 °C), plus the heatmap for both. You approve before Phase 2.
5. **Phase 2:** one 60-second Hokkaido vertical slice with the black and red anime art direction, the plush Devin otter skier on two skis, and calm Japanese music.
6. **Phase 3:** the rest of the mountain, touring, tricks, cameras and polish.
