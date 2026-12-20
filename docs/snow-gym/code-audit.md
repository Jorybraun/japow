# Snow Gym · What to borrow from existing solvers

Three source inspections suggest tests for the [snow field](weather.md), [ski tracks](simulation-methods.md) and [UE5 renderer](unreal-t4.md). The proposed implementation uses independent code.

## SLF SNOWPACK — new snow versus settled layers

The BELLAIRE branch of `SnLaws::newSnowDensityPara` estimates fresh density using air temperature, elevation and wind. Its bounds of 30–250 kg/m³ belong to new snow. Clamping an old track to that range would destroy compaction history. The source header specifies GPL-3.0-or-later while the package license file contains LGPLv3. Resolve the applicable terms before reusing code. [Density calculation](https://github.com/snowpack-model/snowpack/blob/b324cbdd1b7f4da4db8ff8a5b408274e88ac1945/Source/snowpack/snowpack/Laws_sn.cc#L1188-L1194) · [Package license](https://github.com/snowpack-model/snowpack/blob/b324cbdd1b7f4da4db8ff8a5b408274e88ac1945/Source/snowpack/License.txt)

**Check.** Deposit a fresh layer on a compacted track. Preserve the old layer’s density and mass. Compare the depth increment against the fresh layer alone.

## UnrealSnow — grid units

The compute shader adjusts temperature by −0.5 °C per 100 m of elevation and partitions precipitation by temperature. It multiplies litres per square metre by horizontal area, producing litres per cell. It also resets snow age before distinguishing rain from snow. The inspected shader and repository root showed no explicit reuse grant. [SimulationComputeShader.usf, lines 125–166](https://github.com/bneukom/UnrealSnow/blob/9d673c8263dbb81e64a61bbe313b49b19b71793b/Shaders/SimulationComputeShader.usf#L125-L166)

**Check.** Halve cell spacing in both directions. Each cell receives one quarter of the mass under uniform forcing. Vertical depth and domain mass must agree across resolutions. Run rain alone and check that snow age advances.

## Taichi — irreversible compression

The Apache-2.0 example clamps principal stretches and stores plastic deformation in `Jp` for hardening. Its 2D mixed-material demo uses 9,000 particles on a 128² grid. Treat those thresholds as demo choices. [mpm128.py](https://github.com/taichi-dev/taichi/blob/ba0e81dce559fb63a5958bf82feb1d00c55c02fe/python/taichi/examples/simulation/mpm128.py#L36-L55) · [License](https://github.com/taichi-dev/taichi/blob/ba0e81dce559fb63a5958bf82feb1d00c55c02fe/LICENSE)

**Check.** Compare repeated passes over the same track against fresh lanes. Measure residual compression after unloading, mass moved into banks and the work needed for the next pass. Calibrate against snow measurements before assigning physical meaning to the hardening rate.
