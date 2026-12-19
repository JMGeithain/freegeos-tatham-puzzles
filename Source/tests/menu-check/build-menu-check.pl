#!/usr/bin/env perl
use strict;
use warnings;
use FindBin;
use Cwd qw(abs_path);
use File::Path qw(make_path);
use File::Copy qw(copy);
use Getopt::Long qw(GetOptions);
use JSON::PP;

my ($language, $chain, $probe, $diagnostic, $replay_path, $float_check) = ('en', 0, 0, 0, '', 0);
GetOptions('lang=s' => \$language, 'chain' => \$chain, 'probe' => \$probe,
    'diagnostic' => \$diagnostic, 'replay-id=s' => \$replay_path,
    'float-check' => \$float_check)
    or die "Usage: $0 [--lang en|de] [--chain] [--probe] [games]\n";
die "Language must be en or de\n" unless $language =~ /^(en|de)$/;
die "--float-check requires --diagnostic\n" if $float_check && !$diagnostic;
my $root = abs_path("$FindBin::Bin/../..");
my $work = abs_path("$root/..");
my $sdk = $ENV{GEOS_SDK} || "$work/sdk-research/sdk";
my $source = $ENV{GEOS_SOURCE} || "$work/sdk-research/pcgeos-src";
my $ow = $ENV{WATCOM} || "$work/sdk-research/ow";
my $tools = $ENV{GEOS_TOOLS} || "$work/sdk-research/bin";
my $build = "$root/" . ($language eq 'en' ? 'build' : 'build-de');
my $out = "$FindBin::Bin/" . ($diagnostic ? 'build-diag-' : 'build-') . $language;
my $bin = "$FindBin::Bin/" . ($diagnostic ? 'bin-diag-' : 'bin-') . $language;
make_path($out, $bin);

sub readfile { my ($p) = @_; open my $f, '<:raw', $p or die "$p: $!"; local $/; return <$f>; }
sub writefile { my ($p, $t) = @_; open my $f, '>:raw', $p or die "$p: $!"; print {$f} $t; close $f or die $!; }
sub run {
    my ($log, @cmd) = @_;
    my $pid = fork(); defined($pid) or die $!;
    if (!$pid) { open STDOUT, '>', $log or die $!; open STDERR, '>&', STDOUT; exec @cmd; die $!; }
    waitpid($pid, 0); my $status = $?; my $t = readfile($log);
    die "$log\n$t" if $status || $t =~ /(?:^Error\b|errors? found|Assertion Failed|ABNORMAL TERMINATION)/m;
}

# Keep the regression controller's long report descriptions out of fixed
# DGROUP. Each generated optr is dereferenced only while its block is locked.
sub movable_reports {
    my ($text) = @_;
    my (@changes, @literals, %literal_index);
    while ($text =~ /\b(MCCheck|MCWait|MCReport)\s*\(/g) {
        my ($function, $start, $open) = ($1, $-[0], $+[0] - 1);
        my ($depth, $quote, $comma, $at) = (1, '', undef, $open + 1);
        for (; $at < length($text); $at++) {
            my $char = substr($text, $at, 1);
            if ($quote) {
                if ($char eq '\\') { $at++; next; }
                $quote = '' if $char eq $quote;
                next;
            }
            if ($char eq '"' || $char eq "'") { $quote = $char; next; }
            if ($char eq '(') { $depth++; next; }
            if ($char eq ')') { last unless --$depth; next; }
            $comma = $at if $char eq ',' && $depth == 1;
        }
        die "Unbalanced $function call\n" if $depth;
        my $argument = $function eq 'MCReport' ? $open + 1 :
            defined($comma) ? $comma + 1 : next;
        my $tail = substr($text, $argument, $at - $argument);
        next unless $tail =~ /\A\s*("(?:\\.|[^"\\])*")\s*\z/s;
        my $literal = $1;
        my $index = $literal_index{$literal};
        if (!defined($index)) {
            $index = @literals; $literal_index{$literal} = $index;
            push @literals, $literal;
        }
        my $name = sprintf('MCString%03d', $index);
        my $head = substr($text, $open + 1, $argument - $open - 1);
        push @changes, [$start, $at - $start + 1,
            $function . 'R(' . $head . " \@$name)"];
        pos($text) = $at + 1;
    }
    for my $change (reverse @changes) {
        substr($text, $change->[0], $change->[1], $change->[2]);
    }
    my $chunks = "\@start MenuCheckStrings, data;\n";
    for my $index (0..$#literals) {
        $chunks .= sprintf('\@chunk char MCString%03d[] = %s;', $index, $literals[$index]) . "\n";
    }
    $chunks =~ s/^\\@/\@/mg;
    $chunks .= "\@end MenuCheckStrings;\n";
    return $chunks . $text;
}

open my $catalog, '<', "$root/icons/catalog.tsv" or die $!;
<$catalog>; my @games;
while (<$catalog>) { chomp; push @games, [split /\t/]; }
close $catalog;
my %wanted = map { $_ => 1 } @ARGV;
my %known = map { $_->[0] => 1 } @games;
die "Unknown game: $_\n" for grep { !$known{$_} } @ARGV;
my @selected = grep { !@ARGV || $wanted{$games[$_][0]} } 0..$#games;
die "--replay-id requires --diagnostic --probe inertia\n" if $replay_path &&
    (!$diagnostic || !$probe || @selected != 1 || $games[$selected[0]][0] ne 'inertia');
my $replay_id = $replay_path ? readfile($replay_path) : '';
$replay_id =~ s/[\r\n]+\z//;
die "Replay ID must be a single ASCII game ID\n" if $replay_id =~ /[^\x20-\x7e]/;
$replay_id =~ s/([\\"])/\\$1/g;
my %position; @position{@selected} = 0..$#selected;
my @opaque = qw(game_params game_state game_ui game_drawstate frontend midend
    blitter document random_state drawing psdata DSF tdq tree234_Tag node234_Tag
    tree234 node234 vector penrose_legacy_state PenroseTriangle Spectre Point Coord);
my $suffix = $language eq 'en' ? 'mc' : 'md';
my $production = "$root/geos/puzzle.goc";
my $midendSource = "$build/engine-src/midend.c";
$midendSource = "$root/upstream/midend.c" if !-f $midendSource && $language eq 'en';
writefile("$out/midend-profile.c", readfile($midendSource) . "\n" . readfile("$FindBin::Bin/midend-query.inc"));
run("$out/midend-profile.log", "$ow/binl64/wcc", '-q', '-za99', '-D__GEOS__', '-D__WATCOM__', '-DNO_STDINT_H', '-DNO_TGMATH_H', '-w2', '-fpc', '-zu', '-of', '-of+', '-ol', '-ol+', '-s', '-ecc', '-zp1', '-ei', '-zdp', '-d2', '-hc', '-ml', '-ntMIDENDCODE', (map { "-D$_=${_}_mcprofile" } @opaque), "-i=$root/geos/include", "-i=$root/upstream", "-i=$root/geos", "-i=$FindBin::Bin", "-i=$sdk/CInclude", "-i=$sdk/CInclude/Ansi", "-i=$ow/h", "-fo=$out/midend-profile.obj", "$out/midend-profile.c");

for my $index (@selected) {
    my ($game, $title, $geode, $token) = @{$games[$index]};
    my $dir = "$out/$game"; make_path($dir);
    my $name = sprintf('%s%02d', $suffix, $index);
    my $pos = $position{$index};
    my $next = $chain && $pos < $#selected ?
        "Menu check $games[$selected[$pos+1]][0] $language" : '';
    my $prev = $chain && $pos > 0 ?
        sprintf('%s%02d    ', $suffix, $selected[$pos-1]) : '';
    my $gocpath = "$build/$game/puzzle.goc";
    $gocpath = $production if !-f $gocpath && $language eq 'en';
    my $goc = readfile($gocpath);
    if ($diagnostic && $game eq 'inertia') {
        my $backend = readfile(-f "$build/engine-src/inertia.c" ?
            "$build/engine-src/inertia.c" : "$root/upstream/inertia.c");
        $backend =~ s/(#include "puzzles.h")/$1\nextern void _pascal MenuInertiaGraph(int n, int nedges, long maxPacked);/
            or die "Inertia graph declaration injection failed\n";
        $backend =~ s/(    edgei\[n\] = nedges;)/$1\n    {\n        long maxPacked, packed;\n        maxPacked = 0;\n        for (i = j = 0; i < nedges; i++) {\n            while (j+1 < n \&\& i >= edgei[j+1]) j++;\n            packed = (long)edges[i] * n + j;\n            if (packed > maxPacked) maxPacked = packed;\n        }\n        MenuInertiaGraph(n, nedges, maxPacked);\n    }/
            or die "Inertia graph call injection failed\n";
        writefile("$dir/inertia-profile.c", $backend);
        run("$dir/inertia-profile.log", "$ow/binl64/wcc", '-q', '-za99', '-D__GEOS__', '-D__WATCOM__', '-DNO_STDINT_H', '-DNO_TGMATH_H', '-w2', '-fpc', '-zu', '-of', '-of+', '-ol', '-ol+', '-s', '-ecc', '-zp1', '-ei', '-zdp', '-d2', '-hc', '-ml', '-ntINERTIACODE', (map { "-D$_=${_}_inertia" } @opaque), "-i=$root/geos/include", "-i=$root/upstream", "-i=$root/geos", "-i=$sdk/CInclude", "-i=$sdk/CInclude/Ansi", "-i=$ow/h", "-fo=$dir/inertia-profile.obj", "$dir/inertia-profile.c");
    }
    $goc =~ s/\@class PuzzleProcessClass, GenProcessClass;/\@class PuzzleProcessClass, GenProcessClass;\n\@message void MSG_MCHECK_QUERY(word request);\n\@message void MSG_MCHECK_INPUT(word kind);\n\@message void MSG_MCHECK_PREPARE_CUSTOM();\n\@message void MSG_MCHECK_PREPARE_PRESET(word selection);/
        or die "Process test declaration injection failed\n";
    $goc =~ s/(\@object (?:GenPrimaryClass|PuzzlePrimaryClass) PuzzlePrimary = \{)/$1\n    HINT_DISPLAY_NOT_MAXIMIZED_ON_STARTUP;/
        or die "Primary test hint injection failed\n";
    $goc =~ s/(\@include "gamecfg.h")/$1\nstatic void _pascal MCProcessDetach(void);\nstatic void _pascal MCReport(const char *text);/
        or die "Detach declaration injection failed\n";
    if ($diagnostic) {
        $goc =~ s/(static void _pascal MCReport\(const char \*text\);)/$1\nstatic void _pascal MCDiagSolveStart(void);\nstatic void _pascal MCDiagSolveResult(const char *error);/
            or die "Solve diagnostic declaration injection failed\n";
        $goc =~ s/(    error = midend_solve\(fe\.me\);)/    MCDiagSolveStart();\n$1\n    MCDiagSolveResult(error);/
            or die "Solve diagnostic call injection failed\n";
    }
    $goc =~ s/(\@method PuzzleProcessClass, MSG_GEN_PROCESS_CLOSE_APPLICATION\s*\{\n)/$1    MCProcessDetach();\n/
        or die "Detach callback injection failed\n";
    $goc =~ s{(\@method PuzzleProcessClass, MSG_PZ_CFG_CANCEL\s*\{\n)(.*?)(\n\})}{$1 . "    MCReport(\"TRACE process config Cancel begin\");\n" . $2 . "\n    MCReport(\"TRACE process config Cancel end\");" . $3}es
        or die "Configuration cancellation trace injection failed\n";
    for my $function (qw(ShowConfigField OpenConfig)) {
        $goc =~ s{(static void _pascal \Q$function\E\([^\n]*\)\n\{)(.*?)(\n\})}{
            my ($head, $body, $tail) = ($1, $2, $3);
            $body =~ s{(\n[ \t]*)\@call\s+(\w+)::(\w+)}{$1 . 'MCReport("TRACE ' . $function . ' before ' . $2 . ' ' . $3 . '");' . $1 . '@call ' . $2 . '::' . $3}ge;
            $head . $body . "\n    MCReport(\"TRACE $function end\");" . $tail;
        }es or die "Config trace injection failed: $function\n";
    }
    writefile("$dir/menucheckstrings.inc", movable_reports(readfile("$FindBin::Bin/menucheck.inc")));
    $goc .= "\n\@include \"menucheckstrings.inc\"\n";
    writefile("$dir/puzzle.goc", $goc);
    my $cfg = readfile("$build/$game/gamecfg.h");
    $cfg =~ s/^#define PUZZLE_TITLE .*/#define PUZZLE_TITLE "Menu check $game $language"/m;
    $cfg =~ s/^#define PUZZLE_TOKEN .*/#define PUZZLE_TOKEN "\U$suffix\E@{[sprintf('%02d',$index)]}"/m;
    $cfg =~ s/^#define PUZZLE_CATEGORY .*/#define PUZZLE_CATEGORY "MenuCheck${language}${game}"/m;
    $cfg .= sprintf("\n#define MC_GAME \"%s\"\n#define MC_LANG \"%s\"\n#define MC_REPORT \"%s%02d.TXT\"\n#define MC_FILENAME \"Menu %s %s\"\n#define MC_COPYNAME \"Menu %s %s copy\"\n#define MC_NEXT \"%s\"\n#define MC_PREVIOUS \"%s\"\n#define MC_PROBE %d\n", $game, $language, uc($suffix), $index, $game, $language, $game, $language, $next, $prev, $probe);
    $cfg .= "#define MC_TYPENAME \"Menu $game $language type\"\n";
    $cfg .= "#define MC_DIAGNOSTIC $diagnostic\n";
    $cfg .= "#define MC_REPLAY_ID \"$replay_id\"\n";
    $cfg .= "#define MC_FLOAT_CHECK $float_check\n";
    writefile("$dir/gamecfg.h", $cfg);
    writefile("$dir/gametext.goh", '\@visMoniker PuzzleTextMoniker = "Menu check '.$game.' '.$language.'";' . "\n");
    my $moniker = readfile("$dir/gametext.goh"); $moniker =~ s/^\\@/@/; writefile("$dir/gametext.goh", $moniker);
    copy("$root/icons/$game.goh", "$dir/gameicon.goh") or die $!;
    run("$dir/goc.log", "$tools/goc", '-cw', '-D__GEOS__', "-I$root/geos/include", "-I$root/upstream", "-I$root/geos", "-I$dir", "-I$FindBin::Bin", "-I$sdk/CInclude", "-I$sdk/CInclude/Ansi", '-w', '-l', '-o', "$dir/puzzle.c", "$dir/puzzle.goc");
    run("$dir/compile.log", "$ow/binl64/wcc", '-q', '-za99', '-D__GEOS__', '-D__WATCOM__', '-DNO_STDINT_H', '-DNO_TGMATH_H', '-w2', '-fpc', '-zu', '-of', '-of+', '-ol', '-ol+', '-s', '-ecc', '-zp1', '-ei', '-zdp', '-d2', '-hc', '-ml', '-ntPUZZLECODE', (map { "-D$_=${_}_$name" } @opaque), "-i=$root/geos/include", "-i=$root/upstream", "-i=$root/geos", "-i=$dir", "-i=$FindBin::Bin", "-i=$sdk/CInclude", "-i=$source/CInclude", "-i=$sdk/CInclude/Ansi", "-i=$ow/h", "-fo=$dir/puzzle.obj", "$dir/puzzle.c");
    my $gp = readfile("$build/$game/$game.gp");
    $gp =~ s/^name .*/name $name.app/m;
    $gp =~ s/^longname .*/longname "Menu check $game $language"/m;
    $gp =~ s/^tokenchars .*/tokenchars "\U$suffix\E@{[sprintf('%02d',$index)]}"/m;
    $gp .= "resource MenuCheckResource ui-object\nresource MENUCHECKCODE code read-only shared\nresource MCHECKPROFILECODE code read-only shared\nresource __HANDLES_MenuCheckResource data fixed read-only shared\nexport MenuCheckClass\n";
    $gp .= "resource MCHECKUTILITYCODE code read-only shared\nresource MCHECKMETHODCODE code read-only shared\nresource MCHECKFILECODE code read-only shared\n";
    $gp .= "resource MCHECKBUFFERCODE code read-only shared\n";
    $gp .= "resource MenuCheckStrings lmem read-only shared\n";
    $gp .= "resource MCHECKDIAGCODE code read-only shared\n" if $diagnostic;
    for my $class (qw(PuzzleApplicationClass PuzzlePrimaryClass PuzzleDialogClass PuzzleDocumentGroupClass)) {
        $gp .= "export $class\n" if $goc =~ /\@class \Q$class\E\b/ && $gp !~ /^export \Q$class\E$/m;
    }
    my @objects = ("$dir/puzzle.obj", map { "$build/$_.obj" } qw(draw save errors));
    my %segments = map { $_ => 1 } $gp =~ /^resource (\w+) code /mg;
    open my $metadataPipe, '-|', $^X, "$root/geos/object-info.pl", glob("$build/engine/*.obj") or die $!;
    my $metadata = decode_json(do { local $/; <$metadataPipe> }); close $metadataPipe or die "object-info failed\n";
    for my $path (sort keys %$metadata) {
        next unless grep { $_->{bytes} && $_->{class} eq 'CODE' && $segments{$_->{name}} } @{$metadata->{$path}{segments}};
        push @objects, $path =~ m{/midend\.obj$} ? "$out/midend-profile.obj" :
            $diagnostic && $game eq 'inertia' && $path =~ m{/inertia\.obj$} ?
            "$dir/inertia-profile.obj" : $path;
    }
    writefile("$dir/$name.gp", $gp);
    run("$dir/glue.log", "$tools/glue", '-m', "-L$sdk/Installed/Include", '-Og', "$dir/$name.gp", '-o', "$dir/$name.geo", @objects);
    my $link = readfile("$dir/glue.log");
    my ($data) = $link =~ /^dgroup\s+(\d+)/m;
    my ($stack) = $link =~ /Uninitialized data\/stack: (\d+) bytes/;
    die "Missing DGROUP metrics for $game\n" unless defined($data) && defined($stack);
    die "DGROUP plus stack exceeds 64 KB for $game\n" if $data + $stack > 65535;
    rename("$dir/$name.geo", "$bin/$name.geo") or die "Publish $name.geo: $!";
    rename("$dir/$name.sym", "$bin/$name.sym") or die "Publish $name.sym: $!";
    print "$game $language $bin/$name.geo\n";
}
