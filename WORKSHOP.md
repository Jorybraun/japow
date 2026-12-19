# JAPOW Workshop: Building a Japan Backcountry Ski-Film Game with Devin

**Workshop guide and recording run-of-show**
Modeled on [devinworkshop.dev](https://www.devinworkshop.dev), mainly the labs [Build a 3D game with several Devins in parallel](https://www.devinworkshop.dev/labs/multi-devin-game), [Build a browser game and play-test it](https://www.devinworkshop.dev/labs/browser-game) and [Iterate on a live web app with Browser Preview](https://www.devinworkshop.dev/labs/browser-preview). The working method comes from @poteto's prompting workflow.

Master prompt: `PROMPT.md`

---

## 1. Workshop overview

**Title:** JAPOW: Building a Japan Powder Ski-Film Game with Devin, the @poteto Way

**Pitch:** I'm building JAPOW, a Windows PC / Xbox game that plays like EA Skate on skis, built with Devin on a Windows VM with an NVIDIA T4 GPU and the XBOX Development plugin, played with an Xbox controller, set in Japanese backcountry powder with the big-mountain scope of *Steep*. You skin up a mountain, pick a line, ski it, throw real tricks like double corks, and film it for a ski-film segment that feels like Poor Boyz or Matchstick Productions. It should look like old-school 8mm/16mm ski film: soft halation, grain, cold blue-white snow and fog, an orange ski shell against pale Hokkaido birch trees, and small Japanese mountain villages in the valley below. This workshop shows how I set that up with Devin: skills in the repo, a plan I approve before any code, five scrappy prototypes, an F5 tuning menu, parallel child sessions for work that splits cleanly, and proof in the form of gameplay recordings in the PR.

**Runtime:** About 45 to 60 minutes of recorded material. Devin's wait times can be cut in the edit. The devinworkshop 3D parallel-game lab is listed at ~15 min and the browser-game lab at ~8 min, so a full JAPOW phase will take longer than either.

**What viewers learn:**
- How to turn a game idea into a prompt Devin can build from, using real game-dev words
- How to give Devin a concrete look (analog ski film) and real reference frames instead of "make it AAA"
- How repo skills in `.agents/skills/` keep every Devin session (and every child session) following the same rules
- How to make Devin plan first and wait for "Approved"
- How @poteto's method works in practice: fun part first, 5 prototypes behind keys 1 to 5, F5 debug menu, every correction saved as a rule, headless bots, every bug turned into a test
- How to get Devin to "watch" real ski videos by slicing them into contact sheets
- How a trick database keeps trick detection, scoring and grabs grounded in real freeskiing
- How to split work across parallel child Devin sessions, and when not to
- How to set up Devin for Xbox/Windows on a T4 GPU VM, play the build yourself with an Xbox controller in the Computer viewer, and read the gameplay recording in the PR

**Story (say it in your own words):**
- Inspired by Jared Palmer (VP of Engineering at Cognition). On 16 Dec 2026 he posted: "Working on a spiritual successor to SSX/Steep in between meetings over the past few days. Will try launch it over the holiday break (built with Devin on our T4 GPU VMs ofc)." ([post](https://x.com/jaredpalmer/status/2133328836557205553)). On 13 Dec 2026: "Spent this afternoon rageprompting a Diablo-like game with Devin and GPT-6.3 Astra" ([post](https://x.com/jaredpalmer/status/2131972126441959773)). *[Add your own line on what hit you about it.]*
- Then the @poteto / xQc prompting lessons: fun part first, prototypes, debug menu, corrections saved as rules.
- Now the JAPOW prompt, and tomorrow the build.

---

## What @poteto taught xQc (and how we use every piece in JAPOW)

This whole workshop is built directly on the prompting playbook [@poteto](https://x.com/poteto) gave xQc across three places:
- Her direct prompt post: [rageprompt like a super overlord](https://x.com/poteto/status/2131783153215766591) (sent to xQc with ["try these n have fun!"](https://x.com/poteto/status/2131783551976636550))
- Her [10-minute coaching stream with xQc and Thariq](https://x.com/alexmichael/status/2132289701050532012)
- Her [pstack skills repo](https://github.com/cursor/plugins/tree/main/pstack/skills) (`/reframe`, `/sharpen`, `/swarm`, `/arena`, `/show-me-your-work`) and her ["learn more words"](https://x.com/poteto/status/2132279889122476512) / ["embrace the slop"](https://x.com/poteto/status/2132991639727849748) posts (plus the [game-dev vocabulary list](https://x.com/ziwenxu_/status/2132028116604178724) xQc read out in [the clip she quoted](https://x.com/poteto/status/2133112995723292804))

| What @poteto taught xQc | Exact instruction / skill | Where we run it in JAPOW |
|---|---|---|
| **Learn the real words** (`/reframe`) | Don't say "make it look good." Learn the domain vocabulary (subsurface scattering, volumetric fog, halation, coyote time, momentum preservation, full-body IK) so the agent doesn't guess generic defaults. | Master prompt's "Words to use" + `data/tricks-db.json` (real freeski grab & rotation anatomy). |
| **Fun part first, graphics later** | Nail the core feel on ugly placeholder geometry before touching lighting, shaders, or polish. Always ask: is it fun? | **Step 2 (Phase 1):** Placeholder slope, natural booter, and pillow drop only until ski feel and tricks rip. |
| **5 scrappy prototypes** ("embrace the slop" / `/arena`) | List the 10 most common ways people design a mechanic, ignore all 10, build 5 radically different throwaway prototypes behind keys 1–5, pick the winner, delete the losers. | **Step 2 (Phase 1):** 5 distinct ski-feel & Xbox controller prototypes behind a 1–5 switcher. |
| **F5 live debug menu** | Never wait for a rebuild to tune feel. Put every physics/camera/snow variable on live sliders on F5 with a "copy values" button to paste your chosen numbers back as defaults. | **Step 3:** Live tuning sliders on F5 while playing on the Xbox controller in Devin's Computer viewer. |
| **Reference images + talk freely, translate to game-dev** (`/reframe` + `/sharpen`) | Show real reference frames and clips, describe the vibe in plain English, and make the agent translate it into concrete technical specs and match the references. | **Step 1:** Hokkaido birch face-shot frame, *Abstract* village kicker frame (7:24), sunrise 8mm/16mm film burn, plus `yt-dlp` + `ffmpeg` contact sheets. |
| **Save every correction as a rule** | Whenever you fix the agent, force it to write a one-sentence permanent rule into `BIBLE.md` or a repo skill so you never repeat yourself. | **Step 3 & ongoing:** `.agents/skills/` + `BIBLE.md` "Rules from my corrections". |
| **Headless bots break the map + patch boring exploits** | Have bots stress-test random lines to find clipping/crashes, save every crash as a replay seed until all pass, and hunt for cheap degenerate scoring loops (like farming flat runs). | **Step 4 (Phase 2) & Phase 7:** Headless ski/touring bots + anti-spam trick decay. |
| **Every bug becomes a permanent test** | Never just patch a bug — lock it behind a regression or property test so it can't come back. | Every phase gate before merging into `integrate/game`. |
| **Don't swarm everything** (`/swarm`) | Only parallelize work that splits cleanly into independent modules; swarming one feature or bug slows everything down. | **Step 4 (Phase 2):** Parallel child Devins only on cleanly split `system/*` branches (`snow`, `touring`, `terrain`, `look`). |
| **Never say "it works" without booting it** (`/show-me-your-work`) | Boot the real build, play it with real input, record gameplay proof, and log every decision + evidence in `decisions.tsv`. | **Step 5:** Controller play-test recording on the T4 GPU VM attached to the PR + `decisions.tsv`. |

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
- Release notes, 23 Sep 2026, "Capability Picker Names the Models": "Ultra reads 'Highest intelligence available with Fable 5.1 and GPT-6 Astra', and Normal lists Fable 5.1, Opus 5 and GPT-6 Astra." ([2026 release notes](https://docs.devin.ai/release-notes/2026)) That's from September, so check what your picker shows tomorrow.
- Release notes, 15 Dec 2026: in Slack and Teams, "`!astra` now selects GPT-6.3 Astra and `!swe` / `!swe2` now select SWE-2.1 Medium." ([2026 release notes](https://docs.devin.ai/release-notes/2026))
- Release notes, 23 Oct 2026: Settings > Preferences has a **Default agent** setting, and you can star a mode in the agent picker to make it your default. ([2026 release notes](https://docs.devin.ai/release-notes/2026))
- **Child sessions:** I found no doc that says which agent or model child (managed) sessions use, or that you can pick one per child. The docs only say the coordinator can launch child sessions "with specific prompts, skills, tags, and ACU limits" ([Advanced Capabilities](https://docs.devin.ai/work-with-devin/advanced-capabilities)). Don't claim on camera that children run a particular model.
- Devin CLI and Desktop have their own model picker (Adaptive, Fusion, opus, sonnet, swe, codex, gemini and others) ([CLI Models](https://docs.devin.ai/cli/models)). That's a different surface from the web app, and the workshop happens in the browser.

**Recommendation (my judgment, not a doc statement):**
- **Lead session: Fusion** if it shows up in your picker. It's built for frontier-level results at lower cost, and your credits just reset, so stretching them across phases and children matters. If you want the strongest option and don't mind the cost, pick **Ultra**, which the docs call the most capable for the hardest tasks.
- **Fallback:** Normal, the default.
- **Skip for the lead:** Lite (meant for small tasks) and the research previews (docs say they "aren't optimized for everyday use").
- **Children:** let Devin start them. If you want to approve each batch first, turn off **Auto-approve child sessions** in Settings > Preferences ([Advanced Capabilities](https://docs.devin.ai/work-with-devin/advanced-capabilities)).

**On camera:** open the agent selector, show what's there, say which one you picked and why, and note that options depend on the plan.

**What Jared used:** On 13 Dec 2026 Jared Palmer posted "Spent this afternoon rageprompting a Diablo-like game with Devin and GPT-6.3 Astra" ([post](https://x.com/jaredpalmer/status/2131972126441959773)). GPT-6.3 Astra isn't listed by name in the web app's agent table above, but the 15 Dec 2026 release notes say the Slack/Teams shortcut "`!astra` now selects GPT-6.3 Astra". Whether you can pick GPT-6.3 Astra directly in the web app picker is something to check on screen tomorrow. His SSX/Steep post says it was "built with Devin on our T4 GPU VMs" but doesn't name a model.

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

**Engine choice:** leave it to Phase 0. Devin compares Unity, Unreal, Godot and native DirectX and recommends the one that works best with the GDK on the Windows T4 VM and can do the film look at 60 FPS. You approve it.

**Parallel children and GPUs:** the docs don't say whether child sessions get a T4 or a Windows machine. If a child's work needs the GPU, have the lead check, or run GPU-heavy play-testing in the lead session.

---

## 3. Pre-recording setup checklist

Do this before you hit Record. It follows the [devinworkshop Setup page](https://www.devinworkshop.dev/setup): "Everything happens in Devin and on GitHub in your browser, so you don't need to clone or install anything on your computer."

- [ ] Signed in at [app.devin.ai](https://app.devin.ai), with credits reset.
- [ ] GitHub connected: Settings → Connections → GitHub.
- [ ] **Create an empty GitHub repo** called `japow` (add a README so `main` exists). The devinworkshop game starters "only have Devin skills... Devin writes everything else", so an empty repo plus skills follows the same pattern.
- [ ] Give Devin access to `japow`.
- [ ] **Optional but good on camera:** commit starter files to `main`:
  - `.agents/skills/design/SKILL.md`: JAPOW analog film art direction (see Appendix A)
  - `.agents/skills/play-test-game/SKILL.md`: how to run and play-test JAPOW and what to record (see Appendix B)
  - `data/tricks-db.json`: the trick database, from the tricks database (`ski-tricks-database.json`) once it's finished
  - `references/frames/`: your two reference frames (see below)
  If you'd rather not commit anything first, attach the files to the Devin session or upload them in Step 1.
- [ ] **Install the XBOX Development plugin:** Customize → Plugins → search "Xbox Development" → install.
- [ ] **Check Windows + T4:** in the new-session composer, open the machine picker, choose **Windows**, and turn on **NVIDIA T4**. If Windows isn't offered, your account may not have Windows access yet (docs say it's "available on a limited basis").
- [ ] **Xbox controller** plugged into the computer you record from. In the session's Computer viewer, open **Game controllers** and make sure it's on.
- [ ] Have the master prompt ready to paste: `PROMPT.md`.
- [ ] Have the two reference frames ready to show on camera and give to Devin:
  - Whiteout Hokkaido birch glade, chest-deep powder face-shot: skier in an orange shell buried in blower spray, pale birch trees fading into mist.
  - Backcountry snow lip / kicker launching over a snow-covered Japanese mountain village (wooden houses, utility poles, cedar forest, overcast valley), from Red Bull's *Abstract* at 7:24, crossed-ski grab.
- [ ] Open the two reference videos in tabs:
  - [Powder Skiing in Hokkaido - Japan's North Island](https://www.youtube.com/watch?v=WuBJhS5vjmY) (Joe Dickson)
  - [Abstract: A Freeski Exhibition | (Full Movie) 4K](https://www.youtube.com/watch?v=xi9katdH2ZM) (Red Bull Snow). Scrub to 7:24 for the village kicker shot.
- [ ] Open the devinworkshop 3D parallel-game lab in a tab to show where the parallel setup comes from.
- [ ] Pick your agent in the selector (see section 2).
- [ ] Recording: screen plus camera or voice. Close private tabs and notifications.
- [ ] Optional: keep a finished reference session from devinworkshop open in case a run is slow. The presenter page suggests this for long labs.

---

## 4. Workshop steps

Each step has on-camera talking points, the exact prompt or action, what to show on screen, and a verification checkpoint.

Branch and PR flow borrowed from the 3D lab: the lead works on `integrate/game`, each child works on its own branch made from `integrate/game`, children push but "do not open pull requests", and the lead opens **one pull request from `integrate/game` to `main`**.

---

### Step 0: Intro. What I'm building and why (about 4 min)

**On camera:**
- "I'm building JAPOW. It's EA Skate, but on skis, in Japan powder. You pick a mountain, skin up or drop in, ski a line, film it, and cut it into a ski-film segment."
- "The feel I want is a real ski movie. Poor Boyz, Matchstick, that raw crew energy. Not a resort game."
- "The look is old ski film. 8mm, 16mm. Soft glow around the bright snow, grain, a little gate weave, cold blue-white fog. And one orange jacket that pops against the birch trees." Show the birch face-shot frame.
- "This shot is the signature: you launch off a kicker and there's a whole Japanese village down in the valley." Show the *Abstract* 7:24 frame.
- "I got into this after seeing Jared Palmer post that he's building a spiritual successor to SSX and Steep with Devin on the T4 GPU VMs. Then I went through how @poteto told xQc to prompt: fun part first, five rough prototypes, a debug menu, save every correction."
- "I'm not a game developer. I know what it should feel like, so the prompt is written that way."
- "And we're doing it the Xbox way. Devin on a Windows machine with a T4 GPU, Xbox plugin, controller in my hands."
- "Today I'm setting it up with Devin and getting to the first playable ski feel."

**Action:** Show the master prompt on screen and scroll through it. Point at the vision, the look, the How we work rules, and the phases.

**Show on screen:** The two reference frames, the prompt file, then the Hokkaido video playing for a few seconds.

**Checkpoint:** You've said what the game is, what it looks like, where the idea came from, and what the method is.

---

### Step 1: Repo, skills, bible, references and trick data (about 8 min)

Borrowed from: the devinworkshop starters that ship only skills in `.agents/skills/`, the "Write a repo skill from a failed run" lab, and "Ask Devin for a plan, then approve it".

**On camera:**
- "The devinworkshop game labs start from a repo that only has skills. A skill is a short note on how the game should look and how to test it. Every session reads it, and so do the child sessions later."
- "So the design skill carries the film look: halation, grain, gate weave, vignette, the orange shell, the villages, the sunrise film-burn title card."
- "Devin can't stream YouTube, so it downloads the clips and slices them into frames. Then it can actually look at the snow, the turns and the tricks."
- "I'm also giving it a trick database, so it doesn't guess what a double cork or a Japan grab is."
- "And I'm making it plan first and wait. I want to see the plan before it writes game code."

**Prompt (paste into a new session on `@japow`; attach the two reference frames and `ski-tricks-database.json` if they aren't in the repo):**

```
We're starting JAPOW, a Windows PC / Xbox game, in @japow. This session runs on a Windows machine with the NVIDIA T4 GPU. Read the full brief below before doing anything.

Phase 0 only. Plan first.

1. If the repo has no skills yet, create two repo skills in .agents/skills/:
   - design/SKILL.md: the JAPOW art direction. Old-school 8mm/16mm analog ski film: soft halation, subtle organic film grain, slight gate weave and vignette, low-contrast cold blue-white overcast snow and fog, a bright burnt-orange/yellow ski shell popping against ghostly pale Hokkaido birch trees. Small Japanese mountain villages in the valley below the backcountry bowls and hits. Title screen and segment cuts: a sunrise 8mm/16mm film burn flaring warm crimson-orange across white Hokkaido snow, resolving into a minimalist rising sun / Japan flag motif. Plus the "check before you open the pull request" screenshot rules.
   - play-test-game/SKILL.md: how to build, launch, and play-test JAPOW on the Windows VM with Xbox controller input (keyboard fallback), a debug state hook for checking state, a ?speed=0.25 option that slows the game for play-testing, and what a recording must show for each phase.
2. Create BIBLE.md (vision, references, core loop, art direction, controls, tuning defaults, "what's fun" list, decisions log, "rules from my corrections") and decisions.tsv.
3. Platform setup, using the XBOX Development plugin's skills:
   - Run nvidia-smi and confirm the NVIDIA T4 is present and has the driver. Install the driver if needed.
   - Use the plugin's setup skill to check or install the Xbox CLI, Visual Studio and the public GDK for a Windows PC target. Report versions.
   - Compare Unity, Unreal, Godot and native DirectX for this game: GDK support, T4 performance, analog film post-processing, snow rendering, controller input, and how well you can build and test it here. Recommend one, with reasons. Don't create the project until I approve the engine.
   - Once approved, create the project and a test setup for game logic.
4. Trick data: put the attached trick database at data/tricks-db.json (if it isn't committed already). Read it and summarize in BIBLE.md how the trick detector, scoring and IK grab targets will use it. If it's missing, tell me and don't invent one.
5. References: save the two attached reference frames in references/frames/ and describe what each shows:
   - Whiteout Hokkaido birch glade, chest-deep powder face-shot, orange shell buried in blower spray, pale birch fading into mist.
   - Backcountry snow lip / kicker over a snow-covered Japanese mountain village (wooden houses, utility poles, cedar forest, overcast valley), from Abstract at 7:24, crossed-ski grab.
   Add scripts/slice-reference.sh using yt-dlp and ffmpeg to download a YouTube clip and slice a 2 to 4 second moment into a 6 to 8 fps contact sheet. Pull the two starter reference videos and make contact sheets:
   - https://www.youtube.com/watch?v=WuBJhS5vjmY (Powder Skiing in Hokkaido - Japan's North Island, Joe Dickson): snow texture, birch trees, lighting, blower spray, turn cadence, camera framing.
   - https://www.youtube.com/watch?v=xi9katdH2ZM (Abstract: A Freeski Exhibition | (Full Movie) 4K, Red Bull Snow): tricks, pillow lines, line choice, ski-film camera work. Include the shot at 7:24.
   Look at the frames and contact sheets and write what you see into BIBLE.md, with the graphics and game-feel terms for each thing, including the film-look terms (halation, grain, gate weave, vignette, film burn).
6. Write docs/plan.md for Phase 1 (ski feel and trick prototype): the module layout, the files each part owns, and how the 5 prototypes and the 1 to 5 switcher will work.
7. Push everything to a new branch, integrate/game. Do not open a pull request yet.
8. Post the plan and your notes on the reference frames in this chat, then stop and wait. Don't start Phase 1 until I reply "Approved".

--- FULL BRIEF ---
[paste the whole master prompt from japow-ski-game-devin-prompt.md here]
```

**Show on screen:** `nvidia-smi` listing the T4, the Xbox tooling checks, the engine recommendation, then Devin creating `.agents/skills/`, `BIBLE.md`, `data/tricks-db.json`, and the contact sheets. Open the design skill and a contact sheet and talk about what they show.

**Verification checkpoint:**
- `.agents/skills/design/SKILL.md` (with the analog film look, villages and film-burn title) and `.agents/skills/play-test-game/SKILL.md` exist on `integrate/game`.
- `BIBLE.md`, `decisions.tsv`, `docs/plan.md`, `data/tricks-db.json`, the two frames in `references/frames/` and contact sheets in `references/` exist.
- `nvidia-smi` output shows the NVIDIA T4, and Devin reported the Xbox CLI, Visual Studio and GDK versions.
- Devin recommended an engine with reasons. Approve it together with the plan.
- Devin stopped and is waiting for "Approved".
- Read the plan on camera. Ask for changes if needed, then reply **Approved**.

---

### Step 2: Five scrappy ski-feel prototypes, fun part first (about 10 min)

Borrowed from: @poteto's 5 prototypes and F5 debug menu, plus the browser-game lab's rule that game rules and tests come before drawing.

**On camera:**
- "Here's the @poteto rule I care about most: fun part first, graphics later. If skiing powder doesn't feel good with placeholder art, the film look won't save it."
- "When the feel isn't settled, she has the agent build five rough versions that are deliberately different, behind keys 1 to 5. I play them and pick."
- "And the F5 debug menu. Sliders for gravity, powder drag, float, turn speed, so I can tune it while I play instead of describing it in words."
- "The tricks come from the database, not from Devin guessing."
- "I'm not splitting this across child Devins. Five prototypes that share one switcher and one test slope is one job."

**Prompt (same session, after Approved):**

```
Approved for Phase 1. Build the ski feel and trick prototype.

- One test slope with placeholder art, a natural booter and a pillow drop. Placeholder art is fine, but the skier wears the burnt-orange shell so the silhouette reads.
- Keep the game rules and physics in modules with no rendering code, and write unit tests for them first (fixed timestep, the skier stays on the snow, speed comes from the slope).
- Tricks: load data/tricks-db.json. Use its rotations and grabs for trick names, axis, grab targets for IK, and scoring values. Don't invent trick definitions that contradict it.
- Before building, list the 10 most common ways ski or snowboard games handle movement and tricks. Then build 5 rough, deliberately different ski-feel and trick-control prototypes behind a switcher (keys 1 to 5 on keyboard, D-pad or bumpers on controller), different from those defaults and from each other. Cover powder turns, pop timing, cork and double-cork axis control, and grabs.
- Design the controls for an Xbox controller, EA Skate style: left stick carving/weight/touring, right stick pop/cork/off-axis set and butter, LT/RT grabs and edge pressure. Let the 5 prototypes try different mappings.
- Add the F5 debug menu: live sliders for gravity, edge grip, powder drag, float, turn speed, pop force, spin/cork rotational inertia, spray amount, camera distance and lag, snow depth. Add "copy values" and "reset" buttons. Keep it out of the player build.
- Expose window.__game for play-testing, as the play-test-game skill says.
- npm test and npm run build must pass.

Launch the build on the Windows VM and tell me when it is ready in the Computer viewer, so I can play all 5 myself with my Xbox controller in this session. Record a short clip of each prototype. Then send me the comparison table: name, what's different, what to try, what to feel for. Also compare the in-game skier side by side with the reference frames and contact sheets for the pop, the grab (including the crossed-ski grab at 7:24) and the landing.

Stop there and wait for me to pick a prototype.
```

**Show on screen:** The Computer viewer with the game running, your controller in the Game controllers menu, and you playing prototypes 1 to 5. Open the debug menu and move a slider live. Optionally show `nvidia-smi` listing the T4.

**Verification checkpoint:**
- Five prototypes switch with the switcher (keys 1 to 5, or D-pad/bumpers).
- Trick names and grabs match `data/tricks-db.json`.
- F5 opens the debug menu, sliders change the feel live, and "copy values" works.
- There's a clip for each prototype and a comparison table.
- `npm test` and `npm run build` pass.
- You pick a prototype on camera and say why.

---

### Step 3: Pick, tune, and save corrections (about 6 min)

Borrowed from: the devinworkshop Browser Preview lab's idea of playing it yourself and giving feedback in chat (here in the Computer viewer), and @poteto's "save every correction".

**On camera:**
- "I picked number [X]. Here's what felt right: [say it in your words]."
- "The Computer viewer lets me play it with my controller right inside the session and tell Devin what to change."
- "Every time I correct it, it saves that as a rule, so I don't have to say it twice."

**Prompt:**

```
I pick prototype [NUMBER]. Keep it and remove the other four from the switcher, but ask me before deleting their code.

Copy these tuned values from the F5 menu as the new defaults:
[PASTE VALUES FROM "COPY VALUES"]

My corrections from playing:
- [CORRECTION 1, in your words]
- [CORRECTION 2]

Fix each one, and save each correction as a one-sentence rule under "rules from my corrections" in BIBLE.md. Log the pick and the tuning in decisions.tsv with the evidence. Send an updated build and record a short clip of the chosen prototype after the changes.
```

**Show on screen:** You playing in the Computer viewer, the values you copied, and the rules section of `BIBLE.md` after the fix.

**Verification checkpoint:**
- Only the chosen prototype remains in play.
- Your corrections show up as rules in `BIBLE.md`.
- The clip shows the updated feel.

---

### Step 4: Powder, terrain, villages and touring mode with parallel child Devins (about 10 min)

Borrowed from: the 3D parallel-game lab, steps 1 to 4 of its prompt.

**On camera:**
- "Next is powder, tracks, and touring mode. Skins on, walk up, and a turbo so you're not waiting around."
- "This is where the parallel lab comes in. One Devin sets up the project, splits it into systems, and starts a child Devin for each on its own branch. Then it merges them."
- "@poteto's warning applies too: only parallelize work that splits cleanly. So the children get separate systems with separate files."
- "I'm also asking for a first look pass here: the film grain and the orange shell, and a village down in the valley. Just enough to see the look, not the full polish."
- "Watch the sidebar. The child sessions show up under this one."

**Prompt:**

```
Phase 2: powder, terrain, and touring mode, using several Devins in parallel where the work splits cleanly.

1. On integrate/game, update docs/plan.md to split Phase 2 into independent systems with clear file ownership, for example:
   - snow: powder depth and float, persistent ski tracks, face-shots
   - touring: climbing skins, free-heel skinning, bootpacking, skin tracks, transition to ski mode, turbo / time-lapse fast-forward
   - terrain: one generated Japan-style mountain with birch trees, pillows, and a small Japanese mountain village in the valley below (wooden houses, utility poles, cedar forest), like the Abstract 7:24 frame
   - look: a first analog film pass following the design skill (soft halation, subtle grain, slight gate weave and vignette, cold blue-white overcast snow and fog, burnt-orange shell), with F5 sliders for grain, halation and vignette strength
   - bots: headless bots that ski and tour random lines
   If two systems would need to edit the same files, keep them together instead of splitting them.
2. Start one child Devin session per system at the same time. Tell each child its part of docs/plan.md, the files it owns, the design and play-test-game skills, and its branch (for example system/snow, system/touring, system/terrain, system/look, system/bots), made from integrate/game. Each child writes its system with Vitest tests where it has logic, only edits its own files, follows BIBLE.md and its rules, and pushes its branch. Children do not open pull requests.
3. Wait for all children to finish. Do not write their code yourself.
4. Merge the child branches into integrate/game and wire the systems into the game loop, until npm test and npm run build pass.
5. Run the headless bots on random ski and touring lines. Save every failure (clipping through terrain, getting stuck, falling through the snow, crashing) as a replay seed, fix it, and turn each fix into a permanent test. Repeat until the bots pass.
6. Launch the build and tell me when it is ready in the Computer viewer. Then play-test with the play-test-game skill and the Xbox plugin's build-and-test skill, including controller input, and record it from the desktop. The recording must show powder turns with spray, a face-shot in the birch glade, tracks staying in the snow, strapping on skins, skinning up with a skin track, the turbo fast-forward, the transition back to skiing, and a view down to the village.
7. Take screenshots side by side with the two reference frames and say what matches and what doesn't yet.
8. Report: each child session with its branch, test results, bot results, and what the recording shows. Stop and wait for my feedback.
```

**Show on screen:** The child sessions in the sidebar (the lab calls it the Agents tab in an earlier run). Click into one. Then the merge, then the Computer viewer with skins, turbo, the film look and the village.

**Verification checkpoint:**
- `docs/plan.md` lists the systems and the files each owns.
- Child sessions ran on their own `system/*` branches and didn't open PRs.
- Everything is merged into `integrate/game`, and `npm test` and `npm run build` pass.
- Bot failures are saved as replay seeds, and fixes have tests.
- The recording shows skins, skin track, turbo and transition.
- Screenshots show the analog film look, the orange shell against birch, and a village in the valley, compared with your reference frames.

---

### Step 5: Play-test recording and the pull request (about 6 min)

Borrowed from: the browser-game lab ("record yourself playing one real round in the browser ... and add the recording to the pull request") and the 3D lab's step 6.

**On camera:**
- "In the workshop labs, Devin doesn't get to say it's done. It plays the game itself and puts a recording of real gameplay in the PR. Same here, with the controller."
- "That's the proof I want. Not 'it works', a video."

**Prompt:**

```
Play-test JAPOW with Xbox controller input, following the play-test-game skill and the Xbox plugin's build-and-test skill. Say whether a real controller or a virtual/keyboard fallback was used, and log the GPU adapter the game rendered on. Do not change the game state from code. Then open one pull request from integrate/game to main. Record real gameplay and add the recording to the pull request.

The recording must show: skiing the chosen prototype on the test slope, a pop off the booter, a cork or double cork with a grab, a landing, powder spray and tracks, touring with skins, the turbo fast-forward, and the analog film look with the village in the valley.

In the PR description, list each child session with its branch, show the npm test and npm run build results, the bot results, and describe what the recording shows. Add screenshots of the states listed in the design skill, next to the reference frames.
```

**Show on screen:** The PR on GitHub, the recording playing, the child-session list, test results.

**Verification checkpoint:**
- One PR from `integrate/game` to `main`.
- The PR has a real gameplay recording and the screenshots.
- The PR lists the child sessions and their branches.

---

### Step 6: Wrap. What's next and the story (about 3 min)

**On camera:**
- "So far: skills, bible, references turned into frames, trick data, five prototypes, I picked one, F5 tuning, and powder, touring and a first film-look pass built in parallel."
- "Next phases: the five mountains and scouting, filming and the segment editor with the sunrise film-burn title card and rising sun motif, avalanches and sluff, then the full look and sound pass against the references."
- "I'll write this up as a blog post: the inspiration, the prompting method, and what Devin actually built."
- Ask viewers for trick clips or timestamps if you want that.

**Action:** Show `BIBLE.md`, `decisions.tsv`, and the PR side by side.

**Checkpoint:** You've named what's done, what's next, and where the blog post fits.

---

## 5. Later phases (for follow-up recordings)

Use the same pattern for each phase in the master prompt: plan, approve, build, play the build in the Computer viewer, play-test recording, PR, stop for feedback.
- **Phase 3, mountains and scouting:** the five areas (Niseko / Mt. Yotei, Asahidake, Rishiri Island, Tokachidake / Furano, Hakuba and the Northern Alps) split cleanly, so one child per mountain area fits the parallel pattern. Each area gets its own valley village.
- **Phase 4, filming and the segment:** camera setups, replay/filmer mode, segment editor, scoring from `data/tricks-db.json`, and the sunrise film-burn transitions and title card.
- **Phase 5, hazards:** sluff, slab releases in the 30° to 45° zone, terrain traps, bad landings.
- **Phase 6, look and sound:** full analog film pass matched to the approved references, profile, hold frame rate.
- **Phase 7, polish:** bots try boring scoring loops (easy flat runs, spamming one trick) and scoring gets fixed.

---

## Appendix A: starter design skill (optional, commit before recording)

```markdown
---
name: design
description: Visual design and game feel for JAPOW. Every child session and the integration step should follow it.
---

## Direction: old-school 8mm/16mm Japan ski film

JAPOW should look like a frame from an old analog ski film shot in Japan by a crew like Poor Boyz or Matchstick, not a polished resort game or sterile digital 4K. Use the engine chosen in Phase 0.

- Film: soft halation around bright snow and sky, subtle organic film grain, slight gate weave, soft vignette.
- Color: low-contrast, cold blue-white overcast snow and fog. The skier's bright burnt-orange/yellow shell is the one warm pop.
- Trees: ghostly pale Hokkaido birch glades and snow-loaded trees, fading into mist. Instanced.
- Villages: small Japanese mountain villages in the valley below the backcountry bowls and hits: wooden houses, utility poles, cedar forest, overcast valley.
- Snow: cold, dry blower powder. Visible spray on turns, face-shots that cover the lens, tracks that stay carved into the surface.
- Light and weather: flat light, storm days with low visibility, bluebird days, alpenglow. Follow references/frames/ and references/.
- Cameras: handheld-feeling follow cam, telephoto long lens, POV.
- Title and transitions: a sunrise 8mm/16mm film burn flaring warm crimson-orange across white Hokkaido snow, resolving into a minimalist rising sun / Japan flag motif, for the title screen and ski-film segment cuts.
- HUD: minimal and quiet, so the mountain reads. Monospace numbers if any.
- Placeholder art is fine in Phase 1. Fun comes first, but keep the orange shell and the film grade.

## Check before you open the pull request

1. Take screenshots of: the title card, the test slope, a powder turn with spray, a birch-glade face-shot, a trick in the air, a landing, touring with skins, turbo on, a view down to the village.
2. Look at each one at full size. Fix anything misaligned, clipped, low contrast or unfinished, and anything that looks digital instead of like film.
3. Put the final screenshots in the pull request description, next to the reference frames.
```

## Appendix B: starter play-test skill (optional, commit before recording)

```markdown
---
name: play-test-game
description: Build, launch and play-test JAPOW on the Windows T4 VM with an Xbox controller. Use before opening a PR that changes the game, and when recording a video of it.
---

## Setup

1. npm install
2. npm test and npm run build must both pass first.
3. Build with the engine's build command (or the GDK Windows target), launch it on the Windows desktop, and confirm it renders on the NVIDIA T4, not a software adapter.

## What the game needs for play-testing

- window.__game holds the current state (skier position, speed, mode: ski or touring, trick in progress and its id from data/tricks-db.json, snow depth).
- A ?speed=0.25 (or equivalent debug flag) slows the whole game for play-testing when inputs arrive slowly. Say in an annotation that it is slowed down.

## Play-test

Play with controller input (keyboard fallback). Say which was used. Do not change the game state from code.

Show, in order, whatever exists in the current phase: skiing and turning, a pop and a trick with a grab, a landing, powder spray and tracks, a face-shot, skins on and skinning up, turbo fast-forward, transition to skiing, the village in the valley.

## Recording

Record the Windows desktop while doing the steps above. Point out each step with a short annotation. If the window is blank, check the game logs for errors before recording.
```

