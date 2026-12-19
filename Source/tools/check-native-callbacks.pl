#!/usr/bin/env perl
use strict;
use warnings;
use FindBin;
use File::Path qw(make_path);
use File::Temp qw(tempfile);
use Cwd qw(abs_path);

my $root = abs_path("$FindBin::Bin/..");
my $watcom = $ENV{WATCOM} || "$root/../sdk-research/ow";
my $wdis = $ENV{WDIS} || "$watcom/binl64/wdis";
my @objects = @ARGV ? @ARGV : glob("$root/build/engine/*.obj");
die "No native engine objects found; build them first\n" unless @objects;
my $directory = "$root/build/callback-audit";
make_path($directory);
my $failures = 0;
my $count = 0;

for my $object (@objects) {
    my ($temp, $path) = tempfile('disassembly-XXXXXX', SUFFIX => '.dis',
                               DIR => $directory, UNLINK => 1);
    close $temp;
    system($wdis, $object, "-l=$path") == 0 or die "Cannot disassemble $object\n";
    die "Disassembler produced no output for $object\n" unless -s $path;
    open my $input, '<', $path or die "$path: $!";
    while (my $line = <$input>) {
        # USE16 switch tables use near WORD jumps. A raw FAR/DWORD call or
        # jump through memory bypasses GEOS movable-resource bookkeeping.
        if ($line =~ /\b(?:call|jmp)\s+(?:dword|far)\s+ptr\s+.*\[/i) {
            print "FAIL $object: $line";
            $failures++;
        }
    }
    close $input;
    unlink $path;
    $count++;
}

print "$count native engine objects inspected\n";
print "$failures unwrapped indirect far CALL/JMP instructions\n";
die "Native callback audit failed\n" if $failures;
print "PASS: native engine callbacks use GEOS trampolines\n";
