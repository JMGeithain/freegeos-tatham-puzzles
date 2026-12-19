# Native 16-bit engine checks

`nativecheck.goc` is a separate PC/GEOS test application. It runs the actual
Watcom-compiled game engine, shared middle layer, native GEOS arena allocator,
movable callback bridges and VM save/load code. Its drawing callbacks validate
palette indices, region sizes, clip balance and blitter sequencing. They do
not draw a game board or prove native menu/icon/pixel rendering.

After building the main ports, run `perl tests/build-native-checks.pl` from the
project root. The script reuses the compiled engine and save objects and builds
40 small applications in `tests/native-bin`, with dependency-selected code and
fixed far-data table resources. The same GEOS_SDK, GEOS_SOURCE, GEOS_TOOLS and
WATCOM environment overrides as the main builder are supported.

Install `nt00.geo` through `nt39.geo` in the root of the GEOS World application
folder. Launch `Native check blackbox`. Each successful test launches the next
application by its GEOS long name, then detaches. `native-tests.tsv` maps game,
executable and report names. Each writes a native text report, PN00.TXT through
PN39.TXT, to Documents. A fatal failure records FAIL and stops the chain.
Individual tests can be launched by their long names to resume or investigate.

Each test generates a deterministic default game, verifies growth from a
320x200 to 640x480 viewport, exercises keyboard/mouse/drag/timer input and
undo/redo, then saves through the native VM module. It destroys the original
middle-layer instance, reloads the saved VM game, compares the game ID,
resizes/redraws it, and exercises restart before cleanup. Temporary VM files
are removed on success. A complete report ends with PASS COMPLETE.

These native checks complement the ASan/UBSan host runs in README.md and
interactive Basebox checks of the actual game applications. Report files are
evidence only for the checks they list; an absent or incomplete report is not
a pass.

For the stricter 640 KB run, allocator telemetry, input-parser regressions,
and the exact test configurations, see `lowmem-README.txt`. Its final
`lowmem-results/LM00.TXT` through `LM39.TXT` reports and `lowmem-results.tsv`
record the version 0.2 checks.
