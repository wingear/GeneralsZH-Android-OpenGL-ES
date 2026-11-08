# Android frame-stage profiling

Opt-in diagnostic capture, no gameplay changes. Write seconds (1–600) to the
internal `files/gx_profile.txt` via `adb shell run-as me.generalsx.zh`. The next
engine update consumes the flag, starts a timed capture, and stops automatically.
Write `0` to stop early. Write `120 0` for CPU-only capture (no GPU queries). Default duration for malformed input is 120 seconds.
The flag is polled at most twice a second. No per-frame file access occurs.

```sh
adb shell 'run-as me.generalsx.zh sh -c "echo 120 > files/gx_profile.txt"'
adb logcat -v threadtime -s GX-PROFILE:I GX-GLES:I
```

## Interpretation

- `GX-PROFILE cpu`: per-engine-update mean and maximum inclusive CPU wall time,
  reported every two seconds. Client includes display/scene stages; scene
  includes its child passes. Do not sum nested stages. Logic can be zero for
  updates on which the simulation does not advance.
- `slow`: individual engine updates whose engine time plus preceding external
  gap is at least 100 ms. Each stage value is from that update; `gap_ms` covers
  time since the previous update finished (frame pacing, event processing, etc.).
- `load`: total game objects, particle and emitter counts, dynamic LOD level and
  the global dynamic-LOD enable flag. Counts include objects outside the view.
- `profile_gpu`: asynchronous elapsed GL execution time per stage sampled every
  15th profiled engine update. Frame IDs match CPU capture IDs. Nested GPU
  scopes are skipped, the outermost selected stage is measured. Results arrive
  later; they do not belong to the CPU frame on which they are logged.
- GPU queries use a bounded 64-slot pool; a full pool skips samples rather than
  waiting. Results are read only after QUERY_RESULT_AVAILABLE, with no glFinish.
  Pending samples are invalidated on GPU_DISJOINT_EXT. Unsupported extension or
  zero counter bits yields CPU-only capture. Tile GPU queries can perturb render
  scheduling, so compare CPU-only/baseline recordings before interpreting cost.
- `present` is CPU wall time around End_Render including composition and swap;
  it is not GPU elapsed time. GPU stage coverage excludes some setup/terrain and
  final presentation work; missing stages must not be interpreted as zero cost.

GPU API reference:
https://registry.khronos.org/OpenGL/extensions/EXT/EXT_disjoint_timer_query.txt

## Empty-interval control

Each GPU-sampled stage first issues an empty elapsed-time query in the same
render-target context. A control
above 0.5 ms (or disjoint result/missing control) marks that stage's
result `valid=0`. `raw_ms` is retained for diagnosis but must not be used to
rank passes when invalid. Initial Mali-G57 smoke capture returned approximately
47 ms for even nominally empty scene passes, so controls are essential. This
check detects one class of bad/coarse timer behavior; valid=1 is not proof of
zero measurement perturbation.

## Device smoke verification (2026-11-03)

- Android engine/backend rebuilt and APK installed/launched successfully.
- Host scope harness passed: disabled scopes emit no records or GPU calls;
  enabled nested scopes balance GPU begin/end and record times during exception
  unwinding, with frame finalization following scope finalization.
- Eight-second device capture switched on/off automatically and emitted CPU
  stage/load records. Mali timer controls measured approximately 42 ms even for
  empty intervals inside a render pass; those stage samples correctly emitted
  `valid=0`. These GPU samples must not be interpreted as pass execution costs.
- Use CPU-only capture (`seconds 0`) on this phone for the next battle, alongside
  existing upload/draw counters and controlled identical-scene graphics A/Bs.

## Detailed simulation profiling

The Zero Hour Android capture also reports logic scripts, terrain updates, CRC,
recorder, commands, normal/sleepy object updates, AI, build assistance, partition
maintenance and cleanup. Selected pathfinding entry points and closest-enemy
search are nested scopes; do not sum them with object/AI totals. `calls` counts
scope executions over each reporting window, rather than engine frames.

Module update costs are aggregated by type in 128 fixed slots; the eight highest
CPU totals are reported every two seconds as `module` records with call count,
total milliseconds and maximum single call. Overflow is explicitly reported.
There is no per-object log and no heap allocation inside the module update hot
loop. Types are resolved to names only when writing the summary. Disabled captures
skip name lookup and timers. Shared source instrumentation is inert outside the
Zero Hour Android target.

Detailed smoke capture also passed on 2026-11-03: CPU-only recording emitted
logic sub-stages and target-search calls, named module aggregates including
AIUpdateInterface, PhysicsBehavior and TransportAIUpdate, then automatically
stopped. These shell-map measurements validate instrumentation only and do not
identify the cause of the saved battle's slow logic tick. The extended host
harness verified ModuleScope's disabled path and exception unwinding.
