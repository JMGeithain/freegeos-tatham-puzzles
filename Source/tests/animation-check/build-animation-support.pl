#!/usr/bin/env perl
use strict;
use warnings;
use FindBin;
use Cwd qw(abs_path);

# Static capability inventory. This does not constitute a measured profile.
# No source in the production port is changed.
my $root = abs_path("$FindBin::Bin/../..");
my %notes = (
    blackbox => 'Animation: keyboard fires a previously unused laser (ui->flash_laser == 2); mouse firing is held feedback, not timed animation. Flash: reveal transition.',
    cube => 'Animation: any legal roll, ROLLTIME=0.13 seconds. No completion flash.',
    fifteen => 'Animation: legal slide, ANIM_TIME=0.13 seconds. Flash: unaided completion.',
    flip => 'Animation: legal flip, ANIM_TIME=0.25 seconds. Flash: newly completed board.',
    flood => 'Flash: forward transition to victory or defeat; no move animation.',
    guess => 'Both callbacks always return zero. Do not report an animation frame rate.',
    inertia => 'Animation: sqrt(distance_moved)*0.1 seconds. Flash: newly dead or last gem removed.',
    map => 'Flash: unaided completion; preference selects 0.50 or 0.30 seconds.',
    mines => 'Flash: forward death or victory; suppressed when either state used Solve.',
    net => 'Animation: nonzero last_rotate_dir, ROTATE_TIME=0.13 seconds; lock toggle has zero duration. Flash: unaided completion.',
    netslide => 'Animation: legal row/column shift, ANIM_TIME=0.13 seconds. Flash: unaided completion.',
    pegs => 'Flash: newly completed board; no move animation.',
    samegame => 'Flash: newly complete or newly impossible board; removal itself has no move animation.',
    sixteen => 'Animation: legal row/column shift, ANIM_TIME=0.13 seconds. Flash: unaided completion.',
    twiddle => 'Animation: legal rotation, 0.13*sqrt(blocksize-1) seconds. Flash: unaided completion.',
    untangle => 'Animation: Undo/Redo or Solve transition; direct point drag sets just_moved and suppresses it. Normal duration 0.13 seconds; just_solved duration 0.50 seconds. Flash: unaided completion in non-EDITOR build.',
);

open my $catalog, '<:raw', "$root/icons/catalog.tsv" or die $!;
open my $out, '>:raw', "$FindBin::Bin/animation-support.tsv" or die $!;
print {$out} "game\tclassification\tmove_animation\tcompletion_or_status_flash\tanimation_source\tflash_source\tconditions\n";
<$catalog>;
while (<$catalog>) {
    my ($game) = split /\t/;
    open my $source, '<:raw', "$root/upstream/$game.c" or die $!;
    my $text = do { local $/; <$source> };
    close $source;
    my (@supported, @lines);
    for my $kind (qw(anim flash)) {
        $text =~ /static float game_${kind}_length\([^)]*\)\s*\{(.*?)\n\}/s
            or die "Missing $game $kind callback\n";
        my $body = $1;
        my $offset = $-[0];
        my $prefix = substr($text, 0, $offset);
        push @lines, 1 + ($prefix =~ tr/\n/\n/);
        $body =~ s{/\*.*?\*/}{}sg;
        $body =~ s/\s+//g;
        push @supported, $body eq 'return0.0F;' ? 0 : 1;
    }
    my $classification = $supported[0] ? 'animated' : $supported[1] ? 'flash-only' : 'instant';
    my $notes = $notes{$game} || 'Flash: newly completed unaided board; no move animation. Solve commonly marks a cheat/solve flag and suppresses the flash.';
    print {$out} join("\t", $game, $classification, @supported,
        "upstream/$game.c:$lines[0]", "upstream/$game.c:$lines[1]", $notes), "\n";
}
close $catalog;
close $out or die $!;
print "$FindBin::Bin/animation-support.tsv\n";
