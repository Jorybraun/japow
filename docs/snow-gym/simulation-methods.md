# Snow Gym · Choosing a real-time simulation

Use a layered heightfield for the mountain, the ski-contact model for support and bounded GPU particles for spray. This is the first implementation hypothesis. Validate it against small offline comparisons before adding a full material simulation to the game.

## Evidence behind the split

- Stomakhin et al.'s material point method reproduces compression hardening, tension weakening and clumping. Its moving snowplow case used 3.9 million particles and took 2.1 minutes per frame on the reported eight-core Xeon. The wetness behavior was phenomenological. It is an offline reference case, not a real-time architecture. [Stomakhin et al., §8 and table 3](https://doi.org/10.1145/2461912.2461948)
- Klár et al.'s Drucker–Prager sand model is useful for loose berm collapse because it yields under pressure-dependent shear and separates in tension. Its reported shovel case took 24.84 minutes per frame for 1.96 million particles on four Xeon threads. Snow crust and bonded slabs need additional mechanics. [Klár et al., §7.1 and table 2](https://doi.org/10.1145/2897824.2925906)
- A bonded-particle model fitted to a 5 mm cone moving through 91.3 kg/m³ snow at 20 mm/s still underpredicted mean force by about 30%. Its fitted 2 MPa bond cohesion is a grain-contact value. Do not use it as bulk ski shear strength. [Herny et al., §2.1.3, tables 1 and 3](https://doi.org/10.5194/tc-18-3787-2024)

## Candidate state and transfers

For every active surface cell, store bed elevation and the [weather layer state](weather.md). Ski contact compresses the layer in place and transfers displaced solid mass into neighboring berm cells. A renderer may turn part of a transfer into particles, but the particles must not create a second support force. Track airborne visual particles separately from authoritative snow mass until particle return can be accounted for.

Limit fine terrain edits to tiles around the skier. Eviction writes authoritative state to the persistent field. On return, rebuild the same trench and berm geometry.

## Falsification tests

1. Sweep a ski over rock-limited depth with effects disabled. Log sink in mm, drag in N, displaced mass in kg and clearance above the bed.
2. Set the dynamic pressure coefficient in the [ski model](ski-contact.md) to zero, keeping other inputs fixed. This isolates its effect on sink. Independent tow data are needed to validate the force law.
3. Compare a resident carved tile with one that was evicted and restored. Reject persistence if authoritative height differs or rendered near-field depth differs by more than 1 cm, a proposed visual tolerance.
4. Audit mass after each carve. Compression can reduce volume while conserving solid and liquid mass. Any deliberately discarded airborne mass belongs in a logged boundary flux.
