# JAPOW

**JAPOW** is a Japan backcountry ski-film game: EA Skate's expressive, physics-driven, stick-based feel on skis, set in Japanese powder with the big-mountain scope of *Steep*, made to feel like a real ski film from Poor Boyz Productions or Matchstick Productions.

The look is old-school 8mm/16mm analog ski film: soft halation, grain, slight gate weave, vignette, cold blue-white overcast snow and fog, an orange ski shell against pale Hokkaido birch trees, and small Japanese mountain villages in the valley. It opens on a sunrise 8mm/16mm film burn that settles into a rising sun / Japan flag motif.

It is being built with **Devin**, on a **Windows VM with an NVIDIA T4 GPU**, using Devin's **XBOX Development** plugin (Xbox CLI, Visual Studio, public GDK for Windows PC), and played with an **Xbox controller**. The working method follows @poteto's prompting workflow and the [devinworkshop.dev](https://www.devinworkshop.dev) game labs. This repo is the open starter for a recorded workshop, so you can follow along.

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
| [decisions.tsv](decisions.tsv) | Decision log (header only for now): `ts, phase, decision, why, evidence, result` |

`references/frames/` will hold the two reference frames (the Hokkaido birch-glade face-shot and the village kicker from Red Bull's *Abstract* at 7:24).

## How the build runs

Snow comes first. The build follows the snow-first pipeline in `PROMPT.md`:

- **Phase 0: plan only.** One Devin session confirms the Windows NVIDIA T4, compares Unreal Engine 5 and Unity HDRP, recommends one engine, writes a short `docs/plan.md`, and waits for approval.
- **Phase 1: bare Snow Gym.** Four small stacked PRs, one at a time in the same session: `SnowField`, `SkiSnowSolver`, `SnowRenderer`, `SnowFX` + audio.
- **Snow Gate.** A side-by-side clip of the same carve in Champagne Cold-Smoke (−15 °C) and Heavy Wet (−1 °C). Phase 2 starts only after it passes and is approved.
- **Phase 2:** one 60-second Hokkaido vertical slice with art direction, outfits and calm Japanese music.
- **Phase 3:** the rest.

Credits are limited, so the build uses one Devin session and stacked PRs rather than parallel sessions.

Devin writes the game code from here.
