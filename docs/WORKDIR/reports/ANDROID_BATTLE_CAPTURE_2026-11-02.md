# Android battle performance capture — 2026-11-02

Captured on user request during an active battle on Redmi Note 11S (Mali-G57). No settings changed, no restart. Raw captures are under logs/performance/2026-11-02-battle/ (local artifacts).

## Observations

- Live capture lasted 55 seconds; logcat also returned historical buffered records. Live battle windows around 23:17:25–23:18:12 device time reported median frame times 34.7–43.9 ms, p95 38.0–49.8 ms. Earlier window ending 23:17:00 had p95 90.9 ms. Sustained 100–200 ms frames (5–10 FPS) were not captured.
- Upload traffic reached approximately 12–15 MB/frame and 220–279 buffer uploads/frame in the live battle windows. Draw count in Present is the last frame of each window, not an average; triangle/upload counters are averages. Median SwapWindow time is not GPU time and cannot be subtracted from a separate frame-time percentile to obtain CPU time.
- Three consecutive draw-state captures (frames 11790–11792): 1447/1431/1431 draws, 1145/1132/1132 blending-enabled draws, 536 stencil-enabled draws per frame. Categories overlap. Largest repeated signature is FVF 0x252, stride 44, blending enabled, stencil disabled (742/729/729 draws). Stencil counts suggest examining shadows, not proof of shadow GPU cost.
- Main SDL game thread approximately 63–74% of one CPU in sampled top output; not proof of a CPU bottleneck. GPU driver thread activity is not GPU utilization.
- Thermal status 0. Initial HAL sample CPU/GPU 53.7 C, battery 39.5 C, skin 44.8 C. Cached thermal readings differed from current HAL readings. No OS thermal throttling status reported; reduced clocks cannot be ruled out from this alone.

## Next measurements

Instrument CPU stages (logic, scene/render preparation, shadow passes, particles) and asynchronous GPU timers where supported. Compare the same saved battle/replay with volumetric shadows disabled, reduced cosmetic particles, lower render resolution, and AA disabled one at a time. Preserve simulation and replay determinism. Do not replace working buffer orphaning with unsynchronized buffer updates without evidence (backend records previous Mali stalls).
