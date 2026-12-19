#!/usr/bin/env perl
use strict;
use warnings;
use FindBin;
open my $file, '<', "$FindBin::Bin/../upstream/hat-tables.h" or die $!;
my $text = do { local $/; <$file> };
$text =~ s{/\*.*?\*/}{}gs;
my $count = 0;
while ($text =~ /static const (?:KitemapEntry|MetamapEntry)[^{]*\{(.*?)\};/sg) {
    for my $value ($1 =~ /-?\d+/g) {
        die "Hat table value exceeds signed byte: $value\n" if $value < -128 || $value > 127;
        $count++;
    }
}
die "No hat table values found\n" unless $count;
print "PASS: $count hat table fields fit signed bytes\n";
