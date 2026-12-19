# Portable-engine integration checks

Run `./run-engine-checks.sh` in this directory on a Linux host with GCC,
Perl and `timeout`. The script compiles all 40 upstream game engines and
the actual middle layer with AddressSanitizer and UndefinedBehaviorSanitizer.
No GTK is required.

Each game loads its upstream saved-game fixture, renders through a validating
drawing-API implementation, and resizes between 320x200, 1280x800, 240x180
and 640x400. It checks that growing the viewport grows the board, then
exercises keyboard, left/right mouse, drag, timer, undo, redo and restart.
Saved-game serialization is round-tripped byte for byte at several stages.
The allocator checks that no engine allocation remains after destruction,
except Mines' explicitly reported 144-node process-lifetime corner cache.
A second Mines lifecycle verifies that cache does not grow.

`results.log` records the actual run. Memory figures are host measurements,
including a second middle-layer instance during save round-trip tests.
They are not a claim about native 16-bit memory use. Drawing callbacks check
coordinates, colours and callback sequencing; they do not assess native
PC/GEOS pixel output, menus, icons or user experience.

To run the same checks after generating a fresh default puzzle for every game,
run `./run-engine-checks.sh generate`. `generation-results.log` records that
run. To check one game after building, run:

```
ASAN_OPTIONS=detect_leaks=0 timeout 90 build/engine-check solo ../upstream generate
```

Replace `solo` with any game name from `build/generated-games.h`.
LeakSanitizer is disabled because this sandbox traces processes; the engine
allocator independently counts every live block. AddressSanitizer and
UndefinedBehaviorSanitizer remain active.

Native build and emulator validation are separate from these host checks.

The 0.3 native regression suites are in `menu-check`, `map-check` and
`animation-check`. Their READMEs describe independent GEOS applications
that exercise actual controls, native pixels and timer timing. Release
reports and runtime configurations belong in each suite's `results/`
directory. A successful build, host check or dialog-only probe is not a
complete native menu or animation pass. The final archive places these
records under `Verification/`; generated test binaries, build directories
and provisional attempts are excluded.

`perl ../tools/package.pl --check-exclusions` checks the packaging rules
without creating or replacing an archive.

The native menu validator requires 40 English and 40 German full reports.
Animation analysis must distinguish move animation, completion/status
flash rendering and the legitimate trigger paths actually exercised.
Requested timer frequency alone does not establish observed smoothness.
See `../docs/VERIFICATION.txt` for the current release's measured results
and `../docs/VERIFICATION-0.2.txt` for the older baseline.

`./run-allocator-check.sh` compiles the actual `geos/alloc.c` against a small
host handle-heap shim. It performs 30,000 deterministic allocation/free/realloc
operations, verifies preserved contents, exercises the 32 KB allocation limit,
checks coalescing without an extra handle, and requires every arena handle to
be unlocked and freed at the end. The shim models segment identity by mapping
pointers back to their owning allocation. `allocator-results.log` records the
observed result. This checks allocator logic, not the actual GEOS kernel.

The Solo checks additionally reject zero block dimensions and dimensions that
would overflow a 16-bit product. The deterministic generated-game input
sequence covers the Guess delete-at-submit-cursor regression; the Mines
allocation accounting covers its first-click description cleanup regression.

`build/engine-check NAME ../upstream presets` reports the actual preset count,
ID limit, duplicate leaf names and submenu depth. The measured inventory for
all 40 games is included in `preset-inventory.tsv`.

`perl check-callbacks.pl` checks typed GCC call-expression trees for all 40
games, their 23 shared engine modules, and the GEOS sort adapter. It enables
GEOS conditional branches and replaces known movable-call bridges with
opaque external direct calls while retaining argument expressions and
nonconstant return values. Every remaining indirect call is an error. A
positive control removes the findloop iterator bridge in a temporary copy
and requires the audit to detect it. The check writes `callback-results.log`
and removes temporary ASTs after success; `KEEP_CALLBACK_AST=1` retains them.
