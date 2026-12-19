#!/usr/bin/env perl
use strict;
use warnings;

# Decode the UI test's actual tiled GEOS GrGetBitmap capture without changing
# pixels. This format converter is not a re-rendering of the puzzle engine.
my ($input, $output) = @ARGV;
die "Usage: perl decode-ui-capture.pl UIPIX.BIN screenshot.png\n" unless $output;
open my $in, '<:raw', $input or die "$input: $!";
sub exact {
    my ($n) = @_;
    my $s = '';
    while (length($s) < $n) {
        my $read = read($in, my $part, $n-length($s));
        die "Truncated native capture\n" unless $read;
        $s .= $part;
    }
    return $s;
}
die "Wrong native capture signature\n" unless exact(8) eq 'PZPIX001';
my ($width, $height, $tw, $th, $count, $reserved) = unpack('v6', exact(12));
die "Invalid native capture dimensions\n" unless $width && $height &&
    $width <= 4096 && $height <= 4096 && $tw && $th &&
    $count == int(($width+$tw-1)/$tw)*int(($height+$th-1)/$th);
my $rgb = "\0" x ($width*$height*3);
my %seen;
for (1..$count) {
    my ($x, $y, $w, $h, $length) = unpack('v5', exact(10));
    die "Invalid tile bounds\n" unless $w && $h && $w <= $tw && $h <= $th &&
        $x+$w <= $width && $y+$h <= $height && !$seen{"$x,$y"}++;
    my $raw = exact($length);
    die "Short GEOS bitmap\n" unless $length >= 6;
    my ($bw, $bh, $compact, $type) = unpack('vvCC', substr($raw,0,6));
    die "Expected uncompressed RGB24 GEOS bitmap\n" unless
        $compact == 0 && ($type & 7) == 3 && !($type & 0x70) &&
        $bw >= $w && $bh >= $h;
    my $offset = $type & 8 ? unpack('v',substr($raw,12,2)) : 6;
    my $stride = $bw*3;
    die "Short native bitmap pixels\n" if $offset + $stride*$bh > $length;
    for my $row (0..$h-1) {
        substr($rgb, (($y+$row)*$width+$x)*3, $w*3) =
            substr($raw, $offset+$row*$stride, $w*3);
    }
}
die "Unexpected capture trailer\n" if read($in, my $extra, 1);
close $in;
my $ppm = "$output.ppm";
open my $out, '>:raw', $ppm or die $!;
print {$out} "P6\n$width $height\n255\n", $rgb;
close $out or die $!;
system('convert', $ppm, $output) == 0 or die "ImageMagick conversion failed\n";
unlink $ppm;
print "Decoded actual GEOS view: $width x $height, $count tiles -> $output\n";
