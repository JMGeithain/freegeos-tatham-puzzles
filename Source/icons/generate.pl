#!/usr/bin/perl
use strict;
use warnings;
use FindBin;

# Native vector artwork. No opaque rectangular canvas is painted.
# Both native sizes use square coordinates and independent integer rounding.
my @games = qw(blackbox bridges cube dominosa fifteen filling flip flood galaxies
    guess inertia keen lightup loopy magnets map mines mosaic net netslide
    palisade pattern pearl pegs range rect samegame signpost singles sixteen
    slant solo tents towers tracks twiddle undead unequal unruly untangle);
my @palette = qw(000000 0000aa 00aa00 00aaaa aa0000 aa00aa aa5500 aaaaaa
    555555 5555ff 55ff55 55ffff ff5555 ff55ff ffff55 ffffff);
my @shapes;
sub rect { push @shapes, ['rect', @_]; }
sub line { push @shapes, ['line', @_]; }
sub oval { push @shapes, ['oval', @_]; }
sub poly { push @shapes, ['poly', @_]; }
sub box { my ($x,$y,$w,$h,$fill) = @_; rect($x,$y,$x+$w,$y+$h,$fill,0); }
sub disc { my ($x,$y,$r,$fill)=@_; oval($x-$r,$y-$r,$x+$r,$y+$r,$fill,0); }
sub board { my ($n,$fill) = @_; box(1,1,26,26,$fill); for my $i (1..$n-1) { my $p=1+26*$i/$n; line($p,1,$p,27,8); line(1,$p,27,$p,8); } }
sub cell { my ($n,$x,$y,$fill)=@_; my $s=26/$n; rect(2+$x*$s,2+$y*$s,$x*$s+$s,$y*$s+$s,$fill,-1); }
sub path { my ($col,@p)=@_; while (@p>=4) { line(@p[0..3],$col); splice @p,0,2; } }
sub digit {
    my ($x,$y,$n,$c,$s)=@_; $s ||= 1;
    my @font = qw(111101101101111 010110010010111 111001111100111
        111001111001111 101101111001001 111100111001111
        111100111101111 111001001001001 111101111101111 111101111001111);
    for my $row (0..4) { for my $col (0..2) {
        if (substr($font[$n],$row*3+$col,1) eq '1') {
            rect($x+$col*$s,$y+$row*$s,$x+($col+1)*$s-1,$y+($row+1)*$s-1,$c,-1);
        }
    } }
}
sub motif {
    my ($game)=@_; @shapes=();
    if ($game eq 'blackbox') {
        box(3,3,22,22,8); for my $p ([9,9],[19,9],[14,19]) { disc(@$p,3,14); }
        path(12,0,16,6,16,6,27); path(11,27,12,22,12,22,0);
    } elsif ($game eq 'bridges') {
        path(1,6,6,22,6,22,22,6,22,6,6); path(1,6,9,19,9,19,22,6,22);
        for my $p ([6,6],[22,6],[22,22],[6,22]) { disc(@$p,4,10); }
    } elsif ($game eq 'cube') {
        poly(9,0,14,1,26,7,26,21,14,27,2,21,2,7); poly(11,0,14,1,26,7,14,13,2,7);
        line(14,13,14,27,0); line(14,13,26,7,0); line(14,13,2,7,0);
        box(4,18,5,5,12);
    } elsif ($game eq 'dominosa') {
        box(2,1,10,25,15); box(15,3,10,23,14); line(2,13,12,13,0); line(15,15,25,15,0);
        for my $p ([5,5],[9,9],[5,18],[9,22],[18,7],[22,7],[20,11],[18,19],[22,23]) { disc(@$p,1,0); }
    } elsif ($game eq 'fifteen' || $game eq 'sixteen' || $game eq 'solo' || $game eq 'keen') {
        board(3,15); cell(3,2,2,8) if $game eq 'fifteen';
        my @nums= $game eq 'solo' ? (1,2,3,3,1,2,2,3,1) : (1,2,3,4,5,6,7,8,9);
        for my $i (0..8) { next if $game eq 'fifteen' && $i==8; digit(4+($i%3)*8.6,3+int($i/3)*8.6,$nums[$i],$game eq 'keen'?1:0); }
        if ($game eq 'sixteen') { path(12,1,0,6,0,6,3); path(12,22,28,27,28,27,25); }
        if ($game eq 'keen') { line(10,1,10,18,4); line(1,18,18,18,4); }
        if ($game eq 'solo') { line(1,10,27,10,1); line(10,1,10,27,1); }
    } elsif ($game eq 'filling') {
        board(3,15); cell(3,0,0,11);cell(3,1,0,11);cell(3,2,0,14);cell(3,2,1,14);cell(3,2,2,14);
        digit(4,3,2,0);digit(21,12,3,0);digit(12,21,1,0);
    } elsif ($game eq 'flip') {
        board(3,15);for my $p ([0,0],[2,0],[1,1],[0,2],[2,2]) { cell(3,@$p,9); }
        path(12,10,14,18,14);path(12,14,10,14,18);
    } elsif ($game eq 'flood') {
        board(4,15); my @colors=(9,9,12,14,9,9,10,12,9,14,12,12,14,10,12,9);
        for my $i (0..15) { cell(4,$i%4,int($i/4),$colors[$i]); }
    } elsif ($game eq 'galaxies') {
        board(4,15);for my $p ([0,0],[1,0],[0,1],[1,1],[2,2],[3,2],[2,3],[3,3]) { cell(4,@$p,11); }
        disc(7.5,7.5,2,13);disc(20.5,20.5,2,13);disc(20.5,7.5,2,13);disc(7.5,20.5,2,13);
    } elsif ($game eq 'guess') {
        box(1,1,26,26,8);for my $row (0..2) { for my $col (0..2) { disc(6+8*$col,6+8*$row,3,([12,10,9,14,13,11,12,9,10]->[$row*3+$col])); } }
    } elsif ($game eq 'inertia') {
        board(4,15);cell(4,0,3,8);cell(4,1,3,8);cell(4,2,0,8);
        poly(10,0,18,9,23,14,18,19,13,14); path(1,4,5,4,14,10,14);path(1,7,11,10,14,7,17);
    } elsif ($game eq 'lightup') {
        board(3,15);cell(3,0,2,8);cell(3,2,0,8);disc(14,13,5,14);box(11,18,6,3,8);
        for my $p ([14,3,14,5],[14,22,14,25],[3,13,6,13],[22,13,25,13],[5,5,8,8],[20,19,23,22]) { line(@$p,6); }
    } elsif ($game eq 'loopy' || $game eq 'pearl') {
        path(1,3,3,25,3,25,17,17,17,17,25,3,25,3,3);path(9,4,4,24,4,24,16,16,16,16,24,4,24,4,4);
        if ($game eq 'pearl') { disc(14,3,3,15);disc(3,14,3,0);disc(21,17,3,15); }
        else { digit(10,10,3,0,1.4);for my $p ([3,3],[25,3],[25,17],[17,17],[17,25],[3,25]) { disc(@$p,1,0); } }
    } elsif ($game eq 'magnets') {
        box(3,2,9,24,12);box(16,2,9,24,9);line(3,14,12,14,0);line(16,14,25,14,0);
        line(5,8,10,8,15);line(7.5,5.5,7.5,10.5,15);line(18,8,23,8,15);
        line(5,20,10,20,15);line(18,20,23,20,15);line(20.5,17.5,20.5,22.5,15);
    } elsif ($game eq 'map') {
        box(1,1,26,26,15);poly(9,0,1,1,15,1,10,13,1,18);poly(12,0,15,1,27,1,27,14,10,13);
        poly(14,0,1,18,10,13,17,22,14,27,1,27);poly(10,0,10,13,27,14,27,27,14,27,17,22);
    } elsif ($game eq 'mines') {
        board(3,7);cell(3,0,0,15);cell(3,1,0,15);cell(3,0,1,15);digit(4,3,1,1);digit(12,3,2,2);
        disc(19,19,5,0);for my $p ([19,11,19,27],[11,19,27,19],[13,13,25,25],[13,25,25,13]) {line(@$p,0);}disc(17,17,1,15);
    } elsif ($game eq 'mosaic' || $game eq 'unruly') {
        board(4,15);for my $p ([0,0],[2,0],[1,1],[2,1],[0,2],[1,2],[3,2],[2,3],[3,3]) {cell(4,@$p,$game eq 'mosaic'?8:0);}
        digit(4,16,3,12) if $game eq 'mosaic';
    } elsif ($game eq 'net' || $game eq 'netslide') {
        box(1,1,26,26,15);path(2,4,5,14,5,14,23,24,23);path(2,4,23,4,14,24,14,24,5);
        for my $p ([4,5],[14,5],[24,5],[4,14],[14,14],[24,14],[4,23],[14,23],[24,23]) {disc(@$p,2,10);}
        box(11,11,6,6,9);path(12,1,0,7,0,7,3) if $game eq 'netslide';
    } elsif ($game eq 'palisade') {
        board(4,15);path(1,1,1,20,1,20,14,27,14,27,27,8,27,8,20,1,20,1,1);
        path(12,2,2,19,2,19,15,26,15);digit(10,8,5,0,1.3);
    } elsif ($game eq 'pattern') {
        board(4,15);for my $p ([1,0],[0,1],[1,1],[2,1],[1,2],[1,3],[3,3]) {cell(4,@$p,0);}
        path(12,1,0,20,0);path(1,0,1,0,20);
    } elsif ($game eq 'pegs') {
        poly(6,0,9,1,19,1,19,9,27,9,27,19,19,19,19,27,9,27,9,19,1,19,1,9,9,9);
        for my $p ([14,5],[5,14],[14,14],[23,14],[14,23]) {disc(@$p,3,10);}disc(14,14,2,0);
    } elsif ($game eq 'range') {
        board(4,15);cell(4,0,2,0);cell(4,2,0,0);cell(4,2,3,0);
        digit(10,10,5,1);path(12,13,4,13,7);path(12,4,13,7,13,22,13,25,13);
    } elsif ($game eq 'rect') {
        box(1,1,26,26,15);rect(2,2,16,11,11,0);rect(17,2,26,18,14,0);rect(2,12,16,26,10,0);rect(17,19,26,26,13,0);
        digit(7,4,6,0);digit(20,7,4,0);digit(7,17,8,0);
    } elsif ($game eq 'samegame') {
        my @c=(12,12,10,9,12,10,10,9,9,10,14,14,9,9,14,14);
        for my $i (0..15) {box(1+($i%4)*6.7,1+int($i/4)*6.7,5.5,5.5,$c[$i]);}
    } elsif ($game eq 'signpost') {
        board(3,15);for my $p ([5,5,13,5],[22,5,22,13],[22,22,14,22],[5,22,5,14]) {line(@$p,1);}
        poly(1,1,12,2,16,5,12,8);poly(1,1,19,12,22,16,25,12);poly(1,1,15,19,11,22,15,25);
        digit(12,11,5,4);
    } elsif ($game eq 'singles') {
        board(3,15);for my $i (0..8) {digit(4+($i%3)*8.6,3+int($i/3)*8.6,($i%3)+1,0);}
        cell(3,1,0,0);cell(3,2,1,0);cell(3,0,2,0);oval(10,10,18,18,-1,4);
    } elsif ($game eq 'slant') {
        board(4,15);for my $i (0..15) {my $x=2+($i%4)*6.5;my $y=2+int($i/4)*6.5;line($x,$y+($i%3?0:5),$x+5,$y+($i%3?5:0),1);}
        disc(14,14,3,14);
    } elsif ($game eq 'tents') {
        board(3,15);poly(12,0,10,24,17,12,24,24);line(17,12,17,24,0);
        box(5,7,2,8,6);poly(2,0,2,11,6,2,10,11);
    } elsif ($game eq 'towers') {
        box(2,16,6,11,9);box(11,8,6,19,11);box(20,1,6,26,14);
        line(2,20,8,20,15);line(11,12,17,12,15);line(11,17,17,17,15);line(20,5,26,5,15);line(20,10,26,10,15);line(20,15,26,15,15);
    } elsif ($game eq 'tracks') {
        box(1,1,26,26,15);path(6,4,26,4,14,14,14,14,4,26,4);path(6,8,26,8,18,18,18,18,8,26,8);
        for my $p ([2,21,10,21],[2,16,10,16],[9,12,9,20],[14,12,14,20],[12,9,20,9],[21,2,21,10]) {line(@$p,0);}
    } elsif ($game eq 'twiddle') {
        board(3,15);for my $p ([0,0],[2,1],[1,2]) {cell(3,@$p,12);}for my $p ([1,0],[0,1],[2,2]) {cell(3,@$p,9);}for my $p ([2,0],[1,1],[0,2]) {cell(3,@$p,14);}
        path(0,5,13,5,5,13,5);poly(0,0,11,2,16,5,11,8);
    } elsif ($game eq 'undead') {
        oval(3,1,25,23,11,0);rect(3,12,25,24,11,-1);poly(11,0,3,24,7,20,10,24,14,20,18,24,21,20,25,24,25,12,3,12);
        disc(10,10,2,0);disc(19,10,2,0);oval(12,15,16,20,0,0);
    } elsif ($game eq 'unequal') {
        box(1,1,11,26,15);box(16,1,11,26,15);digit(4,10,2,1,1.2);digit(20,10,3,1,1.2);path(4,13,10,15,14,13,18);
    } elsif ($game eq 'untangle') {
        my @p=([3,3],[24,4],[4,24],[24,24],[14,13]);for my $e ([0,1],[1,2],[2,3],[3,0],[0,4],[2,4],[4,3]) {line(@{$p[$e->[0]]},@{$p[$e->[1]]},1);}
        for my $p (@p) {disc(@$p,3,14);}
    } else {die "No motif for $game\n";}
}
sub points {
    my ($small,@p)=@_; my $scale=$small?0.5:1;my $ox=$small?0:10;my $oy=$small?0:1;
    return map {int($p[$_]*$scale+($_%2?$oy:$ox)+0.5)} 0..$#p;
}
sub small_motif {
    my ($game)=@_;
    if ($game =~ /^(fifteen|sixteen|solo|keen|singles)$/) {
        @shapes=();board(2,15);
        my @numbers=$game eq 'solo'?(1,2,2,1):(1,2,3,4);
        for my $i (0..3) {
            next if $game eq 'fifteen' && $i==3;
            next if $game eq 'singles' && ($i==1||$i==2);
            digit(4+($i%2)*13,3+int($i/2)*13,$numbers[$i],$game eq 'solo'||$game eq 'keen'?1:0,2);
        }
        cell(2,1,1,8) if $game eq 'fifteen';
        if ($game eq 'singles') {cell(2,1,0,0);cell(2,0,1,0);}
        if ($game eq 'keen') {line(14,1,14,14,4);line(1,14,27,14,4);}
        if ($game eq 'sixteen') {path(12,0,0,7,0);path(12,21,28,28,28);}
    } elsif ($game eq 'filling') {
        @shapes=();board(2,15);cell(2,0,0,11);cell(2,1,0,14);cell(2,1,1,14);
        digit(4,3,1,0,2);digit(17,16,2,0,2);
    }
}
sub mono { my ($c)=@_;return $c<0?-1:($c==0||$c==1||$c==2||$c==4||$c==5||$c==6||$c==8)?0:15; }
sub output {
    my ($game,$small,$bw)=@_;my ($w,$h)= $small?(15,15):(48,30);
    my $name='Puzzle'.($small?'Small':'Large').($bw?'Mono':'').'Icon';
    my $native="\@visMoniker $name = {\n    size = ".($small?'tiny':'standard').";\n    style = ".($small?'tool':'icon').";\n    aspectRatio = normal;\n    color = ".($bw?'gray1':'color4').";\n    cachedSize = $w, $h;\n    gstring {\n";
    my $svg="<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"${w}\" height=\"${h}\" viewBox=\"0 0 $w $h\" shape-rendering=\"crispEdges\">\n";
    for my $s (@shapes) {
        my ($type,@p)=@$s;my ($fill,$outline);
        if ($type eq 'line') {
            my $col=pop @p;$col=mono($col) if $bw;@p=points($small,@p);
            $native.="        GSSetLineColorIndex($col), GSDrawLine(".join(',',@p)."),\n";
            $svg.="<line x1=\"".($p[0]+0.5)."\" y1=\"".($p[1]+0.5)."\" x2=\"".($p[2]+0.5)."\" y2=\"".($p[3]+0.5)."\" stroke=\"#$palette[$col]\" stroke-width=\"1\"/>\n";
        } else {
            if ($type eq 'poly') {($fill,$outline)=splice @p,0,2;}else {$outline=pop @p;$fill=pop @p;}
            ($fill,$outline)=(mono($fill),mono($outline)) if $bw;@p=points($small,@p);
            my $tag=$type eq 'rect'?'rect':$type eq 'oval'?'ellipse':'polygon';
            my $attr;
            if ($type eq 'poly') {
                $attr='points="'.join(' ',map {($p[$_]+0.5).','.($p[$_+1]+0.5)} grep {$_%2==0} 0..$#p).'"';
            } elsif ($type eq 'rect') {
                my $edge=$outline<0?0:0.5;my $extra=$outline<0?1:0;
                $attr="x=\"".($p[0]+$edge)."\" y=\"".($p[1]+$edge)."\" width=\"".($p[2]-$p[0]+$extra)."\" height=\"".($p[3]-$p[1]+$extra)."\"";
            } else {
                $attr="cx=\"".(($p[0]+$p[2])/2+0.5)."\" cy=\"".(($p[1]+$p[3])/2+0.5)."\" rx=\"".(($p[2]-$p[0])/2)."\" ry=\"".(($p[3]-$p[1])/2)."\"";
            }
            $svg.="<$tag $attr fill=\"".($fill<0?'none':"#$palette[$fill]")."\"".($outline<0?'':" stroke=\"#$palette[$outline]\" stroke-width=\"1\"")."/>\n";
            for my $which (0,1) {
                my $c=$which?$outline:$fill;next if $c<0;
                $native.="        GSSet".($which?'Line':'Area')."ColorIndex($c), ";
                if ($type eq 'poly') {
                    $native.=($which?'GSDrawPolygon':'GSFillPolygon')."(".(@p/2).($which?'':",ODD_EVEN")."), ".join(',',map {"GOC_SW($_)"} @p).",\n";
                }else{$native.=($which?'GSDraw':'GSFill').($type eq 'rect'?'Rect':'Ellipse')."(".join(',',@p)."),\n";}
            }
        }
    }
    $native.="        GSEndString()\n    }\n}\n\n";$svg.="</svg>\n";
    open my $fh,'>',"$FindBin::Bin/$game-".($small?'small':'large').($bw?'-mono':'').".svg" or die $!; print $fh $svg;close $fh;
    return $native;
}
for my $game (@games) {
    motif($game);open my $fh,'>',"$FindBin::Bin/$game.goh" or die $!;
    print $fh "/* Native transparent vector monikers; generated by icons/generate.pl. */\n\@start IconResource, data;\n\n";
    for my $small (0,1) {small_motif($game) if $small;for my $bw (0,1) {print $fh output($game,$small,$bw);}}
    print $fh "\@end IconResource;\n";close $fh;
}
open my $catalog,'>',"$FindBin::Bin/catalog.tsv" or die $!;
print $catalog "game\ttitle\tgeode\ttoken\n";
for my $index (0..$#games) {
    my $game=$games[$index];my %titles=(blackbox=>'Black Box',lightup=>'Light Up',rect=>'Rectangles',samegame=>'Same Game');
    my $title=$titles{$game}||ucfirst($game);
    print $catalog join("\t",$game,$title,$game,sprintf('PZ%02d',$index)),"\n";
}
close $catalog;
print "Generated 40 icon families: 48x30 and 15x15, color and monochrome.\n";
