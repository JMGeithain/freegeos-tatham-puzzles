#!/usr/bin/env perl
use strict;
use warnings;
use FindBin;
use Cwd qw(abs_path);
use File::Path qw(make_path);

# Reuse the native runner and build procedure; only the allocator adapter,
# scheduling, report names and optional chain differ from the baseline test.
my $testRoot = abs_path("$FindBin::Bin/..");
my $workRoot = abs_path("$testRoot/..");
my $sdkPath = $ENV{GEOS_SDK} || "$workRoot/sdk-research/sdk";
my $owPath = $ENV{WATCOM} || "$workRoot/sdk-research/ow";
my $outputPrefix = $ENV{LOWMEM_OUTPUT_PREFIX} || 'lowmem';
die "LOWMEM_OUTPUT_PREFIX must be a lowmem test basename\n"
    unless $outputPrefix =~ /^lowmem(?:-[a-z0-9]+)*$/;
my $testOut = "$testRoot/tests/$outputPrefix-build";
my $heapspace = $ENV{LOWMEM_HEAPSPACE} || 16000;
my $delay = $ENV{LOWMEM_DELAY_TICKS} || 60;
my $chain = $ENV{LOWMEM_CHAIN} ? 1 : 0;
@ARGV = grep {
    if ($_ eq '--chain') { $chain = 1; 0 }
    elsif ($_ eq '--isolated') { $chain = 0; 0 }
    else { 1 }
} @ARGV;
die "LOWMEM_HEAPSPACE must be 1..65535\n"
    unless $heapspace =~ /^\d+$/ && $heapspace > 0 && $heapspace <= 65535;
die "LOWMEM_DELAY_TICKS must be 1..3600\n"
    unless $delay =~ /^\d+$/ && $delay > 0 && $delay <= 3600;
make_path($testOut);

open my $input, '<:raw', "$testRoot/tests/nativecheck.goc" or die $!;
my $source = do { local $/; <$input> };
close $input;
$source =~ s/#include <thread.h>/#include <thread.h>\n#include <timer.h>\n#include <sysstats.h>\n#include "lowmem.h"/
    or die "Native include injection failed\n";
$source =~ s/static char \*savedID;/static char *savedID;\nstatic dword lowMemStart;\nstatic dword lowMemLast;\nstatic char lowMemLine[256];/
    or die "Native telemetry globals injection failed\n";
$source =~ s/static void _pascal Report\(const char \*text\)\n\{/static void _pascal Report(const char *text)\n{\n    LowMemStats stats;\n    dword now;/
    or die "Native report injection failed\n";
$source =~ s/(FileCommit\(reportH, FALSE\);)/$1\n        LowMemGetStats(\&stats);\n        now=TimerGetCount();\n        sprintf(lowMemLine, "ARENAS live=%lu peak=%lu handles=%u peak_handles=%u allocs=%lu frees=%lu elapsed_ticks=%lu phase_ticks=%lu largest_free_raw=%lu",\n            stats.liveBytes, stats.peakBytes, stats.liveHandles, stats.peakHandles,\n            stats.allocations, stats.releases, now-lowMemStart, now-lowMemLast,\n            SysGetInfo(SGIT_LARGEST_FREE_BLOCK));\n        lowMemLast=now;\n        FileWrite(reportH, lowMemLine, strlen(lowMemLine), FALSE);\n        FileWrite(reportH, "\\r\\n", 2, FALSE);\n        FileCommit(reportH, FALSE);/
    or die "Native memory report injection failed\n";
$source =~ s/\{\n    \@callsuper\(\);\n    \@send process::MSG_NATIVE_CHECK_RUN\(\);\n\}/\{\n    word timerID;\n    \@callsuper();\n    TimerStart(TIMER_EVENT_ONE_SHOT, ConstructOptr(GeodeGetProcessHandle(), 0),\n        $delay, MSG_NATIVE_CHECK_RUN, 0, \&timerID);\n\}/
    or die "Native scheduling injection failed\n";
$source =~ s/(FilePushDir\(\); FileSetCurrentPath\(SP_DOCUMENT, ""\);\n    reportH=FileCreate)/lowMemStart=lowMemLast=TimerGetCount();\n    $1/
    or die "Native start timer injection failed\n";
$source =~ s/(    GeodeHandle next;)/$1\n    LowMemStats finalStats;/
    or die "Native final stats declaration injection failed\n";
$source =~ s/(    VMClose\(saveH, FALSE\); saveH=0; FileDelete\(TEST_SAVE\);)/$1\n    LowMemGetStats(\&finalStats);\n    Check(finalStats.allocations>=finalStats.releases \&\&\n        finalStats.allocations-finalStats.releases==finalStats.liveHandles,\n        "Arena allocation balance failed");\n#if TEST_MINES_CACHE\n    Check(finalStats.liveHandles<=3 \&\& finalStats.liveBytes==8192UL*finalStats.liveHandles,\n        "Unexpected Mines corner-cache arenas");\n#else\n    Check(finalStats.liveBytes==0 \&\& finalStats.liveHandles==0,\n        "Engine arenas remained after cleanup");\n#endif/
    or die "Native cleanup assertion injection failed\n";
open my $generated, '>:raw', "$testRoot/tests/lowmemcheck.goc" or die $!;
print {$generated} $source;
close $generated;

my @opaque = qw(game_params game_state game_ui game_drawstate frontend midend
    blitter document random_state drawing psdata DSF tdq tree234_Tag node234_Tag
    tree234 node234 vector penrose_legacy_state PenroseTriangle Spectre Point Coord);
my @command = ("$owPath/binl64/wcc", '-q', '-za99', '-D__GEOS__', '-D__WATCOM__',
    '-DNO_STDINT_H', '-DNO_TGMATH_H', '-w2', '-fpc', '-zu', '-of', '-of+', '-ol',
    '-ol+', '-s', '-ecc', '-zp1', '-ei', '-zdp', '-d2', '-hc', '-ml', '-ntALLOCCODE',
    (map { "-D$_=${_}_lowmemalloc" } @opaque), "-i=$testRoot/geos/include",
    "-i=$testRoot/tests", "-i=$testRoot/upstream", "-i=$sdkPath/CInclude",
    "-i=$sdkPath/CInclude/Ansi", "-i=$owPath/h",
    "-fo=$testOut/lowmem-alloc.obj", "$testRoot/tests/lowmem-alloc.c");
system(@command) == 0 or die "Low-memory allocator compilation failed\n";

open my $builderIn, '<:raw', "$testRoot/tests/build-native-checks.pl" or die $!;
my $builder = do { local $/; <$builderIn> };
close $builderIn;
$builder =~ s{tests/native-build}{tests/$outputPrefix-build}g;
$builder =~ s{tests/native-bin}{tests/$outputPrefix-bin}g;
$builder =~ s{\$FindBin::Bin/nativecheck\.goc}{\$FindBin::Bin/lowmemcheck.goc}g;
$builder =~ s{("-I\$root/geos",)}{$1"-I\$root/tests",}g;
$builder =~ s{("-i=\$root/geos",)}{$1"-i=\$root/tests",}g;
$builder =~ s{my \@objects=glob "\$root/build/engine/\*\.obj";}
    {my \@objects=grep { !m{/alloc\\.obj\$} } glob "\$root/build/engine/*.obj";\npush \@objects, "\$root/tests/$outputPrefix-build/lowmem-alloc.obj";}
    or die "Native allocator object replacement failed\n";
$builder =~ s{"Native check \$games\[\$i\+1\]"}{"Lowmem check \$games[\$i+1]"}g;
$builder =~ s{my \$next=\$i<\$\#games\?}{my \$next=$chain \&\& \$i<\$#games?}
    or die "Native chain option injection failed\n";
$builder =~ s/Native engine check:/Low-memory native engine check:/g;
$builder =~ s/Native check /Lowmem check /g;
$builder =~ s/PN%02d/LM%02d/g;
$builder =~ s/nt%02d/lm%02d/g;
$builder =~ s/NT%02d/LM%02d/g;
$builder =~ s/heapspace 16000/heapspace $heapspace/g;
# Evaluate the unchanged build loop with its normal lexical environment.
eval $builder;
die $@ if $@;
