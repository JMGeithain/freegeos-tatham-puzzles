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
    $text =~ s/\r//g;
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
    my $help_literal = quote_c($help);
    $help_literal =~ s/\n/ \\\n/g;
    write_text("$dir/gamecfg.h", '#define PUZZLE_TITLE '.quote_c($title)."\n".
        '#define PUZZLE_CATEGORY '.quote_c("Tatham$name")."\n".
        '#define PUZZLE_TOKEN '.quote_c($token)."\n".
        '#define PUZZLE_LANGUAGE '.quote_c($language)."\n".
        '#define PUZZLE_MAX_CELLS '.($size_caps{$name} ? $size_caps{$name}[0] : 1600)."\n".
        '#define PUZZLE_MAX_DIM '.($size_caps{$name} ? $size_caps{$name}[1] : 64)."\n".
        '#define PUZZLE_HELP '.$help_literal."\n");
        write_text("$dir/gametext.goh", '@visMoniker PuzzleTextMoniker = '.quote_c($title).";\n");
    copy("$root/icons/$name.goh", "$dir/gameicon.goh") or die $!;
    my $frontend = PuzzlesLocale::read_raw("$root/geos/puzzle.goc");
    $frontend = PuzzlesLocale::translate($frontend, $translations, 'puzzle') if $language eq 'de';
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
    my $gp = "name $geode.app\nlongname \"$title\"\ntype appl, process, single\n".
        "class PuzzleProcessClass\nappobj PuzzleApp\n".
        "export PuzzleApplicationClass\nexport PuzzlePrimaryClass\nexport PuzzleDialogClass\nexport PuzzleDocumentGroupClass\n".
        "tokenchars \"$token\"\ntokenid 0\n".
        "heapspace 16000\nstack 8000\nlibrary geos\nlibrary ui\nlibrary ansic\n".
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
    # Engine callback pointers use the GEOS movable-call trampoline.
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
