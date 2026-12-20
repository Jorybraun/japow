# Snow Gym · Ski support and float

Model one pressure distribution along each flexible ski. Its integral supplies support and its point of application supplies pitch moment. Resolve ploughing drag from the same snow response so displaced snow is not counted twice as a separate lift force.

## Powder measurements

- On a roughly 15° Niseko slope in approximately 45 kg/m³ powder at −15 °C, eight sensors near the edge of a 1.75 m ski measured pressure along the ski. At peak turn, the outside ski's largest plotted local pressure was roughly 150 mm ahead of boot center. Deflection relative to the boot was greater forward than aft. These example plots do not give absolute sink depth or a speed sweep. [Kagawa et al., §§2–3 and figures 1–3](https://doi.org/10.1299/jsmemecj.2015._J1020105-)
- In roughly 7 cm of fresh dry powder over progressively firmer snow, two straight 5.3 m/s runs on a 12° slope produced summed longitudinal foot forces of about 80 and 66 N. These are proxies for total ski resistance. The more loaded ski made a deeper track. The two runs are not a general drag law. [Huzioka, §§III–V](https://hdl.handle.net/2115/17927)
- Wu et al. predicted that transiently trapped air supplied about 40% of support for straight, unedged skiing at 20 m/s in fine-grained windpack. Its contribution fell substantially in permeable fresh powder. This is a theoretical model, not a fitted powder-ski coefficient. [Wu et al., abstract and results](https://doi.org/10.1249/01.mss.0000222842.04510.83)

## Minimal hypothesis

Divide the immersed ski into strips of area `A = width × strip length`. Test a combined normal pressure

`p = K(z/H)^n + Cρu²` for `0 < z < H`. Use zero pressure out of contact and handle rock contact separately.

where `z` is penetration into deformable depth `H`, `ρ` is bulk snow density and `u` is the ski's closing speed normal to its base. `K` has pressure units. `n` and `C` are dimensionless. Fit them by snow condition and loading history. Apply `pA` at each strip center. Ski flex, rider load and the resulting moments determine pitch and sink.

This is a proposed approximation to the [snow mechanics](snow-mechanics.md). Existing measurements leave the coefficients open. Test it against independent tows on fresh lanes at fixed immersion and positive pitch. Doubling speed should quadruple the pressure above the static baseline. Reject that term if repeated measurements exclude a factor of four at 95% confidence. Reserve the Niseko sensor locations for a separate peak-turn comparison of local pressure and flex.

## Float gate with effects off

Use one deep uniform lane, a packed return track and a shallow bump over visible hard ground. Start slowly, accelerate, then coast down. Log tip and tail depth relative to undisturbed snow, ski pitch, speed, support, drag and clearance from the bed.

Require sustained clearance at speed, renewed sink while slowing and no unexplained energy gain. Repeat the same replay at 60 and 120 contact updates per second. At 15 m/s those rates move 25 cm and 12.5 cm per update respectively, before substepping. Choose the lower rate only if penetration and load remain stable within a tolerance set from the measured replay scatter.

For cold versus wet runs, fix rider mass, ski, input, random seed, initial depth, entry speed and weather time. Let later speed and trajectory diverge. Compare sink, pressure distribution, turn radius, energy and bed clearance before enabling spray.
