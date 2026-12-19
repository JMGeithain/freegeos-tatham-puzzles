Optional native low-memory engine measurements

No production source is changed by these test files. lowmem-alloc.c includes
the actual geos/alloc.c and adapts only MemAlloc and MemFree at compile time.
The adapter records arena block sizes from native MemGetInfo(MGIT_SIZE),
live/peak arena bytes, live/peak handles, and allocation/release counts.

These are locked ENGINE ARENA totals. They do not include code resources,
DGROUP, stack, UI objects, fonts, VM buffers, video-driver allocations or
other applications. They are not a measurement of total system free memory.
The counters add no arena allocations; their storage is 20 bytes of DGROUP.

Build after the ordinary native engine objects have been built:

    perl tests/lowmem-build-checks.pl fifteen
    perl tests/lowmem-build-checks.pl --chain

Omit the game name to build all 40. The outputs are lowmem-bin/lm00.geo
through lm39.geo and have GEOS long names Lowmem check blackbox through
Lowmem check untangle. The build uses the same external toolchain variables
as tests/build-native-checks.pl. Reports are DOCUMENT/LM00.TXT..LM39.TXT.

The default is an isolated runner: TEST_NEXT is empty, so each runner tests
one game and exits. Launch each from a fresh GEOS session to avoid previous
applications' fixed/DGROUP/stack resources affecting the admission check.
The runner waits 60 native timer ticks after application open before starting
the engine. Each report checkpoint includes arena totals, elapsed native
timer ticks since the run began, and phase ticks since the previous checkpoint.
These ticks include report I/O. largest_free_raw is the unchanged return value
of SysGetInfo(SGIT_LARGEST_FREE_BLOCK); no unit conversion is asserted.
This is an engine/API/VM workflow, not a real-pixel UI performance benchmark.

The test-only options are:

    LOWMEM_CHAIN=1
    LOWMEM_DELAY_TICKS=60
    LOWMEM_HEAPSPACE=16000
    LOWMEM_OUTPUT_PREFIX=lowmem-isolated

For example, build Mines separately without altering the chain binaries:

    LOWMEM_OUTPUT_PREFIX=lowmem-isolated perl tests/lowmem-build-checks.pl --isolated mines

Chaining is disabled unless requested by --chain or LOWMEM_CHAIN=1. --isolated
explicitly disables it. In chain mode, the next runner
still must be admitted while its predecessor is resident because the native
UserLoadApplication call precedes process detach. The delayed engine start
gives the predecessor's queued detach a chance to finish before generation,
but does not remove that admission overlap. Do not interpret a chain-boundary
load failure as an isolated engine failure. Never lower the heapspace option
and claim that it reduces actual engine memory: it changes only the geode's
declared admission estimate and must be reported with the measurements.

To check the telemetry arithmetic on a host with GCC and the sanitizers:

    sh tests/lowmem-run-telemetry-check.sh

The small host model checks live/peak bytes and handles, peak resetting,
and final release. Native builds are required to measure 16-bit arena sizes.
The base native workflow retains each game's original undo history. After
cleanup, every runner requires zero live arenas except Mines. Mines retains
144 upstream calc_corner candidates until process exit. Because those nodes
can share pre-existing arenas, the observed cache occupies three 8192-byte
arenas; the check allows at most that count and checks its byte/handle balance.
Range, Tracks and Unruly additionally require at least one accepted undoable
input. Signpost directly executes C0,0 on a solved 2x2 backend fixture and
frees both states and its parameters before the final arena check.

Reproduce the conventional-memory capacity run

Use the packaged Verification/lowmem-results/basebox-640-capacity.conf
(tests/lowmem-results/basebox-640-capacity.conf in this source tree). Obtain
the official PC/GEOS test runtime separately under its SDK documentation's
terms; it is not bundled. Make a private test runtime installation and edit
the config's mount command to point at that private directory. Keep the
runtime stopped while copying the test geodes, using its own configured
GEOS.INI. The emulator config's relevant exact settings are
machine=svga_s3, memsize=1, core=normal, cputype=386, cycles=max,
xms=false, ems=false and umb=false. DOSMEM.TXT reports 640 KB conventional
memory, 633 KB free before GEOS. This is a memory-capacity test using CPUmax;
its elapsed ticks do not establish speed at a fixed 386 emulation rate.

From port/, rebuild and start the sequence as follows:

    perl geos/build-engine.pl
    perl tests/lowmem-build-checks.pl --chain

Copy tests/lowmem-bin/lm00.geo..lm39.geo into that runtime's WORLD directory
while it is stopped. Start GEOS and launch Lowmem check blackbox. Each runner
waits 60 timer ticks, exercises deterministic generation, 320x200/640x480
scaling, keyboard/mouse/drag/timer, undo/redo, native VM save/load identity
and restart. The final runner exits. Copy the complete DOCUMENT/LM*.TXT
reports to tests/lowmem-results only after the run has finished.

Validate and retain the derived table and maxima with:

    perl tests/lowmem-report.pl --self-test
    perl tests/lowmem-report.pl tests/lowmem-results

This writes lowmem-results.tsv and lowmem-results-summary.txt. The checker
uses icons/catalog.tsv for the game/index identities, requires the ordered
checkpoint sequence, rejects FAIL/CHAIN STOP, checks monotonic peaks/ticks,
phase tick differences, allocation/release/live-handle balance and final
cleanup. Mines is the only bounded cache exception. Nonzero exits mean the
expected evidence did not pass. For explicitly limited or incomplete runs:

    perl tests/lowmem-report.pl --expected 00-15,17-39 REPORT_DIR OUTPUT.tsv
    perl tests/lowmem-report.pl --partial REPORT_DIR OUTPUT.tsv

Partial mode labels missing and incomplete games as such; it does not turn
them into passes. Counter/identity/cleanup failures still return a failure.
The summary retains the worst observed peak bytes, peak handles, total ticks
and individual phase ticks, including the game and report status.

Fixed-speed real UI check

Verification/lowmem-results/basebox-640-ui.conf has the same memory settings,
but uses cycles=fixed 3000 with core=normal and cputype=386. The production Fifteen
real UI was checked at that rate: maximize/restore scaling, real graphics,
Save As to a native VM document, fresh load identity, Close and New passed.
This real UI result is separate from the CPUmax engine/API capacity run.

Mines real UI capacity check

Verification/lowmem-results/basebox-640-mines-ui.conf uses the same 640 KB
memory limits with core=normal, cputype=386 and cycles=max. The final Mines
production UI integration check completed its full workflow and reported
PASS COMPLETE: native first-click generation and undo history; maximize
from view 400x280/tile22 to 796x492/tile40; restore; native Save As; second
maximize and real-pixel capture; Close with document/gameplay controls
disabled; reopening the native VM file into one fresh engine with matching
identity and full release; then New with a fresh playable board and the
correct control states. UIPIX.BIN, UICLOSE.BIN and UINEW.BIN captured the real
native board, closed view and new board respectively.

This is successful Mines UI memory-capacity/capture evidence at CPUmax.
The fixed3000 UI result above is Fifteen's; no fixed-speed Mines performance
result is claimed.

Whole-chain capacity evidence

The strict one-boot chain completed all 40 games in catalog order under the
640 KB CPUmax settings. All 40 raw reports passed catalog/checkpoint/input,
telemetry and cleanup validation: PASS=40, INCOMPLETE=0, MISSING=0, FAIL=0.
Range accepted 19 undoable moves, Tracks 10 and Unruly 17, releasing all
arenas. Signpost passed its direct C0,0 backend checkpoint and complete
release. Mines retained only its documented three-arena corner cache.
The worst engine arena peak was Loopy, 65536 bytes in eight arenas. Mines
had the largest elapsed count, 1706 ticks, and slowest checkpoint phase,
1082 ticks for save/load/restart. These are the measured CPUmax workflow
ticks, including report I/O, not fixed-speed UI timing.

The final complete batch uses distinct MIDENDCODE, MIDENDFREECODE and
MIDENDCORECODE resources, plus the isolated grid_free resource. Each resource
has a unique code-segment name. Earlier reuse of a segment name was rejected
after it caused an incomplete Black Box run; that raw report is retained as
attempt-1/Blackbox-duplicate-segment.TXT. The current linked code uses smaller
separate read-only resources for phase-specific work, reducing the amount of
code that must be resident alongside locked engine arenas. Arena telemetry
continues to measure the same engine allocations.

The final UI-tested code profile further separates midend input, configuration
and serialization; grid common/basic/dispatch work; and Mines drawing, tile
and render helpers into uniquely named read-only code resources. The full
Mines UI result above uses that profile. The strict all-40 engine chain also
completed in one boot against those same final objects. The retained raw
LM00..LM39 reports, TSV and summary are from that final validated run.

An earlier full Mines UI attempt drew, accepted the first click, resized and
saved, but an observed GEOS KR-16 blocked its second maximize after Save.
The incomplete checkpoints remain at attempt-1/Mines-UI-second-max.TXT for
comparison; the final UI PASS above supersedes that capacity failure.
The packaged canonical summary is Verification/lowmem-results/SUMMARY.txt.

Retained diagnostic evidence

The first capacity chain completed LM00..LM15, then stopped at Mines during
generation with GEOS KR-16 (conventional memory full). Its exact original
four-line report was recovered from the earlier candidate ZIP and is retained
as lowmem-results/attempt-1/LM16.TXT. A fresh session completed
LM17..LM39, and an isolated Mines run completed with peak 57344 bytes in
seven arenas and the intentional 24576-byte/three-arena corner cache. That
isolated PASS is stored as lowmem-results/attempt-1/Mines-isolated.TXT.
That initial split run alone does not prove all 40 could complete one chain.
The whole-chain run described above uses the production grid/Mines resource
splits and the input-parser fix described below.

Initial Range/Tracks/Unruly reports had PASS COMPLETE but zero accepted undo
moves and one unexplained retained arena each. Investigation found AnsiC's
sscanf %c copies in the wrong direction: it overwrites input and leaves the
output character unchanged. Four production sites used it, including
Signpost. They now consume their command byte explicitly and scan only the
numeric remainder, preserving consumed lengths. No cleanup exemption was
added for these three games.

The focused native probes are reproducible with:

    perl tests/lowmem-scanf-probe.pl
    perl tests/lowmem-scanf-probe.pl --formats

Launch Native scanf probe (lmscan.geo) or Native scanf formats (lmscan2.geo)
from the corresponding lowmem-scanf[-formats]-build directory. Their raw
completed reports are lowmem-results/LMSCAN.TXT and LMSCAN2.TXT. For all four
old forms, the native return count was 3 but the output char remained 63
('?'); the direct-byte forms returned 2 with the right command and numbers.
Range/Tracks consumed lengths were respectively 5 and 4. The expanded probe
also passed signed %d/%n (12,-3,n5), signed %ld/%n (-123456,n7), and %2x widths
(18,171,239), covering the other conversion families used by the engines.
The supporting upstream implementation is Library/AnsiC/scanf.c, CT_CHAR:
https://github.com/bluewaysw/pcgeos/blob/master/Library/AnsiC/scanf.c

After the normal host engine objects exist, run the shared-source regression:

    sh tests/lowmem-run-parser-check.sh

Its ASan/UBSan results are lowmem-parser-host-results.log. Range, Tracks and
Unruly accept undo moves and fully release their allocations. The Signpost
backend additionally checks C0,0, X0,0, empty/truncated input and full release.
