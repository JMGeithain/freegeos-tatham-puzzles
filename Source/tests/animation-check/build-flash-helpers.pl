#!/usr/bin/env perl
use strict;
use warnings;
use FindBin;
use Cwd qw(abs_path);
use File::Path qw(make_path);

# Appended ONLY to test copies of the original per-game source. These helpers
# select original renderer flash styles and original backend durations. They
# do not manufacture a win transition or alter any game_state field.
my $root = abs_path("$FindBin::Bin/../..");
my $out = "$FindBin::Bin/flash-helpers";
make_path($out);
my %body = (
    blackbox => <<'C',
    /* The completion flash only hides/shows balls on a revealed board. */
    if (!state->reveal) return 0.0F;
    return 4.0F * FLASH_FRAME;
C
    bridges => '    return FLASH_TIME;',
    cube => '    return 0.0F;',
    dominosa => <<'C',
    /* These are the same UI side effects as game_flash_length. */
    ui->highlight_1 = ui->highlight_2 = -1;
    return FLASH_TIME;
C
    fifteen => '    return 2 * FLASH_FRAME;',
    filling => '    return FLASH_TIME;',
    flip => <<'C',
    if (state->w <= 0 || state->h <= 0) return 0.0F;
    return FLASH_FRAME * (max((state->w+1)/2, (state->h+1)/2)+1);
C
    flood => <<'C',
    if (state->w <= 0 || state->h <= 0 || state->colours <= 0)
        return 0.0F;
    if (variant) {
        ui->flash_type = DEFEAT;
        return DEFEAT_FLASH_FRAME * 3;
    }
    /* new_ui does not initialise flash_type; never leave it unspecified. */
    ui->flash_type = VICTORY;
    return VICTORY_FLASH_FRAME *
        (state->w + state->h + state->colours - 2);
C
    galaxies => '    return 3 * FLASH_TIME;',
    guess => '    return 0.0F;',
    inertia => <<'C',
    ui->flashtype = variant ? FLASH_DEAD : FLASH_WIN;
    return FLASH_LENGTH;
C
    keen => '    return FLASH_TIME;',
    lightup => '    return FLASH_TIME;',
    loopy => '    return FLASH_TIME;',
    magnets => '    return FLASH_TIME;',
    map => '    return flash_length(ui);',
    mines => <<'C',
    ui->flash_is_death = variant ? true : false;
    return (variant ? 3 : 2) * FLASH_FRAME;
C
    mosaic => '    return FLASH_TIME;',
    net => <<'C',
    int size;
    if (state->width <= 0 || state->height <= 0) return 0.0F;
    size = max(state->width, state->height);
    return FLASH_FRAME * (size+4);
C
    netslide => <<'C',
    int size;
    if (state->width <= 0 || state->height <= 0 || state->cx < 0 ||
        state->cy < 0 || state->cx >= state->width || state->cy >= state->height)
        return 0.0F;
    size = max(max(state->cx+1, state->cy+1),
        max(state->width-state->cx, state->height-state->cy));
    return FLASH_FRAME * (size+4);
C
    palisade => '    return FLASH_TIME;',
    pattern => '    return FLASH_TIME;',
    pearl => '    return FLASH_TIME;',
    pegs => '    return 2 * FLASH_FRAME;',
    range => '    return FLASH_TIME;',
    rect => '    return FLASH_TIME;',
    samegame => '    return 2 * FLASH_FRAME;',
    signpost => '    return FLASH_SPIN;',
    singles => '    return FLASH_TIME;',
    sixteen => '    return 2 * FLASH_FRAME;',
    slant => '    return FLASH_TIME;',
    solo => '    return FLASH_TIME;',
    tents => '    return FLASH_TIME;',
    towers => '    return FLASH_TIME;',
    tracks => <<'C',
    /* check_completion prepared the S_FLASH_SHIFT wave-position field. */
    if (!state->completed) return 0.0F;
    return FLASH_TIME;
C
    twiddle => '    return 2 * FLASH_FRAME;',
    undead => '    return FLASH_TIME;',
    unequal => '    return FLASH_TIME;',
    unruly => '    return FLASH_TIME;',
    untangle => <<'C',
#ifndef EDITOR
    return FLASH_TIME;
#else
    return 0.0F;
#endif
C
);

open my $catalog, '<:raw', "$root/icons/catalog.tsv" or die $!;
<$catalog>;
my $count = 0;
while (<$catalog>) {
    my ($game) = split /\t/;
    die "Missing flash helper body: $game\n" unless exists $body{$game};
    my $code = $body{$game};
    # C89 declarations must precede the universal pointer guard.
    my $declarations = '';
    $declarations .= "$1\n" while $code =~ s/^    (int \w+;)\n//;
    $declarations =~ s/^/    /mg;
    my $text = "/* TEST ONLY: original flash renderer duration/style; no legitimate win is asserted. */\n";
    $text .= "#if defined(__GEOS__) && defined(__WATCOM__)\n#pragma code_seg(\"ANIMFLASHCODE\")\n#endif\n";
    $text .= "float _pascal AnimGameFlashProfile(game_state *state, game_ui *ui, int variant)\n{\n";
    $text .= $declarations;
    $text .= "    if (!state || !ui) return 0.0F;\n    (void)variant;\n";
    $text .= $code;
    $text .= "\n" unless $text =~ /\n$/;
    $text .= "}\n";
    open my $file, '>:raw', "$out/$game.inc" or die $!;
    print {$file} $text; close $file or die $!;
    ++$count;
}
close $catalog;
print "Generated $count test-only flash helpers in $out\n";
