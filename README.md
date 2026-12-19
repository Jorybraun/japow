# JAPOW

**JAPOW** is a Japan backcountry ski-film game: EA Skate's expressive, physics-driven, stick-based feel on skis, set in Japanese powder with the big-mountain scope of *Steep*, made to feel like a real ski film from Poor Boyz Productions or Matchstick Productions.

The look is old-school 8mm/16mm analog ski film: soft halation, grain, slight gate weave, vignette, cold blue-white overcast snow and fog, an orange ski shell against pale Hokkaido birch trees, and small Japanese mountain villages in the valley. It opens on a sunrise 8mm/16mm film burn that settles into a rising sun / Japan flag motif.

It is being built with **Devin**, on a **Windows VM with an NVIDIA T4 GPU**, using Devin's **XBOX Development** plugin (Xbox CLI, Visual Studio, public GDK for Windows PC), and played with an **Xbox controller**. The working method follows @poteto's prompting workflow and the [devinworkshop.dev](https://www.devinworkshop.dev) game labs. This repo is the open starter for a recorded workshop, so you can follow along.

## What's in the repo

| File | What it is |
|---|---|
| [WORKSHOP.md](WORKSHOP.md) | Workshop guide and recording run-of-show: model and platform notes, setup checklist, step-by-step prompts and checkpoints |
| [PROMPT.md](PROMPT.md) | The master Devin prompt: vision, how we work, platform, controls, look, trick database, phases |
| [RECORDING-SCRIPT.md](RECORDING-SCRIPT.md) | Spoken script for recording the workshop |
| [.agents/skills/design/SKILL.md](.agents/skills/design/SKILL.md) | Design skill: the analog film look every Devin session and child session follows |
| [.agents/skills/play-test-game/SKILL.md](.agents/skills/play-test-game/SKILL.md) | Play-test skill: build and launch on the Windows T4 VM, play with controller input, what recordings must show |
| [data/tricks-db.json](data/tricks-db.json) | Freeskiing rotations and grabs database (trick detection, scoring, grab targets) |
| [docs/tricks-database.md](docs/tricks-database.md) | Readable version of the trick database |
| [decisions.tsv](decisions.tsv) | Decision log (header only for now): `ts, phase, decision, why, evidence, result` |

`references/frames/` will hold the two reference frames (the Hokkaido birch-glade face-shot and the village kicker from Red Bull's *Abstract* at 7:24).

## How the build runs

- Devin works on `integrate/game` and opens one pull request to `main` per phase, with a gameplay recording as proof.
- Each phase starts with a plan that waits for "Approved".
- Phase 0 confirms the T4 GPU and GDK setup and recommends the engine (Unity, Unreal, Godot or native DirectX).
- Parallel child sessions are used only where the work splits cleanly.

Devin writes the game code from here.
