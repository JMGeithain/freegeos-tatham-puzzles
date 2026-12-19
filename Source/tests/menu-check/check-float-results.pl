#!/usr/bin/env perl
use strict;
use warnings;
use Getopt::Long qw(GetOptions);

my $games = 'mines,net,netslide,rect';
GetOptions('games=s' => \$games) or die "Usage: $0 [--games names] DIRECTORY\n";
my $directory = shift or die "Missing report directory\n";
my @expected = qw(0 1 0.25 0.000001 0.999999 1.23456 123.375 -0.25 1000000);
my %known = map { $_ => 1 } qw(mines net netslide rect);
for my $game (split /,/, $games) {
    die "Unknown supplement game $game\n" unless $known{$game};
    my $path = "$directory/$game.log";
    open my $file, '<:raw', $path or die "$path: $!\n";
    local $/; my $text = <$file>; close $file;
    $text =~ s/\r//g;
    die "$game contains a failure\n" if $text =~ /^FAIL\b/m;
    die "$game identity mismatch\n" unless $text =~ /^START native menu check \Q$game\E en$/m;
    die "$game lacks the native ANSI control\n" unless
        $text =~ /^NATIVE_ANSI_G_CONTROL value=0\.25\nX$/m;
    my %seen;
    while ($text =~ /^FLOAT_CASE index=(\d+) expected=(\S+) actual=(\S+) length=(\d+)$/mg) {
        my ($i, $want, $actual, $length) = ($1, $2, $3, $4);
        die "$game invalid/duplicate numeric case $i\n" if $i > $#expected || $seen{$i}++;
        die "$game numeric case $i mismatch\n" unless
            $want eq $expected[$i] && $actual eq $expected[$i] && $length == length($actual);
    }
    die "$game missing numeric cases\n" unless keys(%seen) == @expected;
    my $roundtrips = () = $text =~ /^PASS native formatted number parsed within six significant digits$/mg;
    die "$game missing parse roundtrips\n" unless $roundtrips == @expected;
    die "$game missing output capacity guard\n" unless
        $text =~ /^PASS native numeric formatter rejected insufficient capacity safely$/m;
    die "$game lacks native application detach\n" unless
        $text =~ /^PASS Exit reached native application detach after document close$/m;
    if ($game eq 'mines') {
        die "Mines missing declared clock fixture/scope\n" unless
            $text =~ /^CLOCK_FIXTURE synthetic elapsed=123\.375 /m &&
            $text =~ /^FLOAT_CLOCK_SCOPE native file and clock supplement;/m;
        my %clocks;
        while ($text =~ /^CLOCK_ROUNDTRIP stage=(Save As copy|Save As|Save|Revert|Open) elapsed=([0-9.]+) synthetic=123\.375 wall_ticks=(\d+) upper=([0-9.]+)$/mg) {
            my ($stage, $elapsed, $ticks, $reported) = ($1, $2, $3, $4);
            die "Mines duplicate clock stage $stage\n" if $clocks{$stage}++;
            my $upper = 123.375 + $ticks / 60 + 2 / 60;
            my $tolerance = $upper * 0.000006 + 0.000001;
            die "Mines invalid clock bound at $stage\n" unless
                abs($reported - $upper) <= $tolerance &&
                $elapsed >= 123.375 - $tolerance && $elapsed <= $upper + $tolerance;
        }
        die "Mines missing native file-clock stages\n" unless keys(%clocks) == 5;
        die "Mines incomplete or misclassified clock supplement\n" unless
            $text =~ /^PASS FLOAT CLOCK SUPPLEMENT COMPLETE$/m &&
            $text !~ /^PASS MENU CHECK COMPLETE$/m;
    } else {
        my $fractional = () = $text =~ /^FLOAT_CUSTOM validated 0\.25 for actual native text editing and save\/load$/mg;
        die "$game missing the actual fractional Custom fixture\n" unless $fractional == 1;
        for my $effect ('Custom Apply changed to validated edited parameters and released configuration',
            'configured game save retained exact puzzle and parameters',
            'generated File New and Open preserved the original saved puzzle and history') {
            die "$game missing native effect: $effect\n" unless $text =~ /^PASS \Q$effect\E$/m;
        }
        die "$game incomplete full supplement\n" unless $text =~ /^PASS MENU CHECK COMPLETE$/m;
    }
    print "PASS $game native numeric supplement\n";
}
