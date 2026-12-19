#!/usr/bin/env perl
use strict;
use warnings;
use FindBin;
use File::Path qw(make_path);

my $root = "$FindBin::Bin/..";
my $sdk = $ENV{GEOS_SDK} || "$root/../sdk-research/sdk";
my $ow = $ENV{WATCOM} || "$root/../sdk-research/ow";
my $language = $ENV{PUZZLES_LANGUAGE} || 'en';
die "Unsupported language: $language\n" unless $language =~ /^(?:en|de)$/;
my $build = $ENV{PUZZLES_BUILD_OUT} || "$root/build".($language eq 'de' ? '-de' : '');
my $out = "$build/engine";
require "$root/tools/localize.pl";
my $translations = {};
($translations) = PuzzlesLocale::dictionaries($root) if $language eq 'de';
make_path($out);
my @games = qw(blackbox bridges cube dominosa fifteen filling flip flood
    galaxies guess inertia keen lightup loopy magnets map mines mosaic net
    netslide palisade pattern pearl pegs range rect samegame signpost singles
    sixteen slant solo tents towers tracks twiddle undead unequal unruly untangle);
my @common = qw(combi divvy draw-poly drawing dsf findloop grid latin
    laydomino loopgen matching midend misc penrose penrose-legacy random sort
    tdq tree234 hat spectre printing);
my @wanted = @ARGV ? @ARGV : (@common, @games, 'alloc', 'compat');
my $failed = 0;
for my $name (@wanted) {
    my $source = $name =~ /^(alloc|compat)$/ ? "$root/geos/$name.c" : "$root/upstream/$name.c";
    if ($language eq 'de') {
        my $localized = "$build/engine-src/$name.c";
        PuzzlesLocale::write_raw($localized,
            PuzzlesLocale::translate(PuzzlesLocale::read_raw($source), $translations, $name));
        $source = $localized;
    }
    my $segment = uc($name);
    $segment =~ s/[^A-Z0-9]/_/g;
    my @command = ("$ow/binl64/wcc", '-q', '-za99', '-D__GEOS__', '-D__WATCOM__',
        '-DNO_STDINT_H', '-DNO_TGMATH_H', '-w2', '-fpc', '-zu', '-of',
        '-of+', '-ol', '-ol+', '-s', '-ecc', '-zp1', '-ei', '-zdp',
        '-d2', '-hc', '-ml', "-nt${segment}CODE", "-i=$root/geos/include",
        "-i=$root/geos", "-i=$root/upstream", "-i=$sdk/CInclude",
        "-i=$sdk/CInclude/Ansi", "-i=$ow/h",
        (map { "-D$_=${_}_$segment" } qw(game_state game_params game_ui
             game_drawstate frontend midend blitter document random_state drawing psdata DSF tdq
             tree234_Tag node234_Tag tree234 node234 vector penrose_legacy_state
             PenroseTriangle Spectre Point Coord)),
        "-fo=$out/$name.obj", $source);
    print "$name\n";
    if (system(@command) != 0) { $failed++; }
}
exit($failed ? 1 : 0);
