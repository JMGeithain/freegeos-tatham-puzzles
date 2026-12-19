#!/usr/bin/env perl
use strict;
use warnings;
use FindBin;
use Getopt::Long qw(GetOptions);

my ($partial, $selection, $selfTest) = (0, '', 0);
GetOptions('partial' => \$partial, 'expected=s' => \$selection,
    'self-test' => \$selfTest) or die "Invalid option\n";
my @keys = qw(live peak handles peak_handles allocs frees elapsed_ticks phase_ticks largest_free_raw);
my @phases = qw(report begin generation scaling input_history save_load_restart complete);

sub inspect {
    my ($text, $game) = @_;
    my @patterns = (qr/Low-memory native engine check: \Q$game\E/,
        qr/BEGIN native Watcom 16-bit deterministic generation/,
        qr/PASS generation/, qr/PASS scaling \d+x\d+ to \d+x\d+/,
        qr/PASS keyboard mouse drag timer undo redo/,
        $game eq 'signpost' ? qr/PASS native VM save load identity restart Signpost unlink C0,0/
            : qr/PASS native VM save load identity restart/,
        qr/PASS COMPLETE draws=\d+ undo=\d+/);
    my @lines = split /\r?\n/, $text;
    my (@errors, @stats);
    my $complete = grep { /^PASS COMPLETE / } @lines;
    push @errors, 'FAIL or CHAIN STOP recorded' if $text =~ /(?:FAIL|CHAIN STOP)/;
    push @errors, 'more than seven checkpoints' if @lines > 14;
    push @errors, 'unpaired checkpoint/telemetry line' if @lines % 2;
    for (my $i = 0; $i < @lines && $i < 14; $i += 2) {
        my $phase = $i / 2;
        push @errors, "unexpected $phases[$phase] checkpoint"
            unless $lines[$i] =~ /^$patterns[$phase]$/;
        my $arena = $lines[$i+1] // '';
        my %s;
        if ($arena =~ s/^ARENAS //) {
            for my $field (split / /, $arena) {
                if ($field =~ /^(\w+)=(\d+)$/ && !exists $s{$1}) { $s{$1} = 0 + $2; }
                else { push @errors, 'malformed telemetry field'; }
            }
        }
        if (keys(%s) != @keys || grep { !exists $s{$_} } @keys) {
            push @errors, "missing/extra $phases[$phase] telemetry fields";
            next;
        }
        push @errors, 'counter exceeds 32 bits' if grep { $s{$_} > 4294967295 } @keys;
        push @errors, 'handle count exceeds 16 bits' if $s{handles} > 65535 || $s{peak_handles} > 65535;
        push @errors, 'allocations/releases/live handles disagree'
            if $s{allocs} < $s{frees} || $s{allocs} - $s{frees} != $s{handles};
        push @errors, 'live arena bytes/handles disagree'
            if $s{live} < 8192*$s{handles} || $s{live} > 32768*$s{handles};
        push @errors, 'peak arena bytes/handles disagree'
            if $s{peak} < $s{live} || $s{peak_handles} < $s{handles}
            || $s{peak} < 8192*$s{peak_handles} || $s{peak} > 32768*$s{peak_handles};
        my $prev = @stats ? $stats[-1] : { map { $_ => 0 } @keys };
        for my $key (qw(peak peak_handles allocs frees elapsed_ticks)) {
            push @errors, "$key regressed" if $s{$key} < $prev->{$key};
        }
        push @errors, 'phase ticks disagree with elapsed ticks'
            if $s{phase_ticks} != $s{elapsed_ticks} - $prev->{elapsed_ticks};
        $s{phase} = $phases[$phase];
        push @stats, \%s;
    }
    my $final = @stats ? $stats[-1] : {};
    my $note = '';
    if ($complete) {
        push @errors, 'completion without all seven checkpoint pairs' unless @lines == 14 && @stats == 7;
        my ($undo) = $text =~ /^PASS COMPLETE draws=\d+ undo=(\d+)\r?$/m;
        push @errors, 'expected input moves were not accepted'
            if $game =~ /^(range|tracks|unruly)$/ && !($undo // 0);
        if ($game eq 'mines' && ($final->{live} // 0)) {
            # Upstream calc_corner retains 144 candidates until process exit.
            $note = 'upstream Mines corner cache retained until exit';
            push @errors, 'Mines residual exceeds three 8192-byte cache arenas'
                unless $final->{handles} <= 3 && $final->{live} == 8192*$final->{handles};
        } elsif (($final->{live} // 0) || ($final->{handles} // 0)) {
            push @errors, 'engine arenas remain after engine free';
        }
    }
    my $slow = { phase => '', phase_ticks => 0 };
    for my $s (@stats) { $slow = $s if $s->{phase_ticks} > $slow->{phase_ticks}; }
    my %seen;
    @errors = grep { !$seen{$_}++ } @errors;
    return { status => @errors ? 'FAIL' : $complete ? 'PASS' : 'INCOMPLETE',
        final => $final, slow => $slow, note => $note, errors => join('; ', @errors) };
}

if ($selfTest) {
    my @points = ('Low-memory native engine check: blackbox',
        'BEGIN native Watcom 16-bit deterministic generation', 'PASS generation',
        'PASS scaling 100x100 to 200x200', 'PASS keyboard mouse drag timer undo redo',
        'PASS native VM save load identity restart', 'PASS COMPLETE draws=123 undo=3');
    my $sample = '';
    for my $i (0..6) {
        my ($live, $handles, $allocs, $frees, $peak, $ph) = $i < 2 ? (0,0,0,0,0,0)
            : $i < 5 ? (8192,1,2,1,16384,2) : (0,0,2,2,16384,2);
        $sample .= "$points[$i]\nARENAS live=$live peak=$peak handles=$handles peak_handles=$ph allocs=$allocs frees=$frees elapsed_ticks=".
            (10*$i)." phase_ticks=".($i ? 10 : 0)." largest_free_raw=1000\n";
    }
    die "Valid report rejected\n" unless inspect($sample, 'blackbox')->{status} eq 'PASS';
    for my $bad ('wrong title', 'handle mismatch', 'phase mismatch', 'failure marker', 'missing checkpoint') {
        my $copy = $sample;
        $copy =~ s/: blackbox/: mines/ if $bad eq 'wrong title';
        $copy =~ s/handles=1/handles=2/ if $bad eq 'handle mismatch';
        $copy =~ s/phase_ticks=10/phase_ticks=9/ if $bad eq 'phase mismatch';
        $copy .= "FAIL example\n" if $bad eq 'failure marker';
        $copy =~ s/PASS generation\n[^\n]+\n// if $bad eq 'missing checkpoint';
        die "Accepted $bad\n" unless inspect($copy, 'blackbox')->{status} eq 'FAIL';
    }
    my $incomplete = join("\n", (split /\n/, $sample)[0..3])."\n";
    die "Incomplete report misclassified\n" unless inspect($incomplete, 'blackbox')->{status} eq 'INCOMPLETE';
    my $cache = $sample;
    $cache =~ s/: blackbox/: mines/;
    $cache =~ s/peak=16384/peak=24576/g;
    $cache =~ s/peak_handles=2/peak_handles=3/g;
    $cache =~ s/live=0 peak=24576 handles=0 peak_handles=3 allocs=2 frees=2/live=24576 peak=24576 handles=3 peak_handles=3 allocs=4 frees=1/g;
    die "Bounded Mines cache rejected\n" unless inspect($cache, 'mines')->{status} eq 'PASS';
    $cache =~ s/: mines/: blackbox/;
    die "Unexplained residual accepted\n" unless inspect($cache, 'blackbox')->{status} eq 'FAIL';
    my $noMoves = $sample;
    $noMoves =~ s/: blackbox/: tracks/; $noMoves =~ s/undo=3/undo=0/;
    die "Missing input regression accepted\n" unless inspect($noMoves, 'tracks')->{status} eq 'FAIL';
    my $unlink = $sample;
    $unlink =~ s/: blackbox/: signpost/;
    die "Missing Signpost backend check accepted\n" unless inspect($unlink, 'signpost')->{status} eq 'FAIL';
    $unlink =~ s/PASS native VM save load identity restart/PASS native VM save load identity restart Signpost unlink C0,0/;
    die "Valid Signpost backend check rejected\n" unless inspect($unlink, 'signpost')->{status} eq 'PASS';
    print "PASS low-memory report self-check: identity, sequence, timing, counters, bounded Mines cache, residual and input regressions\n";
    exit 0;
}

my $directory = shift @ARGV or die "Usage: $0 [--partial] [--expected 00-15,17-39] REPORT_DIR [OUTPUT.tsv]\n";
my $output = shift @ARGV || "$FindBin::Bin/lowmem-results.tsv";
die "Unexpected arguments\n" if @ARGV;
open my $catalog, '<', "$FindBin::Bin/../icons/catalog.tsv" or die $!;
my @games;
<$catalog>;
while (<$catalog>) {
    chomp; s/\r$//;
    my ($game, $title, $geode, $token) = split /\t/;
    die "Invalid catalog mapping\n" unless $token =~ /^PZ(\d\d)$/ && $1 < 40 && !defined $games[$1];
    $games[$1] = $game;
}
close $catalog;
die "Catalog must contain exactly 40 indexed games\n" unless @games == 40 && !grep { !defined $_ } @games;
my %expected = map { $_ => 1 } 0..39;
if (length $selection) {
    %expected = ();
    for my $range (split /,/, $selection) {
        die "Invalid expected range: $range\n" unless $range =~ /^(\d{1,2})(?:-(\d{1,2}))?$/;
        my ($first, $last) = (0+$1, defined($2) ? 0+$2 : 0+$1);
        die "Expected range outside 00..39\n" if $last < $first || $last > 39;
        $expected{$_} = 1 for $first..$last;
    }
}
opendir my $dir, $directory or die "$directory: $!\n";
my %paths;
while (my $name = readdir $dir) {
    next unless $name =~ /^LM(\d\d)\.TXT$/i;
    die "Duplicate report index: $name\n" if exists $paths{0+$1};
    die "Unknown report index: $name\n" if $1 > 39;
    $paths{0+$1} = "$directory/$name";
}
closedir $dir;
my @columns = qw(report game status peak_bytes peak_handles elapsed_ticks slowest_phase slowest_phase_ticks final_live_bytes final_live_handles allocations releases largest_free_raw note errors);
open my $out, '>', $output or die "$output: $!\n";
print {$out} join("\t", @columns), "\n";
my (%counts, %maxima);
for my $i (sort {$a <=> $b} keys %expected) {
    my $name = sprintf('LM%02d.TXT', $i);
    my $r = { status => 'MISSING', final => {}, slow => {}, errors => 'report missing', note => '' };
    if ($paths{$i}) {
        open my $in, '<:raw', $paths{$i} or die $!;
        $r = inspect(do { local $/; <$in> }, $games[$i]);
        close $in;
    }
    ++$counts{$r->{status}};
    my $s = $r->{final};
    my %row = (report => $name, game => $games[$i], status => $r->{status},
        peak_bytes => $s->{peak}, peak_handles => $s->{peak_handles}, elapsed_ticks => $s->{elapsed_ticks},
        slowest_phase => $r->{slow}{phase}, slowest_phase_ticks => $r->{slow}{phase_ticks},
        final_live_bytes => $s->{live}, final_live_handles => $s->{handles}, allocations => $s->{allocs},
        releases => $s->{frees}, largest_free_raw => $s->{largest_free_raw}, note => $r->{note}, errors => $r->{errors});
    print {$out} join("\t", map { $row{$_} // '' } @columns), "\n";
    for my $key (qw(peak_bytes peak_handles elapsed_ticks slowest_phase_ticks)) {
        next unless defined $row{$key};
        $maxima{$key} = [$row{$key}, "$games[$i] ($name)", $row{status}]
            if !exists $maxima{$key} || $row{$key} > $maxima{$key}[0];
    }
}
close $out;
(my $summary = $output) =~ s/(?:\.tsv)?$/-summary.txt/;
open my $sum, '>', $summary or die "$summary: $!\n";
my $message = 'Expected '.scalar(keys %expected).' reports: '.join(', ', map { "$_=".($counts{$_} || 0) } qw(PASS INCOMPLETE MISSING FAIL))."\n";
$message .= "Partial mode: incomplete/missing reports remain explicitly unpassed.\n" if $partial;
for my $key (qw(peak_bytes peak_handles elapsed_ticks slowest_phase_ticks)) {
    $message .= "$key max=$maxima{$key}[0] $maxima{$key}[1] status=$maxima{$key}[2]\n" if exists $maxima{$key};
}
$message .= "Arena bytes exclude code, UI, stack and other GEOS allocations. Timings include report I/O.\n";
$message .= "Mines alone may retain up to three 8192-byte upstream corner-cache arenas until process exit.\n";
print {$sum} $message;
close $sum;
print $message, "Wrote $output and $summary\n";
exit (($counts{FAIL} || (!$partial && ($counts{INCOMPLETE} || $counts{MISSING}))) ? 1 : 0);
