#!/usr/bin/env perl
use strict;
use warnings;
use FindBin;

my $busy = @ARGV && $ARGV[0] eq '--busy' ? shift(@ARGV) : '';
die "Usage: $0 [--busy]\n" if @ARGV;

# Reuse the production UI check's native build/link driver.
open my $in, '<', "$FindBin::Bin/../ui-check/build-ui-check.pl" or die $!;
my $builder = do { local $/; <$in> };
close $in;
$builder =~ s/my \$game=shift\(\@ARGV\)\|\|'fifteen';/my \$game='map';/
    or die "Map game selection injection failed\n";
$builder =~ s{my \$out=\$game eq 'fifteen' \? \$FindBin::Bin : "\$FindBin::Bin/\$game";}
    {my \$out=\$FindBin::Bin;}
    or die "Map output injection failed\n";
$builder =~ s/MSG_PZ_UI_CHECK_STEP/MSG_PZ_MAP_CHECK_STEP/g;
$builder =~ s/ui-check\.inc/map-check.inc/g;
if ($busy) {
    $builder =~ s{my \$out=\$FindBin::Bin;}{my \$out="\$FindBin::Bin/busy";}
        or die "Busy output injection failed\n";
    $builder =~ s{my \$checker=.*?;}{my \$checker='uimbusy';}
        or die "Busy checker injection failed\n";
    $builder =~ s/map-check\.inc/busy-check.inc/g;
    $builder =~ s/\$title\.=' UI Check';/\$title='Map Busy Check';/
        or die "Busy title injection failed\n";
    my $cleanup = <<'CLEANUP';
$goc =~ s/void _pascal PuzzleFatalPrepare\(void\)\n\{/static void _pascal BusyEmergency(void);\nvoid _pascal PuzzleFatalPrepare(void)\n{\n    BusyEmergency();/
    or die "Busy fatal cleanup injection failed\n";
$goc =~ s/(\@method PuzzleProcessClass, MSG_GEN_PROCESS_CLOSE_APPLICATION\n\{)/$1\n    BusyEmergency();/
    or die "Busy close cleanup injection failed\n";
writefile("$out/puzzle.goc",$goc);
CLEANUP
    $builder =~ s{writefile\("\$out/puzzle.goc",\$goc\);}{$cleanup}
        or die "Busy emergency cleanup injection failed\n";
}
$builder =~ s{writefile\("\$out/\$checker.gp",\$p\);}
    {for my \$class (qw(PuzzleApplicationClass PuzzlePrimaryClass PuzzleDialogClass PuzzleDocumentGroupClass)) {
        \$p.="export \$class\\n" unless \$p =~ /^export \$class\$/m;
    }
    writefile("\$out/\$checker.gp",\$p);}
    or die "Map class exports injection failed\n";
eval $builder;
die $@ if $@;
