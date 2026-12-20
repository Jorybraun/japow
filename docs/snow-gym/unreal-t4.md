# Snow Gym · Unreal rendering and T4 gate

Render from the authoritative snow field described in [simulation methods](simulation-methods.md). Upload only dirty trench and berm regions. Keep CPU collision and ski support independent from delayed GPU readback.

## Unreal candidates

- Nanite tessellation can add triangles for runtime displacement according to pixel density. Expand primitive bounds for the maximum snow displacement and supply matching normals. It is a rendering candidate and does not persist snow state. [Epic, Nanite tessellation](https://dev.epicgames.com/documentation/unreal-engine/working-with-nanite-enabled-content-in-unreal-engine)
- Runtime Virtual Texturing caches shading generated on demand over large areas. Use it for surface appearance only after measuring update behavior. The authoritative field must survive cache eviction. [Epic, Runtime Virtual Texturing](https://dev.epicgames.com/documentation/en-us/unreal-engine/runtime-virtual-texturing-in-unreal-engine)
- Niagara GPU particles still carry CPU system and emitter costs. Reuse one bounded system around the skier. Start spray as visual output from displacement. [Epic, Niagara scalability](https://dev.epicgames.com/documentation/en-us/unreal-engine/scalability-and-best-practices-for-niagara)
- GPU readback uses staging memory and a fence. Poll readiness and tag samples with their source physics frame. Never wait for a contact result on the game thread. [Epic, FRHIGPUMemoryReadback](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/RHI/FRHIGPUMemoryReadback)

EA's Frostbite snow work demonstrates filtered contact accumulation into heightmaps and displaced geometry. The reported sub-millisecond update covered PS3 and Xbox 360 heightmap updates, while persistent save and reload remained future work. It is evidence for the representation, not a T4 budget. [Barré-Brisebois, GDC 2014](https://colinbarrebrisebois.com/wp-content/uploads/2022/06/gdc2014-deformable_snow_rendering.pdf)

## T4 performance gate

Use a packaged DX12 build at 1920×1080 with VSync and recording disabled. Run one warm-up followed by five 400 m rocky descents per preset. Hold input, seed, camera and initial state fixed. Freeze weather and settlement during a replay.

Capture Unreal Insights and GPU timings. Report p50, p95, p99 and maximum frame time, frames above 16.67 and 33.33 ms, peak RAM and VRAM, active tile count, particle count and tile boundary spikes. Split Game, Render, RHI and GPU cost. Run these isolated comparisons:

1. Snow field with rendering and effects disabled.
2. Displacement enabled with GPU readback disabled.
3. Frame-tagged readback probes polled once per frame.
4. Full spray at a tile boundary, then half the spray count over the same crossing.
5. Reduced displacement radius.
6. Evict and revisit a carved tile.

The Phase 1 target is a warm p99 at or below 16.67 ms. This is a proposed acceptance threshold. If the current T4 misses it, report the measured bottleneck before changing the architecture. No paper or documentation source predicts JAPOW's T4 result.
