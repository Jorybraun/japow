# JAPOW: Recording Script (Teleprompter)

Read it line by line. **Bold words** are the anchors to land on.

- Lines in **bold** are what you say.
- *DO:* is what you do on screen.
- *VIEWER SEES:* is what the viewer should see.
- Anything in *[brackets]* is for you to fill in or react to live.

Platform: Windows PC / Xbox, built with Devin on a Windows VM with an NVIDIA T4 GPU and the XBOX Development plugin. One Devin session. Stacked pull requests.

Pairs with the workshop guide `WORKSHOP.md` (run-of-show, setup, copy-paste prompts) and the master prompt `PROMPT.md` (see its snow-first section).

---

## Recording setup: OBS Studio

OBS Studio (free) records the Mac screen, your iPhone camera and the microphone together in **one file**, so there is nothing to sync afterwards.

1. Install OBS Studio on the Mac and open it. Allow screen recording, camera and microphone access when macOS asks.
2. iPhone camera: Continuity Camera works **wirelessly** when the iPhone and Mac use the same Apple ID and both have Wi-Fi and Bluetooth on. On the iPhone, check Settings → General → AirPlay & Continuity → Continuity Camera is on. A cable is optional, only if the wireless connection drops or the iPhone doesn't show up.
3. Put the iPhone near the Mac in landscape, locked, with the back camera facing you.
4. **Sources** → **+** → **macOS Screen Capture** → select your display.
5. **+** → **Video Capture Device** → select the iPhone. Make it smaller and put it in a **corner** over the screen.
6. **+** → **Audio Input Capture** → select the microphone (for example the microphone connected through the USB-C adapter, or the iPhone microphone). Picking the iPhone as the camera does not pick its microphone, so choose the audio input separately.
7. Record 10 seconds and play it back. Check the screen, your face and your voice.
8. **Start Recording** for each take, **Stop Recording** while Devin is working. Files are saved in the Movies folder.

---

## Chapter 1: Intro

**Hi, my name's Jory.**

**Today we're going to build a game with Devin.**

**I've never built a game before.**

**So I want to see how easy it is to build a AAA-quality game with Devin.**

*DO:* Look at the camera.

*VIEWER SEES:* You in the corner, with the Mac screen behind you.

---

## Chapter 2: The game

**The game is called JAPOW.**

**It's a backcountry skiing game set in Japan.**

**Think EA Skate-style skiing, with the big-mountain scope of Steep.**

**And filmed like a real ski movie, like Poor Boyz or Matchstick, with the scale of Warren Miller.**

**I want Japanese powder, in places like Niseko and Asahidake.**

**I want it to feel calm, not like a race.**

**And I want it to be a serious skiing game, with a sick black and red anime style.**

*DO:* Open the Jorybraun/japow repo on GitHub.

*VIEWER SEES:* The repo and its files.

---

## Chapter 3: Why I wanted to build it

**I'm inspired by Jared Palmer, who is building a game inspired by SSX and Steep with Devin.**

**I thought, I want to do that too.**

**But with skiing, in Japan.**

**The biggest thing for me is the snow.**

**Snow isn't all the same.**

**Some powder is light and dry, like champagne.**

**Some is heavier and wetter.**

**Temperature and humidity change the snow.**

**I want the game to feel that difference.**

**And I want the skier to be Devin, as a plushie otter.**

*DO:* Open `PROMPT.md` and scroll to the snow-first section. Then open `docs/snow-physics-research.md`.

*VIEWER SEES:* The snow-first plan and the snow research.

---

## Chapter 4: The Devin setup

**First, I'm setting up Devin.**

**I'm using the Xbox Development plugin.**

**And I'm running it on a Windows machine with an NVIDIA T4 GPU.**

**I picked Astra.**

**Just one session, because my credits are limited.**

*DO:* Show the XBOX Development plugin. Start a new session on `Jorybraun/japow`. Choose Windows and turn on NVIDIA T4. Select Astra.

*VIEWER SEES:* The Devin setup on screen.

---

## Chapter 5: Phase 0 prompt

**I'm not asking Devin to build the whole game yet.**

**First, it only makes a plan.**

**It checks the GPU and recommends a game engine.**

**Then it stops and waits for me.**

*DO:* Paste the Phase 0 prompt and send it.

*VIEWER SEES:* The prompt going to Devin, and Devin starting work.

Phase 0 prompt:

```
Read PROMPT.md, docs/snow-physics-research.md, and docs/art-direction.md in Jorybraun/japow.

Do Phase 0 only. Confirm the Windows NVIDIA T4 with nvidia-smi. Compare Unreal Engine 5 and Unity HDRP for snow graphics, snow physics, Xbox GDK, the T4, and running on my 16 GB MacBook. Recommend one engine.

Write a short docs/plan.md for the Phase 1 Snow Gym: the SnowField, SkiSnowSolver, SnowRenderer, and SnowFX stacked PRs.

Do not install an engine, create the game, start child sessions, or build prototypes. Stop and wait for my approval.
```

*DO:* Stop the recording while Devin works.

---

## Chapter 6: Devin's first reply

**Here's what Devin came back with.**

**It recommends...** *[say the engine it recommends]*

**I like...** *[say what you agree with]*

**I'm not sure about...** *[say what you'd question or change]*

*DO:* Scroll through Devin's engine recommendation and `docs/plan.md`.

*VIEWER SEES:* Devin's reply and the plan.

**Before I approve it, I want to check the plan puts the snow first.**

*DO:* Approve only if you're happy with the recommendation and plan.

---

## Chapter 7: First stacked pull request, SnowField

**We're building this in small steps, called stacked pull requests.**

**Each one does one job.**

**The first one is the SnowField.**

**It stores how deep the snow is, how dense it is, and where the skis carve tracks.**

**It also tracks wetness, which is separate from density.**

*DO:* Ask Devin to start only the first stacked PR, `SnowField`, after you approve the plan.

Prompt to start it:

```
Approved. Start only the first stacked PR of the Phase 1 Snow Gym: SnowField.
Build it in the same session. Don't start SkiSnowSolver, SnowRenderer or SnowFX yet, and don't start child sessions.
Show me the SnowField debug heatmap (depth, density, liquid water, crust, deformation) and open the stacked PR. Then stop and wait for my feedback.
```

*VIEWER SEES:* The first PR and whatever it shows, such as a debug view of the snow.

**Here's the first result.**

*[React honestly to what it shows, including anything that looks wrong.]*

**Next, the ski physics reads from this snow.**

*DO:* Stop recording at the end of the first PR.
