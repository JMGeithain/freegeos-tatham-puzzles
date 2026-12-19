Native production-UI integration checks

After building the normal games, run from the Source directory:

    perl tests/ui-check/build-ui-check.pl

The default game is Fifteen. To build the Mines variant, run:

    perl tests/ui-check/build-ui-check.pl mines

Install tests/ui-check/pzuitest.geo in a disposable test runtime's WORLD
folder and launch Fifteen UI Check. The Mines variant is
tests/ui-check/mines/uimines.geo; launch Mines UI Check. Both use the actual
production front end, game engine, UI resources and native document code.
They are separate test geodes, with tokens PZUT and UI16 respectively,
and are not required to play the 40 applications in Install/WORLD/PUZZLES.

The checker creates a document, makes a move and undoes it, maximizes and
restores the primary, and saves a native GEOS document named Puzzle UI Check.
Fifteen uses a directional move; Mines presses and releases the left mouse
button in the centre of the board, generating its mine layout on that first
click. The checker verifies the saved token, filename and clean state,
loads the VM stream into a fresh engine and compares its game identity.
Fifteen retains the original engine during that check. Mines loads after
Close has released the original engine, matching production ReadGame's
single-engine workflow under the conventional-memory cap.

It closes the clean document and checks that engine/file/document references
and status/input state are cleared. The view and gameplay controls must
disable while New remains available. A subsequent native New must restore
a playable board and enabled document controls, with Undo/Redo still disabled
until a move is made. The saved test document remains available.

The output UICHK.TXT in DOCUMENT contains the actual native checks.
UIPIX.BIN captures the maximized game before Close; UICLOSE.BIN captures
the closed view if its window remains live; UINEW.BIN captures the fresh
board after New. These contain real GrGetBitmap RGB24 tiles. Convert with:

    perl tools/decode-ui-capture.pl /path/to/UIPIX.BIN capture.png

ImageMagick is used only to encode those exact pixels as PNG. No host engine
renderer or image generation is used for this screenshot.

The Fifteen 0.2 checker completed every step, including Close/New, on ISUI
with a normal 386 core fixed at 3000 cycles/ms and only 640 KB conventional
memory. XMS, EMS and UMB were disabled. The recorded report is
Verification/lowmem-results/Fifteen-UI-640KB.TXT.

The Mines 0.2 checker also completed every step under the same 640 KB memory
cap, using the normal 386 core with cycles=max. This includes first-click
mine generation, Undo, resize, native Save As, Close, single-engine fresh VM
load/free, New and all three native pixel captures. The recorded report is
Verification/lowmem-results/Mines-UI-640KB.TXT. This establishes memory
capacity for the exercised workflow; it does not establish completion time
at the fixed 3000 cycles/ms setting. See Verification/README.txt for the
recorded scope and limitations of the complete release checks.
