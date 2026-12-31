Simon Tatham's Portable Puzzle Collection for PC/GEOS
Version 0.14.5

New in 0.14.5: less memory per game (KR-16 with the
fourth game open at once fixed); smaller stack and
buffers, move history keeps 24 full states.

New in 0.14.4: help context of the New/Open box
(dbDCBig) and all other document-control dialog
contexts added to the seven help files (HP-02 in
Unequal fixed, reported by Johannes 2026-12-30).

New in 0.14.3: genuine PC/GEOS help for Solo, Bridges,
Black Box, Mines, Undead, Unequal and Loopy (F1,
question-mark button, Game > Help). Install one
language only: English/WORLD/PUZZLES to WORLD\PUZZLES
and English/USERDATA/HELP to USERDATA\HELP; delete
older help files with the same long names first.
Info window like Skat, without a scrolling text field.

New in 0.14.2: fixed KR-16 when saving a large solved
Net board. The move history now keeps only the last 64
game states fully in memory; older ones are reconstructed
from the move list on undo/redo. Saved games stay valid.
Test package, nothing uploaded.

New in 0.14.1: the About box of all 40 games additionally
says "Programmed with the help of AI (Muse, ChatGPT and
Claude)". Credit for Simon Tatham/Daniel Nesbitt and the
MIT licence unchanged; no functional change from 0.14.

Original puzzles by Simon Tatham and contributors (MIT licence).
PC/GEOS edition 0.3 by Daniel Nesbitt; version 0.4 added full screen
(F11), protection against crashes from oversized puzzles, system
fonts on the board, and Esc in all dialogs. Version 0.5 hardens the
new-game/generation path against crashes reported on a GLOBALPC
system and adds an info box with logo and a wider help window.
Version 0.6 declared the code resources fixed; that assumption
was disproven, and version 0.7 makes them movable again as in
Daniel Nesbitt's original 0.3. The diagnostic Fifteen (0.7)
froze on the GLOBALPC at "Diag 5: first drawing" with a white
board. All ten failing games draw polygons and/or circles in
their first picture; all four working games draw only
rectangles, lines and text. Version 0.8 therefore rasterises
polygons and circles itself (fill as rectangle strips, outline
as lines) and no longer uses the graphics system's polygon and
ellipse calls. Version 0.8 failed on the GLOBALPC too; the
diagnostic Fifteen 3 crashed with KR-09 at "Diag 5b1:
before colours", in the colour path with sqrt (double).
Nine of the ten failing games execute sqrt/trigonometry
on New or first picture, none of the four working ones.
Version 0.9 therefore computes the colour path in integer
arithmetic, replaces the sqrt/trig calls in the New and
first-picture path (Galaxies, Cube, Untangle, Net,
standard grid) with integer arithmetic and tables, and
declares "library math" explicitly. Fifteen 0.9 no longer
crashes on New on the GLOBALPC system; instead its info
box showed only title, version and logo there and then
froze. Version 0.10 rebuilds the info box in the proven
style of the author's other programs (text object with
scroll bar instead of long glyph lines, OK with Esc
accelerator and keyboard search path) and titles it
"About <game>". Net 0.9 even works solved on that system;
Type > Presets is now a real submenu, the blue one-line
lists in Preferences/Custom are fixed, and redraws no
longer flicker through repeated repainting. Signpost 0.9
froze on its first picture (arrows drawn with sin/cos in
double); 0.10 replaces those and every other reachable
sqrt/trig call in all 40 games with integer arithmetic.
Johannes confirmed 0.10 on his system. Version 0.11
rebuilds the menus of all games PC/GEOS-like after Snake
and Four in a Row in the SDK: Game menu with Quick Start
and About, Options with real buttons and check marks,
Type > Presets as a real submenu, Preferences and Custom
with all entries at once as real rows (text field, check
button, choice list). The switchable Quick Start screen
replaces help; no Help menu, no question-mark button.
Only Solo, Bridges, Black Box, Mines, Undead, Unequal
and Loopy also get "Help" in the Game menu for the help
file Johannes will build in GeoWrite; their text files
are included as templates. Version 0.12 removes the
New/Open box at startup from every game except the
seven with a planned GeoWrite help file: the box (the
document control's "big dialog") showed a question
mark because it adopts the application's help file, so
every game would have needed one. The other 33 games
now start directly with a new puzzle, no dialog and no
question mark; Open and Save remain in the Game menu.
Johannes confirmed the other 33 games now start as
wanted without the New/Open window, but the seven help
games were missing the help button at the top right of
the main window and the About box held too much
unnecessary information. Version 0.13 gives Solo,
Bridges, Black Box, Mines, Undead, Unequal and Loopy
the interface's real help button at the top right
(opens the same help as Game > Help and F1) and slims
the About box down to game name, version, logo, Simon
Tatham, Daniel Nesbitt and the MIT licence. Solo point 1 worked for Johannes
(box, New, help button), but starting several games
at once gave KR-16 "main memory (below 640 K) is
full". Cause: the build data said "heapspace 16000"
without the k; the kernel reads the number as
paragraphs, so every game claimed 250 K of heap
although it really needs only about 45 to 72 KB.
Version 0.14 claims an honest 64k (Loopy, Mines and
Pearl 96k), lowers the stack to the measured need
and frees the Quick Start and About text on close.
See CHANGELOG.md.

INSTALLATION

1. Exit PC/GEOS before replacing existing application files.
2. Install one language only: Deutsch or English. Both editions
   share the same identities and saved games.
3. Copy Deutsch/WORLD/PUZZLES (or English/WORLD/PUZZLES) from this
   package into your GEOS WORLD folder, so the 40 .GEO files end
   up in WORLD\PUZZLES, for example WORLD\PUZZLES\GALAXIES.GEO.
   This replaces an existing installation (0.3 to 0.9) in the
   same folder; do not mix old and new files, and install
   one language only in WORLD\PUZZLES.
4. Start PC/GEOS, open World, then Puzzles, and double-click a
   game. Choose New to generate a puzzle or Open for a saved game.
5. If stale icons are shown, close and reopen the folder or
   restart GEOS.

The .GEO files are native PC/GEOS applications; do not run them at
a DOS prompt. No Python, Java or GTK is required. Do not replace
your GEOS.INI with test configuration files.

PLAYING

File: New, Open, Save, Restart, Game ID, Random Seed, About, Exit.
Edit: Undo, Redo, Solve.
Type: Presets, Custom, Preferences.
View: Full Screen.
Help: How to Play (F1).

F11: full screen on/off (maximised window, board grows with it)
Esc: leave full screen; in dialogs, close the dialog
F1: instructions
F3: exit (with save prompt when needed)
Ctrl+N / Ctrl+O / Ctrl+S / Ctrl+Shift+S: new / open / save / save as
Ctrl+Z / Ctrl+Y: undo / redo
Ctrl+Q: exit

The window can be resized and maximised freely; the board fits the
available area preserving its proportions. Full rules for all 40
games are under Help and in Handbuecher/English (German:
Handbuecher/Deutsch).

OVERSIZED PUZZLES (CRASH PROTECTION)

Very large custom boards or game IDs are refused with a message
instead of terminating the game and losing unsaved moves as 0.3
did. All presets remain playable. Large presets still need much
memory and generation time; if memory is short, choose a smaller
preset and close other applications.

SOURCE AND LICENCE

Source is in the repository (Source with the original engines,
PC/GEOS front end, text catalogues, icons and build scripts; see
Source/docs/BUILD.txt). The games are under the MIT licence
(LICENSE). PC/GEOS, the SDK and Open Watcom are separate products
and are not part of this package.
