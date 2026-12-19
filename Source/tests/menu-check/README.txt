Native menu regression checks

These are separate test applications built from the current production
front end and game objects. They activate real GenTrigger objects and
native interaction commands, inspect visible dialogs and text, and compare
the process-side puzzle state. They do not substitute calls to the menu's
MSG_PZ handler for the user's trigger activation.

Build the normal English and German applications first, then run these
commands from Source:

    perl tests/menu-check/build-menu-check.pl --lang en
    perl tests/menu-check/build-menu-check.pl --lang de

Generated native test applications are in tests/menu-check/bin-en and
bin-de. Install them in the root of WORLD in a disposable PC/GEOS test
installation. Boot a fresh private runtime for each application.
Reports MC00.TXT..MC39.TXT and MD00.TXT..MD39.TXT are written in Documents.
The indices follow icons/catalog.tsv. Each application exits through its
actual native Exit action. Its disappearance must also be observed in the
native UI. Optional --chain runs launch a successor, which checks that the
preceding application has been released.

Use a private runtime. The harness removes only its synthetic Menu <game>
<language>, Menu <game> <language> copy and Menu <game> <language> type
documents before each test. Its
preference categories are also separate from the normal applications.
Do not copy test configuration files over a user's GEOS.INI.

To investigate one game without chaining:

    perl tests/menu-check/build-menu-check.pl --lang en fifteen

For an isolated 80-case qualification, build both languages without
--chain, boot a fresh private runtime for each game, and validate all
reports with --isolated. Every case still requires native Exit to reach
application detach. This isolates menu behavior from conventional-memory
pressure left by preceding applications; it does not qualify a long
application chain. Keep the per-boot configurations and binary hashes
with those reports.

The --probe option runs only the initial menu discovery, Game ID/Seed
dialogs, Help, About and generated File/Exit checks. A probe is useful for
native UI integration work, but it is not a complete menu verification.
The full report validator rejects PASS PROBE COMPLETE as insufficient.

With --chain and a list of game names, only those selected games form the
chain, in catalog order. This supports independent ten-game runs. Pass
their first games as --chain-starts=blackbox,guess,... to the validator;
all other games still require an observed predecessor release.

The UI-thread test object operates the native dialogs. Process state
queries use asynchronous request/reply messages so application document
callbacks can call the UI without a circular synchronous wait.
The reply wait runs in a small movable code resource; the large assertion
driver is entered only after a matching process reply. Report descriptions
are GOC string chunks, locked only during synchronous reporting. Full-size
text buffers use unlocked swappable handles between the steps that read
or edit their contents. These measures reduce the test controller's own
conventional-memory pressure during native Save/Open/Solve callbacks.

The shared middle layer is rebuilt as a test-only object with an appended
query function in its own movable code resource. The production
middle-layer source and algorithms are unchanged. The query exposes state
count, active history position, fingerprints of move strings/types, and
animation state. Saved puzzle/parameter identity must be checked as well
as history; a game ID by itself does not prove that moves survived a save.

The functional workflow covers native New, Open, Close, Save, Save As,
Revert, Restart, Game ID, Random Seed, About, Exit, Undo, Redo, Solve,
Presets, Custom and Preferences. It presents the specific UI's File popup
before counting Exit entries and treats unknown visible File actions as
coverage failures. It checks invalid Game ID and full Random Seed parameter
handling, nested dialog Help,
No-Game Help, all Custom fields, native preference storage, and cancellation
of New/Exit save prompts. It also tests dirty Game ID Play and Ctrl+O
cancellation and the delayed New/Save As/Cancel path, requiring both the
old board and cleared replacement intent. Actual move and history state is checked across
Undo/Redo and Save/Close/Open/Revert, rather than comparing only the seed.
If a terminal board prevents another forward input, the fixture may use
an actual enabled native Undo or Redo trigger to edit saved history. Such
a fallback is logged explicitly and must pass the same exact state checks.
Custom's test oracle first finds a valid parameter change using the game's
own validation, restores the temporary configuration exactly, then the
harness makes that change through the real text/choice control and applies
it. Preferences toggles the common boolean, removes only the private test
entry before saving, and reopens the dialog to verify the changed value.

Current collection capability limits are explicit. Cube, Pegs and Same
Game have no Solve backend and must show a disabled Solve action. The
other 37 games must complete the supported Solve path after Restart; a generic
error notice is not accepted as a substitute. All current 40 games have
Custom configuration and the middle layer supplies at least its common
keyboard-shortcut preference, including games with no private preferences.
The validator does not accept blanket Custom/Preferences exemptions.

Check a complete English/German report directory with:

    perl tests/menu-check/check-menu-results.pl --self-test
    perl tests/menu-check/check-menu-results.pl REPORT_DIRECTORY

This writes menu-results.tsv and menu-results-summary.txt. The strict
default expects all 80 reports. It checks catalog identity, full native
completion, workflow order, required state effects, one Exit after popup
presentation, the complete Custom-field inventory and the preceding
application's actual Exit release. FAIL, incomplete, missing, probe-only,
unsupported exemptions and omitted effects remain failures.

For one independently observed application:

    perl tests/menu-check/check-menu-results.pl --lang en --games fifteen --isolated REPORT_DIRECTORY partial.tsv

The --isolated flag records that final process release was observed
externally rather than by a successor. --games accepts comma-separated
catalog game names. --partial prints progress without turning absent or
incomplete evidence into passes, and still exits nonzero until all selected
reports pass. A selected subset is not an all-80 result.

Custom's valid changed-field oracle has a small host rollback/selection
check, independent of the native menu run:

    sh tests/menu-check/run-customcandidate-check.sh

It uses the real oracle include with a small host API model and ASan/UBSan.
It checks a rejected numeric candidate followed by a valid one, a percent
suffix, choice and boolean fallbacks, a no-candidate result, exact config
restoration and balanced allocations. LeakSanitizer is disabled because it
cannot run under this test host's tracing; an independent live-allocation
counter is checked after every case. This host model does not establish
that any real game configuration or native dialog worked.

Diagnostic builds use separate bin-diag-en/bin-diag-de directories. An
Inertia solver regression can replay a saved one-line Game ID through its
actual native dialog, then Restart and Solve:

    perl tests/menu-check/build-menu-check.pl --diagnostic --probe --replay-id tests/menu-check/fixtures/inertia-overflow-id.txt --lang en inertia

This diagnostic records the exact ID, last history move and solver graph
size. It remains a probe and cannot replace a full menu qualification.

The separate numeric-format supplement is built with:

    perl tests/menu-check/build-menu-check.pl --diagnostic --float-check --lang en mines net netslide rect

It logs a direct native ANSI %g control, checks nine exact decimal results
and parse roundtrips from the explicit formatter, and verifies its output
capacity guard. Net, Netslide and Rect select a validated fractional 0.25
Custom value, then edit the real native text control and exercise the
normal configured Save/New/Open parameter checks. Mines sets an explicitly
synthetic elapsed 123.375 fixture before actual native file operations and
checks its retention after Save As, Save, Revert, copy and Open, allowing
legitimate advancement bounded by measured native wall-clock ticks and
formatter rounding. Mines then exits natively with a distinct clock-only
completion marker. That fixture tests clock serialization, not timer
accuracy or the later full menu workflow. Normal matrix applications do
not set this fixture. Validate all four retained supplemental logs with:

    perl tests/menu-check/check-float-results.pl REPORT_DIRECTORY

Animation timing is a separate measured native profile. Menu success alone
does not establish frame rate or smoothness. Record the CPU, memory and
window size, real tick/frame timings, observed animation/flash progression
and profiling overhead before drawing performance conclusions.

Keep raw reports and the actual runtime configurations with any release
verification. No native pass is implied merely by building these tests.
