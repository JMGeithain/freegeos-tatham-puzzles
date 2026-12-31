#!/usr/bin/env perl
use strict;
use warnings;
use FindBin;
use File::Path qw(make_path);
use File::Copy qw(copy);
use Cwd qw(abs_path);
use JSON::PP;
use Encode qw(decode FB_CROAK);
use Getopt::Long qw(GetOptions);

my $root = abs_path("$FindBin::Bin/..");
my $work = abs_path("$root/..");
my $sdk = $ENV{GEOS_SDK} || "$work/sdk-research/sdk";
my $source = $ENV{GEOS_SOURCE} || "$work/sdk-research/pcgeos-src";
my $ow = $ENV{WATCOM} || "$work/sdk-research/ow";
my $tools = $ENV{GEOS_TOOLS} || "$work/sdk-research/bin";
my $language = 'en';
GetOptions('lang=s' => \$language) or die "Usage: build.pl [--lang en|de] [games]\n";
die "Unsupported language: $language\n" unless $language =~ /^(?:en|de)$/;
my $suffix = $language eq 'en' ? '' : "-$language";
my $out = "$root/build$suffix";
my $bin = "$root/bin$suffix";
require "$root/tools/localize.pl";
my $translations = {};
($translations) = PuzzlesLocale::dictionaries($root) if $language eq 'de';
make_path($out, $bin);

open my $catalog, '<', "$root/icons/catalog.tsv" or die $!;
<$catalog>;
my @games;
while (<$catalog>) {
    chomp;
    my ($name, $title, $geode, $token) = split /\t/;
    push @games, {name=>$name, title=>$title, geode=>$geode, token=>$token};
}
close $catalog;

# Groessenwache (0.4): je Spiel die groesste Feldgroesse, die die
# Oberflaeche noch zulaesst (Zellen, groesste Dimension; siehe
# EncodedParamsTooLarge in geos/puzzle.goc). Grundlage ist die
# Host-Messung aller Vorgaben (Erzeugung plus Loeser) und der
# Skalierung auf etwa die doppelte Zellenzahl: Wo das schon
# langsam war oder einzelne Speicheranforderungen in Richtung
# 32 KB gingen, bleibt die Grenze bei der groessten Vorgabe;
# wo es unproblematisch war, ist etwa die doppelte bis vierfache
# Zellenzahl erlaubt. Solo zaehlt in Blockdimensionen (3x3 ist
# ein 9x9-Brett, Jigsaw "9j" ebenfalls), Untangle in Punkten
# (quadriert gezaehlt, 2500 = 50 Punkte).
my %size_caps = (
    blackbox => [400, 20], bridges => [450, 21], cube => [64, 8],
    dominosa => [121, 11], fifteen => [256, 16], filling => [260, 20],
    flip => [100, 10], flood => [1024, 32], galaxies => [225, 15],
    guess => [64, 12], inertia => [640, 28], keen => [81, 9],
    lightup => [400, 20], loopy => [200, 16], magnets => [180, 14],
    map => [1500, 42], mines => [700, 36], mosaic => [2500, 50],
    net => [286, 18], netslide => [100, 10], palisade => [270, 18],
    pattern => [900, 30], pearl => [100, 12], pegs => [81, 9],
    range => [352, 23], rect => [361, 19], samegame => [1200, 40],
    signpost => [100, 10], singles => [289, 17], sixteen => [100, 10],
    slant => [240, 17], solo => [25, 9], tents => [225, 15],
    towers => [81, 9], tracks => [441, 21], twiddle => [144, 12],
    undead => [54, 9], unequal => [100, 10], unruly => [400, 20],
    untangle => [2500, 50],
);

my %allgames = map { $_->{name} => 1 } @games;
# Hilfe nur, wo groessere Erklaerungen noetig sind (0.11,
# Johannes: Die Kurzanleitung ersetzt die Hilfe; nur dort,
# wo es groessere Erklaerungen braucht, eine Hilfe
# vorsehen, die er in GeoWrite selbst baut). Massstab:
# Laenge/Komplexitaet der Anleitung. Solo (6043 Byte,
# Sudoku-Varianten), Bridges (5673, Inselregeln/Bruecken-
# zaehlung), Black Box (5583, Strahlengang), Mines (4629,
# viele Optionen), Undead (4456) und Unequal (4438,
# Sudoku-artig mit Ungleichungen) sind die laengsten;
# Loopy (3968) kommt wegen der vielen Gitterarten und
# Optionen dazu. Alle anderen erklaert die Kurzanleitung.
my %needs_help = map { $_ => 1 }
    qw(solo bridges blackbox mines undead unequal loopy);
my %wanted = map { $_ => 1 } @ARGV;
@games = grep { $wanted{$_->{name}} } @games if @ARGV;
die "No matching game names\n" unless @games;

sub write_text {
    my ($path, $text) = @_;
    open my $fh, '>:raw', $path or die "$path: $!";
    print {$fh} $text;
    close $fh or die "$path: $!";
}
sub quote_c {
    my ($text) = @_;
    return PuzzlesLocale::quote_c($text) if $language eq 'de';
    $text =~ s/\\/\\\\/g;
    $text =~ s/"/\\"/g;
    $text =~ s/\r/\\r/g;
    $text =~ s/\n/\\n"\n"/g;
    return '"'.$text.'"';
}
sub run_log {
    my ($log, @command) = @_;
    open my $fh, '>', $log or die "$log: $!";
    my $pid = fork();
    die "fork: $!" unless defined $pid;
    if (!$pid) {
        open STDOUT, '>&', $fh or die $!;
        open STDERR, '>&', $fh or die $!;
        exec @command;
        die "Cannot run $command[0]: $!";
    }
    close $fh;
    waitpid($pid, 0);
    my $status = $?;
    open my $read, '<', $log or die $!;
    my $text = do { local $/; <$read> };
    close $read;
    if ($status || $text =~ /(?:^Error\b|\berrors? found|Assertion Failed|Segmentation fault|ABNORMAL TERMINATION)/m) {
        print STDERR $text;
        die "Build failed; see $log\n";
    }
}
sub compile_c {
    my ($name, $file, $obj, $extra) = @_;
    if ($language eq 'de' && $file =~ m{\Q$root/geos/\E}) {
        my $localized = "$out/geos-src/$name.c";
        PuzzlesLocale::write_raw($localized,
            PuzzlesLocale::translate(PuzzlesLocale::read_raw($file), $translations, $name));
        $file = $localized;
    }
    my @opaque = qw(game_params game_state game_ui game_drawstate frontend midend blitter document random_state drawing psdata DSF tdq tree234_Tag node234_Tag tree234 node234 vector penrose_legacy_state PenroseTriangle Spectre Point Coord);
    my $tag = $name;
    $tag =~ s/\W/_/g;
    my @flags = ('-q','-za99','-D__GEOS__','-D__WATCOM__','-DNO_STDINT_H','-DNO_TGMATH_H',
        '-w2','-fpc','-zu','-of','-of+','-ol','-ol+','-s','-ecc','-zp1','-ei','-zdp','-d2','-hc','-ml',
        map { "-D$_=${_}_pzlocal_$tag" } @opaque);
    push @flags, "-nt".uc($tag)."CODE", "-i=$root/geos/include", "-i=$root/upstream", "-i=$root/geos",
        "-i=$extra", "-i=$sdk/CInclude", "-i=$source/CInclude", "-i=$sdk/CInclude/Ansi", "-i=$ow/h";
    run_log("$obj.log", "$ow/binl64/wcc", @flags, "-fo=$obj", $file);
}

# Build the portable engines using the same native compiler configuration.
$ENV{GEOS_SDK} = $sdk;
$ENV{WATCOM} = $ow;
$ENV{PUZZLES_LANGUAGE} = $language;
$ENV{PUZZLES_BUILD_OUT} = $out;
run_log("$out/engine-build.log", $^X, "$root/geos/build-engine.pl");
for my $name (qw(draw save errors)) {
    compile_c($name, "$root/geos/$name.c", "$out/$name.obj", $out);
}

my @objects = glob "$out/engine/*.obj";
push @objects, map { "$out/$_.obj" } qw(draw save errors);
open my $index, '-|', $^X, "$root/geos/object-info.pl", @objects or die $!;
my $metadata = decode_json(do { local $/; <$index> });
close $index or die "object-info failed";
my %providers;
for my $path (sort keys %$metadata) {
    (my $name = $path) =~ s{.*/}{};
    $name =~ s/\.obj$//;
    next if $allgames{$name};
    for my $symbol (@{$metadata->{$path}{exports}}) {
        $providers{$symbol} = $path unless exists $providers{$symbol};
    }
}

for my $game (@games) {
    my ($name, $title, $geode, $token) = @{$game}{qw(name title geode token)};
    my $dir = "$out/$name";
    make_path($dir);
    my $help = 'See the included manual for this game.';
    my $helpdir = $language eq 'de' ? 'games-de' : 'games';
    if (open my $hf, '<:raw', "$root/docs/$helpdir/$name.txt") {
        $help = do { local $/; <$hf> };
        close $hf;
        $help = decode('UTF-8', $help, FB_CROAK) if $language eq 'de';
    } elsif ($language eq 'de') {
        die "Missing German help: $name\n";
    }
    # GEOS-Text kennt \r als Absatzende; \n wuerde im Hilfefenster
    # spurlos verschwinden und Saetze aneinanderkleben lassen
    # (Johannes' Befund "Hilfe zu eng"). Einfache Zeilenumbrueche
    # werden Leerzeichen, Absatzgrenzen bleiben Absaetze.
    $help =~ s/\r\n/\n/g;
    $help =~ s/\n\n+/\x01/g;
    $help =~ s/\n/ /g;
    $help =~ s/\x01/\r\r/g;
    # Kurzanleitung (0.11): Startbildschirm wie bei Snake/Vier.
    # Inhalt sind die ersten Absaetze der Anleitung bis zur
    # Ueberschrift "Bedienung"/"Controls" (Titelzeilen davor
    # fallen weg, der Spielname steht schon im Dialog), dazu
    # ein Schlusssatz mit den Menuewegen. \r ist Absatzende.
    my $quick = $help;
    $quick =~ s/\r\r(?:Parameter|Parameters)\r\r.*//s;
    my @qparas = split /\r\r/, $quick;
    shift @qparas while @qparas && $qparas[0] !~ /[.!?]\s/ && length($qparas[0]) < 80;
    $quick = join("\r\r", @qparas);
    $quick = substr($quick, 0, 2400) if length($quick) > 2400;
    $quick .= $language eq 'de'
        ? "\r\rMen\x{fc}s: Spiel (Neu, Kurzanleitung, Info), "
          . "Typ (Vorgaben, Benutzerdefiniert), Optionen "
          . "(Einstellungen, Vollbild F11), Kurzanleitung (F1). "
          . "ESC oder OK schlie\x{df}t dieses Fenster."
        : "\r\rMenus: Game (New, Quick Start, About), "
          . "Type (Presets, Custom), Options (Preferences, "
          . "Full Screen F11), Quick Start (F1). Esc or OK closes "
          . "this window.";
    my $quick_literal = quote_c($quick);
    $quick_literal =~ s/\n/ \\\n/g;
    my $help_literal = quote_c($help);
    $help_literal =~ s/\n/ \\\n/g;
    # Diagnose-Fassung (nur auf ausdruecklichen Wunsch ueber
    # die Umgebungsvariable): dieselbe Codebasis, aber das
    # Frontend zeigt im "Neu"-Pfad Pruefmarken in der
    # Statuszeile (siehe geos/puzzle.goc, PUZZLE_DIAGNOSE).
    # Normaler Bau setzt das Define nicht.
    my $diag = $ENV{PUZZLES_DIAGNOSE} ? "#define PUZZLE_DIAGNOSE 1\n" : '';
    # Infobox 0.10: Titel und Menuepunkt heissen "Info ueber
    # <Spiel>" (englisch "About <Spiel>"), wie Johannes es
    # verlangt hat; der Infotext mit Herkunft, Lizenz und
    # Kurzanleitung steht als PUZZLE_ABOUT_TEXT in gamecfg.h
    # und wird in ein Textobjekt mit Rollbalken eingesetzt
    # (siehe geos/puzzle.goc). \r ist das Absatzende im
    # GEOS-Text. Umlaute als \x{..}, damit quote_c sie in die
    # GEOS-Zeichen umwandelt. Hotkey deutsch 'n' (iNfo), weil
    # 'I' im Datei-Menue schon die Spiel-ID hat.
    my $about_title = $language eq 'de' ? "Info \x{fc}ber $title" : "About $title";
    my $about_hotkey = $language eq 'de' ? 'e' : 'A';
    # Infobox 0.13 entschlackt (Johannes am 22. Dezember
    # 2026: "In dem Info ueber sind zu viele Infos, die
    # dort unnoetig sind und noch entfernt werden
    # koennen"). Bleibt nur das Noetige: Sammlung,
    # Original von Simon Tatham, PC/GEOS-Fassung von
    # Daniel Nesbitt, MIT-Lizenz kurz. Weg: URL,
    # Originalversionsnummer, Vollbild-/Groessenwache-
    # Hinweise und der Kurzanleitungstext. Spielname,
    # Version und JME-Logo stehen schon ueber dem Text.
    # 0.14.1: Johannes' einheitliche KI-Zeile aller Apps
    # (28.12.2026) als eigener Absatz am Ende; Herkunfts- und
    # Lizenz-Credit darueber unveraendert, Infobox bleibt
    # entschlackt. Eine gemeinsame Quelle fuer alle 40 Spiele.
    # 0.14.3: Info-Fenster wie Skat (Johannes, 30.12.2026:
    # "nicht mit diesen Scrollbalken am Rand") - zentrierte
    # Textzeilen als GenGlyph statt Textfeld mit Rollbalken.
    # Die Zeilen stehen als Moniker in gametext.goh.
    my @about_lines = $language eq 'de'
        ? ("Simon Tathams Portable Puzzle Collection",
           "Originalr\x{e4}tsel von Simon Tatham und Mitwirkenden",
           "PC/GEOS-Fassung von Daniel Nesbitt",
           "MIT-Lizenz",
           "Programmiert mit Hilfe von KI (Muse, ChatGPT und Claude)")
        : ("Simon Tatham's Portable Puzzle Collection",
           "Original puzzles by Simon Tatham and contributors",
           "PC/GEOS edition by Daniel Nesbitt",
           "MIT licence",
           "Programmed with the help of AI (Muse, ChatGPT and Claude)");
    write_text("$dir/gamecfg.h", $diag.
        '#define PUZZLE_TITLE '.quote_c($title)."\n".
        '#define PUZZLE_CATEGORY '.quote_c("Tatham$name")."\n".
        '#define PUZZLE_TOKEN '.quote_c($token)."\n".
        '#define PUZZLE_LANGUAGE '.quote_c($language)."\n".
        '#define PUZZLE_MAX_CELLS '.($size_caps{$name} ? $size_caps{$name}[0] : 1600)."\n".
        '#define PUZZLE_MAX_DIM '.($size_caps{$name} ? $size_caps{$name}[1] : 64)."\n".
        '#define PUZZLE_NEEDS_HELP '.($needs_help{$name} ? 1 : 0)."\n".
        '#define PUZZLE_HELPFILE '.quote_c($title)."\n".
        '#define PUZZLE_QUICK '.$quick_literal."\n");
        # Hilfe-Datei nur bei den sieben Spielen mit
        # vorgesehener GeoWrite-Hilfe (0.12, siehe
        # geos/puzzle.goc): sonst kein Fragezeichen in
        # Neu/Oeffnen-Box und Dateidialogen.
        write_text("$dir/gametext.goh",
            '@visMoniker PuzzleTextMoniker = '.quote_c($title).";\n".
            '@visMoniker PuzzleAboutTitleMoniker = '.quote_c($about_title).";\n".
            '@visMoniker PuzzleAboutMenuMoniker = \''.$about_hotkey.'\', '.
            quote_c($about_title).";\n".
            join('', map { '@visMoniker PuzzleAboutLine'.($_+1).
                'Moniker = '.quote_c($about_lines[$_]).";\n" }
                0..$#about_lines));
    copy("$root/icons/$name.goh", "$dir/gameicon.goh") or die $!;
    my $frontend = PuzzlesLocale::read_raw("$root/geos/puzzle.goc");
    $frontend = PuzzlesLocale::translate($frontend, $translations, 'puzzle') if $language eq 'de';
    # Hotkey fuer "Oeffnen" ist deutsch das f (0.12).
    $frontend =~ s/'O', "\\205ffnen"/'f', "\\205ffnen"/ if $language eq 'de';
    # Hilfe-Datei nur bei den sieben Hilfe-Spielen (0.12):
    # Zeile sonst entfernen, damit Neu/Oeffnen-Box und
    # Dateidialoge kein Fragezeichen zeigen.
    $frontend =~ s/^\s*ATTR_GEN_HELP_FILE\s*=.*\n//m
        unless $needs_help{$name};
    # Hilfeknopf oben rechts nur bei den sieben Hilfe-
    # Spielen (0.13, Johannes am 22. Dezember 2026: "Bei
    # Solo fehlt der Hilfeknopf im Hauptspielfeld oben
    # rechts. bei Bridges und Black Box und bei Mines und
    # Undead und Unequal bei Loopy auch."). Ohne den
    # HINT_PRIMARY_NO_HELP_BUTTON setzt die Oberflaeche
    # ihren echten Hilfe-Knopf (Fragezeichen) oben rechts
    # ins Hauptfenster; er oeffnet die eingetragene
    # Hilfedatei (ATTR_GEN_HELP_FILE), also dieselbe
    # Hilfe wie Spiel > Hilfe und F1, bis zum GeoWrite-
    # Bau mit der ehrlichen HP-01-Meldung. Bei den
    # anderen 33 bleibt der Hint und damit kein Knopf.
    $frontend =~ s/^\s*HINT_PRIMARY_NO_HELP_BUTTON;\n//m
        if $needs_help{$name};
    # Umgekehrt der Hilfe-Kontext (0.13): Er loest den
    # Hilfeknopf der Oberflaeche aus und steht deshalb
    # nur bei den sieben Hilfe-Spielen; bei den anderen
    # 33 Zeile entfernen, damit kein Knopf erscheint.
    $frontend =~ s/^\s*ATTR_GEN_HELP_CONTEXT\s*=.*\n//m
        unless $needs_help{$name};
    write_text("$dir/puzzle.goc", $frontend);
    run_log("$dir/goc.log", "$tools/goc", '-cw', '-D__GEOS__', "-I$root/geos/include", "-I$root/upstream",
        "-I$root/geos", "-I$dir", "-I$sdk/CInclude", "-I$sdk/CInclude/Ansi", '-w', '-l',
        '-o', "$dir/puzzle.c", "$dir/puzzle.goc");
    compile_c('puzzle', "$dir/puzzle.c", "$dir/puzzle.obj", $dir);
    open my $uiindex, '-|', $^X, "$root/geos/object-info.pl", "$dir/puzzle.obj" or die $!;
    my $ui = decode_json(do { local $/; <$uiindex> });
    close $uiindex;
    @{$metadata}{keys %$ui} = values %$ui;
    my %selected = map { $_=>1 } ("$dir/puzzle.obj", "$out/engine/$name.obj", map { "$out/$_.obj" } qw(draw save errors));
    my $changed = 1;
    while ($changed) {
        $changed = 0;
        my %defined;
        for my $path (keys %selected) {
            $defined{$_}=1 for @{$metadata->{$path}{exports}};
        }
        for my $path (keys %selected) {
            for my $symbol (@{$metadata->{$path}{imports}}) {
                next if $defined{$symbol};
                if (my $provider = $providers{$symbol}) {
                    unless ($selected{$provider}) { $selected{$provider}=1; $changed=1; }
                }
            }
        }
    }
    my @selected = ("$dir/puzzle.obj", sort grep { $_ ne "$dir/puzzle.obj" } keys %selected);
    # 0.9: "library math" ausdruecklich deklarieren wie alle
    # Referenz-Apps (WatcomCFloat, GeoCalc, GrafCalc). Bisher
    # kam die Mathe-Library nur transitiv ueber watcomc/ansic
    # dazu (Glue-Auto-Link); der Float-Stapel pro Thread
    # (FloatInit) haengt aber an der Benachrichtigung der
    # math-Library. Johannes' KR-09 bei "Diag 5b1: vor
    # Farben" passt mechanisch zu einem fehlenden
    # FP-Stapel-Handle (FloatEnter -> MemLock). Ob das die
    # Ursache ist, ist unbewiesen; sein Retest entscheidet.
    # Speicheranmeldung 0.14 (Johannes am 22. Dezember 2026:
    # KR-16 "Hauptspeicher unterhalb 640 K ist voll", wenn er
    # Bridges, Black Box, Mines und GeoWecker gleichzeitig
    # startet). Hauptfehler bis 0.13: Hier stand
    # "heapspace 16000" ohne k. Glue/Kernel lesen die Zahl
    # ohne k als Paragraphen (16-Byte-Einheiten), also
    # 16000 x 16 = 256000 Byte = 250 K Anmeldung je Spiel,
    # obwohl ein Spiel wirklich nur etwa 45-72 KB resident
    # braucht. Drei Spiele melden damit schon 750 K an und
    # sprengen die 640-K-Grenze, egal wie viel RAM eingebaut
    # ist; in Basebox gingen nur 3-4 Spiele gleichzeitig.
    # Der Wert stammte aus Daniel Nesbitts 0.3. Jetzt mit k
    # (Kilobyte): 64k fuer alle Spiele, 96k fuer Loopy,
    # Mines und Pearl, deren feste HAT-Tabellen allein
    # 17368 Byte belegen. Snake/Vier melden gar nichts an
    # (Standard 160 K), Sokoban 60k, Taipei 46k; 64k/96k
    # liegt also im ueblichen Rahmen und ueber dem
    # gemessenen Resident-Bedarf.
    # Stapel 0.14: 24000 Byte war eine unbewiesene
    # 0.5-Haertung. Tiefste Rekursion: Range etwa 10-13 KB,
    # Filling etwa 6-8 KB, Solo etwa 3,9 KB, groesste
    # lokale Puffer 512 Byte; das Original mit 8000 war zu
    # knapp. Darum 16000 fuer alle, 20000 fuer Filling und
    # Range mit der tiefsten Rekursion. Der Stapel liegt in
    # der DGROUP und zaehlt zur Anmeldung dazu, 8000 Byte
    # weniger je Spiel helfen beim Mehrfachstart direkt.
    # 0.14.5: Anmeldung bleibt 64k/96k. Ein Versuch mit
    # 48k/72k endete in Basebox beim zweiten Spiel mit
    # KR-05 - die Anmeldung ist offenbar keine reine
    # Zulassungszahl, sondern wird gebraucht. Gespart
    # wird stattdessen an DGROUP (Stapel, editBuffer),
    # Arenen und Zugverlauf.
    my $heapspace = ($name =~ /^(?:loopy|mines|pearl)$/) ? '96k' : '64k';
    # 0.14.5: Stapel 12000 statt 16000 (Johannes 31.12.2026:
    # KR-16 beim vierten Spiel gleichzeitig). Gemessene
    # Rekursionstiefe der meisten Spiele liegt unter 6 KB,
    # Solo etwa 3,9 KB; 12000 laesst reichlich Reserve und
    # spart 4000 Byte DGROUP je offenem Spiel. Filling und
    # Range behalten 20000 (tiefste Rekursion).
    my $stack = ($name =~ /^(?:filling|range)$/) ? 20000 : 12000;
    my $gp = "name $geode.app\nlongname \"$title\"\ntype appl, process, single\n".
        "class PuzzleProcessClass\nappobj PuzzleApp\n".
        "export PuzzleApplicationClass\nexport PuzzlePrimaryClass\nexport PuzzleDialogClass\nexport PuzzleDocumentGroupClass\nexport PuzzleDocumentControlClass\n".
        "tokenchars \"$token\"\ntokenid 0\n".
        "heapspace $heapspace\nstack $stack\nlibrary geos\nlibrary ui\nlibrary ansic\nlibrary math\n".
        "resource AppResource ui-object\nresource Interface ui-object\nresource DocumentUI object\n".
        "resource Dialogs ui-object\nresource IconResource data read-only shared\n";
    my (%segments, %far_data);
    for my $path (@selected) {
        my %code_names;
        for my $segment (@{$metadata->{$path}{segments}}) {
            next unless $segment->{bytes};
            if ($segment->{class} eq 'FAR_DATA') {
                $far_data{$segment->{name}} = 1;
                next;
            }
            next unless $segment->{class} eq 'CODE';
            die "GEOS/Glue requires distinct code_seg names: $path repeats $segment->{name}\n"
                if $code_names{$segment->{name}}++;
            next if $segment->{name} =~ /^_BOGUS/;
            $segments{$segment->{name}} = 1;
        }
    }
    # 0.7: Code-Ressourcen wieder beweglich wie im Original
    # (Daniel Nesbitts 0.3), das "fixed" aus 0.6 wird
    # zurueckgenommen. Die 0.6-Annahme war falsch: Direkte
    # Far-Aufrufe zwischen den Code-Ressourcen sind in der
    # .geo-Datei als GRT_CALL-Relocationen (Info-Byte 0x24,
    # GRS_RESOURCE + GRT_CALL) eingetragen - bei Fifteen
    # 471 Stueck in 0.3. Der Kernel ersetzt sie beim Laden
    # durch ein INT-Trampolin, das die Zielressource laedt
    # und sperrt, bevor der Aufruf weitergeht; Rueckspruenge
    # laufen ebenfalls ueber den Kernel. Beweglicher,
    # verwerfbarer Code ist damit auch fuer direkte Aufrufe
    # korrekt verdrahtet, und Funktionszeiger gehen ohnehin
    # ueber ProcCallFixedOrMovable (geos/calls.h). So machen
    # es auch echte GEOS-Programme wie Sokoban oder der
    # PDFViewer: beweglicher Code, "fixed" nur fuer kleine
    # residente Teile.
    # "fixed" war dagegen teuer: Bei Fifteen stieg die
    # Fixed-Summe von 7.248 auf 111.684 Byte, 104.468 Byte
    # Code waren sofort resident und nie verwerfbar. Folge
    # (in Basebox nachgewiesen): Eine zweite Tatham-App
    # liess sich bei keiner Speichergroesse (1-16 MB) neben
    # einer offenen oeffnen (FM-33), GeoWrite mit
    # beweglichem Code dagegen schon. Alle uebrigen
    # 0.6-Haertungen (kein Doppel-Erzeugen, verspaetetes
    # Einpassen, kein verschachteltes Zeichnen, Blitter,
    # Arena-Ausrichtung, Status-Laengenbegrenzung) bleiben.
    # Die Absturzursache bei Johannes bleibt unbewiesen;
    # sein Retest entscheidet.
    $gp .= "resource $_ code read-only shared\n" for sort keys %segments;
    $gp .= "resource $_ data fixed read-only shared\n" for sort keys %far_data;
    write_text("$dir/$name.gp", $gp);
    unlink "$bin/$geode.geo";
    run_log("$dir/glue.log", "$tools/glue", '-m', "-L$sdk/Installed/Include", '-Og', "$dir/$name.gp",
        '-o', "$bin/$geode.geo", @selected);
    die "No executable produced for $name\n" unless -s "$bin/$geode.geo";
    open my $lf, '<', "$dir/glue.log" or die $!;
    my $link_report = do { local $/; <$lf> }; close $lf;
    my ($dgroup) = $link_report =~ /^dgroup\s+(\d+)/m;
    my ($uninit) = $link_report =~ /Uninitialized data\/stack: (\d+) bytes/;
    die "No DGROUP size report for $name\n" unless defined $dgroup && defined $uninit;
    if ($dgroup + $uninit > 65535) {
        unlink "$bin/$geode.geo";
        die "DGROUP overflow in $name: $dgroup + $uninit > 65535 bytes\n";
    }
    print "$title: $bin/$geode.geo\n";
}
