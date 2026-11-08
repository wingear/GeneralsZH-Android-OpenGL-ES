# Heavy battle stage profile — 2026-11-03

Capture: 00:38:12.885–00:39:13.136 device time, CPU-only. No settings changed or restart. Raw artifacts: logs/performance/2026-11-03-stages/.

## Inclusive CPU wall-time results

Weighted over 677 engine updates in completed two-second summary windows; the trailing partial window is excluded. A stage not called on a given update contributes zero. Nested stages overlap and must not be summed.

| Stage | Mean ms/update | Max ms/update |
|---|---:|---:|
| engine | 86.371 | 319.302 |
| client | 38.686 | 60.193 |
| logic | 44.779 | 276.214 |
| messages | 0.597 | 1.320 |
| views_update | 0.476 | 1.110 |
| particle_update | 0.473 | 1.163 |
| shadow_rt | 0.001 | 0.012 |
| scene | 19.400 | 28.266 |
| shadow_prepare | 0.002 | 0.011 |
| shadow_decals | 0.102 | 0.288 |
| opaque | 0.001 | 0.002 |
| occlusion | 5.623 | 11.496 |
| trees | 0.142 | 0.593 |
| shadow_volumes | 7.217 | 12.791 |
| water_draw | 0.268 | 1.124 |
| translucent | 0.036 | 0.730 |
| particles | 2.927 | 7.730 |
| ui | 6.798 | 10.262 |
| present | 10.446 | 33.364 |

## Findings

- 176 updates exceeded the 100 ms slow-frame threshold. Worst update: engine 319.30 ms, logic 276.21 ms, client 36.88 ms; logic accounted for approximately 86.5% of that update. This localizes the severe stalls to the logic-update region, not a particular algorithm yet.
- Logic mean across all updates is 44.779 ms, but the simulation does not run on every rendered update. It must not be interpreted as mean time per simulation tick.
- Scene CPU submission averaged 19.4 ms; volumetric shadow stage 7.217 ms, occlusion stage 5.623 ms. These remain secondary rendering opportunities, not the dominant worst-frame cause. GPU time was deliberately not measured because timer controls failed on this device.
- Particle simulation update averaged 0.473 ms, particle rendering CPU time 2.927 ms. Reducing particles alone cannot explain or remove the 276 ms logic stall.
- Load records show roughly 468–511 total objects at the endpoints, several hundred particles/emitters, dynamic LOD enabled and at level 1. This is evidence the existing LOD mechanism is active, not that it is optimally tuned.

## Next step

Instrument logic sub-stages: scripts, normal/sleepy object update modules, AI, partition maintenance, command processing, cleanup. For expensive module categories, collect bounded aggregate time/call counts by module type. Determine whether pathfinding or target acquisition dominates before changing simulation behavior; preserve determinism and replay compatibility.
