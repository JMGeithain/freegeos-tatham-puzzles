#!/usr/bin/perl
use strict;
use warnings;
use FindBin;
use Cwd qw(abs_path);
use File::Path qw(make_path);

my $root=abs_path("$FindBin::Bin/..");
my $work=abs_path("$root/..");
my $sdk=$ENV{GEOS_SDK}||"$work/sdk-research/sdk";
my $source=$ENV{GEOS_SOURCE}||"$work/sdk-research/pcgeos-src";
my $ow=$ENV{WATCOM}||"$work/sdk-research/ow";
my $tools=$ENV{GEOS_TOOLS}||"$work/sdk-research/bin";
my $out="$root/build-check/fatal-smoke";
make_path($out);
sub run {system(@_)==0 or die "Build failed: @_\n";}
run("$tools/goc",'-cw',"-I$sdk/CInclude","-I$root/geos",'-o',
    "$out/fataltest.c","$FindBin::Bin/fataltest.goc");
for my $name (qw(fataltest errors)) {
    my $input=$name eq 'errors'?"$root/geos/errors.c":"$out/fataltest.c";
    run("$ow/binl64/wcc",'-q','-D__GEOS__','-D__WATCOM__','-w2','-fpc',
        '-zu','-of','-of+','-ol','-ol+','-s','-ecc','-zp1','-ei','-zdp',
        '-d2','-hc','-ml','-nt'.uc($name).'CODE',"-i=$root/geos",
        "-i=$sdk/CInclude","-i=$source/CInclude","-i=$sdk/CInclude/Ansi",
        "-i=$ow/h","-fo=$out/$name.obj",$input);
}
open my $gp,'>',"$out/pzfatal.gp" or die $!;
print $gp <<'GP';
name pzfatal.app
longname "Puzzle Failure Test"
type appl, process, single
class FatalTestProcessClass
appobj FatalTestApp
tokenchars "PZFT"
tokenid 0
heapspace 2000
stack 8000
library geos
library ui
resource AppResource ui-object
resource Interface ui-object
resource FATALTESTCODE code read-only shared
resource ERRORSCODE code read-only shared
GP
close $gp;
run("$tools/glue",'-m',"-L$sdk/Installed/Include",'-Og',"$out/pzfatal.gp",
    '-o',"$out/pzfatal.geo","$out/fataltest.obj","$out/errors.obj");
die "No test geode created\n" unless -s "$out/pzfatal.geo";
print "Built $out/pzfatal.geo\n";
