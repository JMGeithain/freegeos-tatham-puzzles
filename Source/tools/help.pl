#!/usr/bin/env perl
use strict;
use warnings;
use FindBin;
use File::Path qw(make_path);

# Derive the game instructions from the bundled MIT-licensed Halibut manual.
my $root = "$FindBin::Bin/..";
open my $source, '<', "$root/upstream/puzzles.but" or die $!;
my $manual = do { local $/; <$source> };
my %chapters;
while ($manual =~ /^\\C\{([^}]+)\}([^\n]*)\n(.*?)(?=^\\C\{|\z)/msg) {
    $chapters{$1} = "$2\n\n$3";
}
make_path("$root/docs/games");
open my $catalog, '<', "$root/icons/catalog.tsv" or die $!;
<$catalog>;
while (my $line = <$catalog>) {
    chomp $line;
    my ($game, $title) = split /\t/, $line;
    my $text = $chapters{$game} // die "Missing manual chapter: $game\n";
    $text =~ s/^\\A\{.*\z//ms;
    $text =~ s/\\#\{[^}]*\}//g;
    $text =~ s/^\\(?:cfg|IM)\b[^\n]*\n//mg;
    $text =~ s/^\\[CHS]\{[^}]+\}\s*/\n/gm;
    $text =~ s/\\W\{([^}]+)\}/$1 /g;
    $text =~ s/\\(?:IM|I|B)\{[^}]*\}//g;
    $text =~ s/\\(?:k|K)\{([^}]+)\}/$1/g;
    $text =~ s/\\(?:ii|i|e|q|c|cq|cw|b|s|u)\{([^{}]*)\}/$1/g for 1..6;
    $text =~ s/\\(?:ii|i|e|q|c|cq|cw|b|s)(?=[A-Z])//g;
    $text =~ s/\\u[0-9A-Fa-f]+\{([^}]+)\}/$1/g;
    $text =~ s/\\(?:by|times)\b/x/g;
    $text =~ s/\\divide\b/\//g;
    $text =~ s/\\(?:dash|minus)\b/-/g;
    $text =~ s/\\(?:dt|dd|b|n)\b/\n/g;
    $text =~ s/\\lcont\{//g;
    $text =~ s/\\\.//g;
    $text =~ s/^\}\s*$//mg;
    $text =~ s/^\\c /\x01/gm;
    $text =~ s/\\_/_/g;
    $text =~ s/\\([{}\\])/$1/g;
    $text =~ s/\r//g;
    $text =~ s/\n(?!\s*\n)/ /g;
    $text =~ s/[ \t]+/ /g;
    $text =~ s/ *\n */\n/g;
    $text =~ s/\n{3,}/\n\n/g;
    $text =~ s/\x01/\n/g;
    $text =~ s/^\s+|\s+$//g;
    $text =~ s/2 x Width x Height lasers/2 x (Width + Height) lasers/
        if $game eq 'blackbox';
    if ($game eq 'netslide') {
        $text .= "\n\nNetslide controls and parameters\n\n"
            . "Slide rows or columns until every wire is connected to the central source. "
            . "Click an arrow at the edge of the board to slide that row or column. "
            . "The central row and column cannot move. Right-clicking an arrow "
            . "slides in the opposite direction. Cursor keys move the selection "
            . "around the edge arrows; Return operates the selected arrow.\n\n"
            . "Custom provides Width, Height, Wrapping, Barrier probability and "
            . "a shuffle-moves limit. Wrapping connects opposite edges. Barriers "
            . "prevent connections across selected edges. A limited shuffle starts "
            . "from a solved board and makes that many moves; zero selects a full shuffle.\n";
    }
    $text .= "\n\nPC/GEOS controls\n\n"
        . "The board grows with the window and fits its available area. "
        . "File contains New, Open, Save, Save As, Restart, Game ID and Random Seed. "
        . "Edit contains Undo, Redo and Solve. Type contains Presets, Custom and Preferences. "
        . "The keyboard controls described above also work in the puzzle view. "
        . "F3 exits; F1 opens these instructions.\n\n"
        . "Copyright Simon Tatham and contributors. Distributed under the MIT licence.\n";
    open my $out, '>', "$root/docs/games/$game.txt" or die $!;
    print {$out} "$title\n\n$text";
}
print "Generated instructions for 40 games.\n";
