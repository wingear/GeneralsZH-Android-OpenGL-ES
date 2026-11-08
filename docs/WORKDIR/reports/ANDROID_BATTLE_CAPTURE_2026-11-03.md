# Android heavy battle capture — 2026-11-03

User requested capture during a heavier battle. Initial expanded ADB capture was not executed because automatic permission review timed out. A retry reading buffered GX-GLES logcat succeeded; historical frame records retained the requested slowdown. No restart or graphics-setting changes were made. Raw files: logs/performance/2026-11-03-battle/frames.log and device-after.txt (local).

## Captured slowdown

Device timestamps; averages calculated as 300 presented frames / time between consecutive Present reports:

| Window end | Average FPS | Median frame ms | p95 frame ms |
|---|---:|---:|---:|
| 00:09:51.296 | 14.34 | 47.9 | 191.2 |
| 00:10:22.188 | 9.71 | 60.8 | 211.8 |
| 00:10:44.620 | 13.37 | 49.2 | 196.4 |
| 00:10:59.266 | 20.48 | 44.8 | 59.4 |

Worst window lasts 30.892 seconds. This confirms approximately 10 FPS sustained over that window and a long latency tail, rather than merely estimating FPS from the median.

Worst-window uploads average 36779 KB/frame, 642 buffer upload calls/frame, 293.7k triangles/frame. Draw count 2578 is the final frame of that window, not its average. Swap median 10.1 ms, p95 24.2 ms: long stalls are not explained by measured SwapWindow alone, but GPU waits can also occur inside other calls. This is not proof that game logic is the bottleneck.

## Later device snapshot (not simultaneous with worst window)

HAL CPU/GPU 60.34 C, battery 41.5 C, skin 48.0 C; thermal status 0. Main SDL game thread 84.8% of one CPU and process RSS approximately 1.3 GB. More heat and memory usage than the earlier moderate-battle snapshot; neither memory leakage nor thermal clock limiting is established by this single comparison. Cached thermal readings are stale; use current HAL readings.

No new draw-state dump or GPU stage timers were captured in this round. Next: stage-level CPU timers, asynchronous GPU timers, and identical-scene A/B comparisons for shadows, particles, resolution, and AA. Also inspect upload allocation/synchronization, logic/pathfinding time and thermal frequencies during spikes. Existing orphan-upload design records prior Mali stalls; preserve it until an alternative is measured.
