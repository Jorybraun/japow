---
name: play-test-game
description: Build, launch and play-test JAPOW on the Windows T4 VM with an Xbox controller. Use before opening a PR that changes the game, and when recording a video of it.
---

## Setup

1. Install the project's dependencies and toolchain (as set up in Phase 0 for the chosen engine).
2. The project's test suite and the Windows/GDK build must both pass first.
3. Build with the engine's build command (or the GDK Windows target), launch it on the Windows desktop, and confirm it renders on the NVIDIA T4, not a software adapter.

## What the game needs for play-testing

- A debug state hook (a game state readable from outside the game, for testing) holds the current state (skier position, speed, mode: ski or touring, trick in progress and its id from data/tricks-db.json, snow depth).
- A slow-motion debug flag (for example speed=0.25, via launch argument, config or debug menu) slows the whole game for play-testing when inputs arrive slowly. Say in an annotation that it is slowed down.

## Play-test

Play with controller input (keyboard fallback). Say which was used. Do not change the game state from code.

Show, in order, whatever exists in the current phase: skiing and turning, a pop and a trick with a grab, a landing, powder spray and tracks, a face-shot, skins on and skinning up, turbo fast-forward, transition to skiing, the village in the valley.

## Recording

Record the Windows desktop while doing the steps above. Point out each step with a short annotation. If the window is blank, check the game logs for errors before recording.
