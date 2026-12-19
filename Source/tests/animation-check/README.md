# Native animation profiling

These test applications keep the production PC/GEOS drawing object, timer handler,
engine objects, controls, resize path and document lifecycle. The builder copies
`geos/puzzle.goc` and adds a process-owned native one-shot driver plus hooks around
the production `MSG_PZ_TICK` body. A test copy of `midend.c` adds read-only queries
and an explicit test-only flash trigger. Copies of the game modules append tiny
duration/style helpers; their production functions remain unchanged. No helper
changes any game-state field or replaces a renderer callback.
Production source and production binaries are not edited by this harness.

Build the first representative chain:

```sh
perl port/tests/animation-check/build-animation-check.pl --chain fifteen twiddle net
```

Its files are `bin/ac04.geo`, `bin/ac35.geo`, and `bin/ac18.geo`. Their native long
names are `Animation check fifteen`, `Animation check twiddle`, and
`Animation check net`. Start Fifteen. Its automatic chain ends with Net, which
stays open for inspection. Reports are `AC04.TXT`, `AC35.TXT`, and `AC18.TXT` in the
native Documents directory.

Build an independent full chain:

```sh
perl port/tests/animation-check/build-animation-check.pl --suite full --chain
```

This creates `bin-full/ac00.geo` through `ac39.geo` in catalog order. Stage those
40 files together and start `Animation check blackbox`. The native reports are
`AC00.TXT` through `AC39.TXT`. Each completed application saves and closes its test
document, waits for the native engine/file release, launches the next long name,
then exits through the native application path. The completion marker comes from
actual application detach. Each successor waits until GeodeFind confirms that its
predecessor exited before creating a new board. Largest-free-block telemetry is
logged at these boundaries. Test assertions remain in reports when the chain
proceeds. The final application remains open.

Run alone in the chosen Basebox profile (`core=normal`, `cputype=386`) with
an unobscured native view. Retain the configuration: the accepted full run uses
`cycles=max`; earlier `cycles=fixed 3000` runs are separate stress measurements.
The harness records the exact
initial game ID for reproducing the generated fixture. New-game generation,
resizing and reference capture are outside the timed animation pass.

For each normal and maximized view, the driver makes a legal real input, waits for
settlement, profiles Undo with the native continual timer, then replays Redo in a
separate pixel-evidence pass. Black Box uses a keyboard laser; Untangle uses Undo
and Redo of a real point movement because direct drags suppress its animation.
The driver does not inject artificial timer calls or replace game callbacks.

After legal-move profiling, every flash-capable backend gets a separately labeled
`kind=test-only-flash` timing and evidence pass at each view size. The test uses a
real production Solve board when available, otherwise the current native board.
Original backend constants and dimension formulas select the flash duration.
Required UI flash-style selectors are initialized exactly as the corresponding
backend branch does. Flood, Inertia and Mines include their secondary style;
Map covers all three preferences through its normal configuration API. Unsafe
board invariants return a documented skip instead of manufacturing state flags.
These passes measure renderer/timer behavior and do not verify legitimate winning
or losing transitions. See `flash-durations.tsv` for reviewed formulas and limits.

`FRAME` rows record native timer start ticks, start-to-start intervals, time around
`GrCreateState`/`midend_timer`/`GrDestroyState`, whole handler time through controls,
query overhead, and real engine animation/flash positions. Queries only copy four
floats. The production elapsed-time clock is sampled before the query hook; float
to milliseconds conversion and all report writes happen after settlement.

The timing pass does no bitmap capture or file IO. The pixel-evidence pass reads
actual native RGB24 view pixels after each draw, logs their hash and capture cost,
and must never contribute an FPS estimate. Full-view readback on the slow profile
can be expensive. `--no-evidence` disables per-frame readbacks while retaining the
separate Redo pass and exact final-pixel checks.
Pending timer events with zero animation/flash progress are logged without an
expensive pixel readback. Evidence reports visual variation separately from the
exact final-pixel comparison; unchanged hashes never demonstrate visual variation.

`--reviewed-phase-evidence` uses reviewed backend on-phase snapshots for Bridges,
Flip, Net, Netslide, Range and Undead, whose brief visible phases full readback can
skip. The original duration remains unchanged. `PHASE_EVIDENCE` explicitly says
`native_timer_frame=0 fps_applicable=0`; these snapshots are visual evidence only.
Separate native timer timing passes still begin at phase zero.

After each pass, the harness saves native RGB24 pixel bytes to a temporary file,
forces a real production full redraw, and compares every byte against the saved
reference. This is an exact pixel comparison, not a hash comparison. The temporary
reference is removed immediately. No screenshot or readback time belongs in the
animation timing results.

All timing uses the native 60 Hz counter. One tick is about 16.7 ms; zero elapsed
ticks means below counter resolution, not zero execution time. Short 0.13-second
animations provide few cadence samples. Calculate observed cadence only from
successive timing-pass frame starts; do not infer it from requested timer rate,
whole test wall time, or expensive evidence captures. Report intermediate frame
counts, maximum gaps and draw costs alongside any cadence estimate.

`animation-support.tsv` classifies the production callbacks with source references:
10 games support move animation, 29 support only conditional completion/status
flashes, and Guess supports neither. An ordinary move with no timer is an observed
instant move; it does not exercise a game's conditional victory/death flash. This
harness exercises those conditional graphics with the explicit test trigger,
distinct from normal gameplay. A move animation with fewer than two intermediate
native frames is marked FAIL. Discrete completion flashes instead require visible
variation and exact settled pixels; their cadence and draw cost are reported
without imposing the continuous-motion frame-count requirement. These checks do
not claim that every game achieved 30 FPS or that all legitimate completion
triggers were tested.

For a short diagnostic without readback or flash passes:

```sh
perl port/tests/animation-check/build-animation-check.pl --suite subcost --subcost --quick fifteen
```

`bin-subcost/ac04.geo` logs per-frame text call counts and time around GrSetFont,
GrTextWidth, GrFontMetrics and GrDrawText, colour requests/setters/cache hits,
and rectangle/line/polygon/circle/start/end counts and costs. Added
counter reads have overhead and 60 Hz quantization. Compare total draw costs
against a normal probe before interpreting these subdivisions. The quick probe
explicitly skips final-pixel checks; use the prior full probe for those results.

Analyze only reports actually available:

```sh
perl port/tests/animation-check/summarize-animation-check.pl --json path/to/reports
```

The analyzer preserves legal moves versus synthetic flashes, reports exact pixel
checks separately from visual variation, and excludes evidence capture from FPS.
`--strict` returns nonzero for any computed visual, elapsed-progress or motion
coverage failure as well as native reported failures. It has no failure waiver.

`--warm-repeats` adds maximized Undo/Redo timing samples while retaining the first
maximized sample. `--net-lock-smoke` adds real native lock input and exact redraw
proof. `--settled-max` is a test-only paint-completion diagnostic: it waits for a
completed expose and stable paint age, compares full native pixels before/after,
then records paint serial and age during the first maximized move. A diagnostic
with added counters does not replace an uninstrumented release cadence sample.

`merge-animation-results.pl` reproduces the retained 40-report selection and
cadence tables, including the fresh Inertia/Solo qualification in
`results/postfix-cpu-max/raw`. `--postfix DIRECTORY` selects a relocated complete
pair. Either missing/incomplete AC10.TXT or AC31.TXT rejects the merge. The other
38 report paths and hashes remain unchanged.

`--numfix DIRECTORY` atomically replaces Net, Netslide, Rect, Mines and Untangle
after the later numeric formatter delta. All five complete reports (AC18, AC19,
AC25, AC16, AC39) are required before outputs change. The source audit distinguishes
the 35 retained reports with unchanged drawing/timer bodies from the five newly
executed GEOs; it does not claim every rebuilt binary was timed again.
