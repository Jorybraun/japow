# JAPOW

**JAPOW** is a Japan backcountry ski-film game: EA Skate's expressive, physics-driven, stick-based feel on skis, set in Japanese powder with the big-mountain scope of *Steep*, made to feel like a real ski film from Poor Boyz Productions or Matchstick Productions.

The look is old-school 8mm/16mm analog ski film: soft halation, grain, slight gate weave, vignette, cold blue-white overcast snow and fog, an orange ski shell against pale Hokkaido birch trees, and small Japanese mountain villages in the valley. It opens on a sunrise 8mm/16mm film burn that settles into a rising sun / Japan flag motif.

It is being built with **Devin**, on a **Windows VM with an NVIDIA T4 GPU**, using Devin's **XBOX Development** plugin (Xbox CLI, Visual Studio, public GDK for Windows PC), and played with an **Xbox controller**. The working method follows @poteto's prompting workflow and the [devinworkshop.dev](https://www.devinworkshop.dev) game labs. This repo is the open starter for a recorded workshop, so you can follow along.

## Play Three Crowns on Windows

From the extracted Windows build, open Japow.exe. Press Enter, A / Cross or click at the prompt. Start straight and tuck with Left Ctrl or both triggers. Stay tucked through the first landing to touch the middle crown. On fresh snow, try releasing as the skis touch the first shoulder to travel farther.

Feather the left stick or A/D for gentle turns. For a broad arc, hold the turn and squeeze the trigger on that side. Center and release to flatten the skis before changing sides. Squeeze both triggers together to lower your stance. The lighter squeeze sets crouch depth.

Pull the right stick back to load the tails or push forward to pressure the tips. Sweep it sideways with the tails loaded for a slash. Hold the right stick button or Space to brake. To try a bad edge, turn hard with the inside trigger squeezed, then sweep the right stick against the turn. Center both sticks and release the trigger to recover.

Use F or B / Circle outside the tuning menu to return to fresh snow. The finish offers a one-press retry over your tracks. The 400 m regression slope is available with `-SnowGym`.

## Explore Hokkaido

Launch `Japow.exe -Mountain` for the 4,096 m mountain. While stopped, use D-pad left/right or the arrow keys to choose Summit Ridge, North Bowl, East Pillows, Birch Glade or Village Traverse. Press A or Enter to start. Y or R returns to the selected drop with tracks preserved. Hold LB/RB or J/L to look around. Press both to recenter. Add `-EastPillows` to start at the pillow line.

From Summit Ridge, move left once to select Powder School. Press A or Enter to watch the coach and again at the end to ski the line. Match the red stick and trigger marks with the white indicators. X/P switches between the powder turn and safety grab. D-pad up/V replays the coach, Y/R resets for practice and B/Backspace exits.

The Blender 5.3.1 scene in `Tools/HokkaidoExplore.blend` supplies the base surface, lips and creek gaps. East Pillows adds 11 stepped drops and 44 side caps from the shared EastPillows header, with one metre of fresh snow on the treads at default depth. The main staircase descends at 69° overall and each tread slopes downhill. The 4 m triangle grid uses local Z along the 24° slope normal. SnowField interpolates those triangles and adds track deformation separately.

Edit local Z only and preserve the triangle order. Run `blender -b Tools/HokkaidoExplore.blend --python-exit-code 1 -P Tools/build_hokkaido_world.py -- --export` to snap the mesh to centimetres, save the scene and refresh `Content/Mountain/Hokkaido.bin`. Replace `--export` with `--validate` to check mesh parity, feature spacing, landings and traverses. To regenerate both assets from the route definitions, run `blender -b --factory-startup --python-exit-code 1 -P Tools/build_hokkaido_world.py`.

On a jump, release the triggers after takeoff and squeeze again to reach for the same-side ski. Q and E also reach left and right. Sweep the right stick sideways for a shifty. The skier draws the legs back into line for touchdown.

### Build from source

The first playable uses Unreal Engine 5.9, Visual Studio 2022 C++ Build Tools, Windows SDK 26100 and the .NET Framework 4.8 SDK. Run these commands in PowerShell from the repository root. Set `$ue` to the local engine installation.

```powershell
$ue = "$env:USERPROFILE\Epic Games\UE_5.9\Engine"
& "$ue\Build\BatchFiles\Build.bat" JapowEditor Win64 Development "-Project=$PWD\Japow.uproject" -WaitMutex -NoHotReloadFromIDE
& "$ue\Binaries\Win64\UnrealEditor.exe" "$PWD\Japow.uproject" -game -windowed -ResX=1280 -ResY=720 -d3d12
```

Press **Enter / A** to start or pause. Steer with **A/D** or the left stick. Move pressure forward or back with **W/S** or the same stick. Hold **Shift** or squeeze the inside trigger to tighten the carve. Move the right stick sideways to sweep the tails.

At the bottom, press **Enter / A / Cross** once to ski again. Clicking while stopped at a prompt also starts or resumes skiing. **R / Y / Triangle** returns you to the top and waits. Your tracks stay in place so you can cross your first line. **P / X** switches between cold and wet snow and clears tracks. For half speed, launch with `-SkiSpeed=0.5`.

For deterministic offscreen checks add `-RenderOffscreen -NoXInput -benchmark -fps=30 -LineCheck=Touch` or use `-LineCheck=Clear`. These Development runs send simulated gamepad events through the normal controls and log a 30 Hz trace through retry. Add `-LineFrames` to export PNGs under Saved. Move captures out between attempts. Physical input and streaming require separate checks.

### What to feel in a turn

Use one reference moment, name the technique and change one setting per run. The workflow follows the reference, vocabulary and live tuning chapters at 0:30, 3:29 and 5:51 in [Lauren Tan and Thariq’s conversation with xQc](https://x.com/alexmichael/status/2132289701050532012). These skiing terms describe JAPOW’s model.

- **Fore–aft trim and planing.** Pull back slightly. Watch pitch and sink separately. A rising nose can leave the boot deep in powder. Compare centred and aft runs at the same speed, then vary planing lift. [Powder trim](docs/snow-gym/powder-trim.md)
- **Slip angle and edge hold.** Slip is the angle between the skis and their direction of travel. Feather the trigger to let the tails drift, then squeeze to slice. Compare the path curvature and exit speed. Lateral drag controls speed lost during the drift.
- **Load transfer and rebound.** In a right turn, watch the left ski sink as it takes the outside load. As you release, time how long it takes the skis to rise and settle. Turn rebound changes the unloading response. Sink damping controls the oscillation.
- **Trench and berm.** Switch to the compression view after a pass. Look for a packed groove and the raised banks alongside it. On the next pass, compare left and right sink as each ski crosses the old groove. [Track model](docs/snow-gym/simulation-methods.md)

Open **F5 / View** in Development. Up/down selects a setting and left/right changes it. **H / RB** cycles heatmaps, **C / LB** copies values and **Backspace / B** resets tuning. Changing depth rebuilds fresh snow. The external state in `Saved/SkiState.json` uses metres, seconds and radians. Each track encounter marks entry into compacted snow ahead of either ski. One crossing can produce several detections.

## What's in the repo

| File | What it is |
|---|---|
| [WORKSHOP.md](WORKSHOP.md) | Workshop guide and recording run-of-show for the snow-first plan: model and platform notes, Devin and OBS setup checklist, seven chapters and copy-paste prompts |
| [PROMPT.md](PROMPT.md) | The master Devin prompt: snow-first priority and pipeline, vision, how we work, platform, controls, look, trick database, phases |
| [RECORDING-SCRIPT.md](RECORDING-SCRIPT.md) | Teleprompter script for recording the workshop, in seven chapters, plus the OBS recording setup |
| [.agents/skills/design/SKILL.md](.agents/skills/design/SKILL.md) | Design skill: the analog film look every Devin session follows |
| [.agents/skills/play-test-game/SKILL.md](.agents/skills/play-test-game/SKILL.md) | Play-test skill: build and launch on the Windows T4 VM, play with controller input, what recordings must show |
| [data/tricks-db.json](data/tricks-db.json) | Freeskiing rotations and grabs database (trick detection, scoring, grab targets) |
| [docs/tricks-database.md](docs/tricks-database.md) | Readable version of the trick database |
| [Ski-film builder guide](docs/snow-gym/ski-film.md) | Start here for turn timing, independent ski motion, camera and replay checks |
| [docs/snow-physics-research.md](docs/snow-physics-research.md) | Snow science, weather-to-physics presets, Steep and AAA snow tech, T4 architecture |
| [docs/art-direction.md](docs/art-direction.md) | Art direction bible: palette, 16mm camera, character, tree and landmark rules |
| [decisions.tsv](decisions.tsv) | Design decisions, evidence and implementation status |

`references/frames/` will hold the two reference frames (the Hokkaido birch-glade face-shot and the village kicker from Red Bull's *Abstract* at 7:24).

## How the build runs

Snow comes first. The build follows the snow-first pipeline in `PROMPT.md`:

- **Phase 0: plan only.** One Devin session confirms the Windows NVIDIA T4, compares Unreal Engine 5 and Unity HDRP, recommends one engine, writes a short `docs/plan.md`, and waits for approval.
- **Phase 1: bare Snow Gym.** Four small stacked PRs, one at a time in the same session: `SnowField`, `SkiSnowSolver`, `SnowRenderer`, `SnowFX` + audio.
- **Snow Gate.** A side-by-side clip of the same carve in Champagne Cold-Smoke (−15 °C) and Heavy Wet (−1 °C). Phase 2 starts only after it passes and is approved.
- **Phase 2:** one 60-second Hokkaido vertical slice with art direction, outfits and calm Japanese music.
- **Phase 3:** the rest.

The snow field and ski motion components have standalone C++20 tests under `Tests/`. The Unreal project combines both on the same slope.
