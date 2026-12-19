Native Map raster and drag regression check

After building the normal English applications, run from Source:

    perl tests/map-check/build-map-check.pl

Copy tests/map-check/uimap.geo into WORLD of a stopped, disposable GEOS
runtime. Start GEOS and launch its long name Map UI Check. It uses the
production front end, drawing code, Map engine and native input handlers.
Both CPU profiles load the public Game ID recorded from the original
CPUmax run. The ID is printed in MAPCHK.TXT and supplied through production
pendingID before native New. This keeps the board identical across profiles
and removes random puzzle-generation time from fixture startup.
The checker saves the native pointer position, moves it to screen 0,0,
waits for queued movement before testing, and restores it at completion.
This keeps always-show busy cursors outside the captured view; the native
hide flag deliberately preserves those images. Each snapshot logs the
native pointer position and prior hide flags. Normal drag snapshots still
exercise production pointer exclusion separately.

DOCUMENT/MAPCHK.TXT records these native checks:

- Adjacent filled rectangles cover their exact dimensions with no seams.
- A clip includes its last interior pixel and excludes adjacent pixels.
- A translated, multi-tile blitter restores exact pixels and dimensions.
- Pointer hide requests nest and restore the previous native pointer flags.
- Eight colour drags and eight cancelled drags use the production
  MSG_META_START_SELECT, MSG_META_PTR and MSG_META_END_SELECT handlers.
- Incremental output is compared byte for byte against a complete redraw
  at normal and maximized sizes, including the area around the board.
- At each size, a press and motion are followed by an actual
  MSG_META_CONTENT_VIEW_LOST_GADGET_EXCL without an end-select. The test
  waits for the production handler's queued redraw, then checks exact
  prepress pixels and complete serialized game state/history. A later
  pointer and release must leave those references unchanged. The checker
  does not call Repaint itself before these capture-loss comparisons.

The snapshots MAPNORM.BIN, MAPCANC.BIN, MAPMAX.BIN and MAPMAXC.BIN use the
same native RGB24 tiled format as the other UI check. Convert with:

    perl tools/decode-ui-capture.pl /path/to/MAPNORM.BIN Map-normal.png

MAPLOSS.BIN and MAPMLSS.BIN are the normal/maximized prepress pixel
references for forced capture loss. MAPHIST.BIN holds the current prepress
serialized game-state/history reference. Map has no timed-state or encoded
UI records, so a successful cancellation must preserve this stream exactly.
The corresponding .REF files retain the compared native frames, allowing
an independent full-pixel comparison against each .BIN stream.

A successful run ends with PASS COMPLETE and contains no FAIL lines.
Drag timing includes native report I/O and is not a frame-rate benchmark.
Separate MOTION lines time each production mouse-motion handler, excluding
report and snapshot I/O, and retain the total and worst duration in native
TimerGetCount ticks. The timer has 1/60-second resolution; these measurements
are latency evidence rather than a claim that every motion produces a new
displayed frame. Both colour and cancellation batches run at each view size.
This test sends actual GEOS input messages; a separate physical mouse-drag
check additionally verifies delivery through the view and input manager.

results/cpu-max contains the complete clean-pointer native run, its config,
DOS memory report, and source/binary hashes. The top-level normal.png and
maximized.png are decoded from that run. fixed-3000-640kb.conf is the second
profile: a fixed 3000-cycle 386 with XMS, EMS and UMB disabled. Its mount path
is workspace-specific; adjust it to the disposable runtime before use.
The native MAPMEM.TXT output verifies the memory actually available to DOS.
results/fixed3000-640kb contains the completed fixed-speed run, including
the exact generated front-end source used to build that probe. All six
BIN/REF pairs compare equal there too. MOTION records show normal-handler
maxima of 5 ticks and maximized maxima of 7 ticks; at this CPU setting
those are observable drag-latency limits, not evidence of 30 or 60 fps.

The short busy-pointer probe is built separately:

    perl tests/map-check/build-map-check.pl --busy

Launch busy/uimbusy.geo, long name Map Busy Check. It paints a fixed
red/green baseline, uses balanced native MARK_BUSY/MARK_NOT_BUSY requests,
and places the real pointer inside the saved rectangle. It verifies that
the busy image is visible, production blitter restoration excludes it,
nested driver hide/show calls preserve enclosing hides, and the final show
restores the busy image without changing IM flags. BUSYCHK.TXT and BUS*.BIN
contain its native evidence. The test balances its own hides, busy counter
and pointer position on completion, application close, and fatal cleanup.

results/busy-negative retains the original production failure and passing
test-only candidate before the production change. Its old-ghost.png shows
the retained busy image; candidate-clean.png is byte-identical to clean.png.
The production snapshot now uses a balanced HIDEPTR/SHOWPTR pair through
the actual GState window's WIT_STRATEGY. Each driver call takes videoSem;
the driver cursor nesting count preserves other hide requests. The old
conditional IM flag helpers remain available for probe flag checks.

The pixel sampler uses GrGetBitmap instead of the tested kernel's C
GrGetPoint wrapper. That wrapper rearranges RGB values into BX:AX but omits
the move from BX to DX required for Watcom's DX:AX dword return convention.
Its high word is consequently unreliable. The diagnostic PIXEL line records
both a bitmap-derived RGB value and the C point return independently.

Source for the native imaging convention and pointer ABI:
Library/Kernel/Graphics/graphicsOutput.asm, FillRectLow
Library/Kernel/Graphics/graphicsC.asm, GRGETPOINT
Library/Kernel/IM/imPtr.asm, ImSetPtrFlags
Library/Kernel/IM/imPtr.asm, ImGetMousePos and ImPtrJump
Driver/Video/VidCom/vidcomRaster.asm, VidGetBits
Driver/Video/VidCom/vidcomEntry.asm, DriverStrategy
Driver/Video/VGAlike/VGA16/vga16Pointer.asm, VidHidePtr and VidShowPtr
Include/Internal/videoDr.def, DR_VID_HIDEPTR and DR_VID_SHOWPTR
Include/Internal/im.def, PtrFlags
