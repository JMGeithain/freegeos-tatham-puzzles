Simon Tatham's Portable Puzzle Collection for PC/GEOS
Version 0.4

Original puzzles by Simon Tatham and contributors (MIT licence).
PC/GEOS edition 0.3 by Daniel Nesbitt; version 0.4 adds full screen
(F11), protection against crashes from oversized puzzles, system
fonts on the board, and Esc in all dialogs. See CHANGELOG.md.

INSTALLATION

1. Exit PC/GEOS before replacing existing application files.
2. Install one language only: Deutsch or English. Both editions
   share the same identities and saved games.
3. Copy Deutsch/WORLD/PUZZLES (or English/WORLD/PUZZLES) from this
   package into your GEOS WORLD folder, so the 40 .GEO files end
   up in WORLD\PUZZLES, for example WORLD\PUZZLES\GALAXIES.GEO.
   This replaces a 0.3 installation in the same folder; do not
   mix old and new files.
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
