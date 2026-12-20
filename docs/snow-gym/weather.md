# Snow Gym · Replaying a Hokkaido storm

Drive the snowpack with observed weather. Compare the resulting depth with the station record. A station measures one site, so the rocky slope needs its own local estimates of exposure, elevation and wind shelter.

## A test we can reproduce

At Kutchan on 15 January 2024, depth rose from 134 cm at 01:00 JST to 148 cm at 06:00. Use the five successive hours as inputs. Reserve the final depth for comparison. [JMA hourly observations, station 47433](https://www.data.jma.go.jp/stats/etrn/view/hourly_s1.php?prec_no=16&block_no=47433&year=2024&month=1&day=15&view=)

- Precipitation in mm of water equivalent — 1.5, 0.5, 1, 1, 2
- Air temperature in °C — −6.5, −7.1, −7.5, −8.2, −8.8
- Wind speed in m/s — 5.4, 5.0, 5.6, 6.7, 6.5

**Mass check.** In a closed test with all precipitation falling as snow, those five hours add 6 kg per horizontal square metre. Require the domain average to increase by 6 ± 0.01 kg/m², a proposed numerical tolerance. Count drifting snow in transit. Settlement changes thickness at fixed mass.

**Depth check.** The Crocus fresh-density fit gives `max(50, 109 + 6T + 26√U)` kg/m³ for °C and m/s. Summing hourly mass per area divided by fresh density gives **4.77 cm** before settlement, versus **14 cm** observed net gain. Investigate gauge undercatch, redistribution and the fit’s transfer from the French Alps before calibrating. A point measurement cannot isolate those causes. [Vionnet et al., §3.1 eq. 1 and §3.4](https://doi.org/10.5194/gmd-5-773-2012)

Repeat at Furano on 15 January 2025. Depth went from 34 cm at 08:00 to 39 cm at noon and 37 cm at 15:00. Use precipitation once. JMA derives hourly snowfall depth from changes in cover, so adding that column again would count snow twice. [Furano observations](https://www.data.jma.go.jp/stats/etrn/view/hourly_a1.php?prec_no=12&block_no=0021&year=2025&month=1&day=15&view=) · [JMA definitions](https://www.data.jma.go.jp/sapporo/tenki/kansoku/snow/yuki_kaisetu.html)

## On the slope

Store ice and liquid mass, thickness, temperature and compression by layer. Let wind move available loose snow off exposed ribs into sheltered dips. Test for deeper hollows, refill of old tracks during storms and zero new mass when snowfall stops. Log weather time separately so a storm can be accelerated for inspection. [Asahidake field observations, §§IV and VI](https://eprints.lib.hokudai.ac.jp/repo/huscap/all/18366/37_p1-12.pdf)
