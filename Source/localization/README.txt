English and German native builds

Build from the extracted Source directory:

    perl tools/build.pl --lang en
    perl tools/build.pl --lang de

Selected game names may follow the language option. English applications
and intermediates use bin/ and build/. German applications and intermediates
use bin-de/ and build-de/. The canonical sources remain unchanged. Generated
German engine files are in build-de/engine-src; each generated native front
end is build-de/GAME/puzzle.goc.

The two languages are alternative installations of the same applications.
Install one language in a given GEOS installation. The permanent geode names,
tokens, game identifiers, move encodings and preference keywords are shared,
so saved games and settings can be used with either language.

The German build translates the application menus, dialogs, instructions,
configuration fields, choice labels, presets, status text and error messages.
Author-assigned game names and the established Jigsaw variant name remain
proper names. Standard document controls and system dialogs use the language
of the installed PC/GEOS UI, as other native applications do.

The reviewed catalogs contain exact decoded C/GOC display strings. The
translator changes matching string literals in generated copies, never
arbitrary substrings or incoming game IDs. It skips comments and protects
the canonical name in the game descriptor. Difficulty and shape names made
by #title macros receive separate German string macros; #lower encodings
and enum identifiers are unchanged. Black Box's error-count suffix is
empty in German because Fehler has the same singular and plural form.
The few module-qualified keys, such as bridges::easy, apply only in that
reviewed module; an identical protocol or diagnostic word elsewhere remains
unchanged.

German help files in docs/games-de are UTF-8 documents. Generated C/GOC
strings use the native single-byte GEOS character set from SDK char.h,
written as octal escapes. Application code does not contain UTF-8 strings.
No runtime translator, additional memory handles or external dictionaries
are needed by the installed games.

Every candidate in the two backend inventories and shared inventory is
translated or has an explicit unchanged reason. These exceptions cover
protocol fields, code-resource names, proper names, diagnostics, standalone
test programs and unused export formats. New display strings must be added
to a reviewed catalog before the coverage check passes.

Run the small reproducible check with:

    perl tests/check-localization.pl

It checks current-source coverage, GEOS umlaut bytes, exact printf argument
formats, choice separators/counts, canonical game names, preference keyword
invariance, macro-generated labels and German menu mnemonics. Native menu
and dialog execution checks are separate; source/catalog checks alone do
not establish that a user can open or use a dialog.
