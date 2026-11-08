# Extended battle: simulation bottleneck — 2026-11-03

## Capture

CPU-only diagnostic sessions on the same running game: 21:51:30–21:52:30 and 21:52:49–21:57:17 device time. User requested longer capture to include the upcoming fight, then reported no further large battles. Profiling explicitly stopped and remote log readers terminated. No graphics settings changed or game restart during capture. Raw artifacts and machine-readable summary: logs/performance/2026-11-03-detailed-battle/.

## Worst captured updates

| Device time | Engine ms | Logic ms | Global AI ms | Normal pathfinding ms | Attack path ms |
|---|---:|---:|---:|---:|---:|
| 11-03 21:55:04.096 | 353.80 | 313.19 | 305.93 | 301.29 | 4.49 |
| 11-03 21:57:01.966 | 345.68 | 309.40 | 302.45 | 302.21 | 0.00 |
| 11-03 21:55:02.939 | 341.50 | 315.36 | 307.44 | 301.28 | 6.02 |
| 11-03 21:57:00.020 | 314.82 | 284.39 | 277.50 | 277.32 | 0.00 |
| 11-03 21:57:00.331 | 310.07 | 285.53 | 278.89 | 278.72 | 0.00 |

The 353.80 ms update spent 301.29 ms inside Pathfinder::findPath calls (~85% of total engine update time). Another late update spent 302.21 ms in this scope. Values are inclusive wall time accumulated across all calls in an engine update, not proof of one single request taking the whole interval. Pathfinding reached these costs repeatedly during the large battle.

## Findings

- 288 updates met the 100 ms threshold; 134 had at least 100 ms in logic. Summary windows cover 6590 updates. Whole-session means are diluted by quieter periods and must not describe peak load.
- The global AI update is primarily Pathfinder::processPathfindQueue followed by player updates. Near-identical AI/pathfinding time in the slow updates localizes the dominant hitch to pathfinding work, rather than general unit module update cost.
- In the worst update, scripts took 0.33 ms, CRC 0 ms, sleepy object modules 6.43 ms, partition maintenance 0.40 ms; these cannot account for its 301 ms pathfinding interval.
- Earlier isolated spikes also occurred in production modules (~59 ms) and global AI. These are secondary to the repeated 200–300 ms pathfinding stalls.
- CPU-side scene submission remains a separate baseline cost. Invalid Mali GPU query controls mean no GPU pass-time conclusions are drawn.
- Later current HAL snapshot: CPU/GPU 57.99 C, battery 37.7 C, skin 44.8 C; thermal status zero. This does not establish absence of clock throttling.

## Source follow-up

Pathfinder::findPath performs reachability checking, hierarchical search, then internalFindPath (A*). processPathfindQueue checks PATHFIND_CELLS_PER_FRAME before each request; it cannot interrupt one already-running expensive request. This describes the current scheduling but does not identify which inner operation is slow or how many requests contributed to each spike.

Next optimization work should split these operations and record search/expansion counts, outcome and calls per tick. Then optimize the measured inner algorithm or redundant work while retaining path selection, tie ordering, update order and replay determinism. Do not use real-time deadlines to skip simulation work or simply lower the pathfinding budget without compatibility validation.
