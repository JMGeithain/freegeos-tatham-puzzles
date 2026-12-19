#!/usr/bin/env perl
use strict;
use warnings;
use FindBin;
use Cwd qw(abs_path);
use File::Path qw(make_path);
my $formats = @ARGV && $ARGV[0] eq '--formats';
shift @ARGV if $formats;
die "Usage: $0 [--formats]\n" if @ARGV;
my $root = abs_path("$FindBin::Bin/..");
my $work = abs_path("$root/..");
my $sdk = $ENV{GEOS_SDK} || "$work/sdk-research/sdk";
my $source = $ENV{GEOS_SOURCE} || "$work/sdk-research/pcgeos-src";
my $watcom = $ENV{WATCOM} || "$work/sdk-research/ow";
my $tools = $ENV{GEOS_TOOLS} || "$work/sdk-research/bin";
my $out = "$FindBin::Bin/lowmem-scanf".($formats ? '-formats' : '')."-build";
make_path($out);
sub writefile { my ($path, $text) = @_; open my $f, '>:raw', $path or die $!; print {$f} $text; close $f; }
my $goc = <<'GOC';
@include <stdapp.goh>
#include <file.h>
#include <timer.h>
#include <Ansi/stdio.h>
#include <Ansi/string.h>
@class ScanProcessClass, GenProcessClass;
@message void MSG_SCAN_RUN();
@endc
@classdecl ScanProcessClass, neverSaved;
@start AppResource;
@object GenApplicationClass ScanApp = {
    GI_visMoniker = "Native scanf probe";
    GI_comp = @ScanPrimary;
    gcnList(MANUFACTURER_ID_GEOWORKS, GAGCNLT_WINDOWS) = @ScanPrimary;
}
@end AppResource;
@start Interface;
@object GenPrimaryClass ScanPrimary = { }
@end Interface;
static FileHandle reportH;
static char lineBuffer[192];
static void _pascal Report(const char *name, int result, char c, int x, int y, int n)
{
    sprintf(lineBuffer, "%s result=%d char=%u x=%d y=%d n=%d\r\n", name,
        result, (unsigned char)c, x, y, n);
    FileWrite(reportH, lineBuffer, strlen(lineBuffer), FALSE);
    FileCommit(reportH, FALSE);
}
@method ScanProcessClass, MSG_GEN_PROCESS_OPEN_APPLICATION
{
    word timerID;
    @callsuper();
    TimerStart(TIMER_EVENT_ONE_SHOT, ConstructOptr(GeodeGetProcessHandle(), 0),
        60, MSG_SCAN_RUN, 0, &timerID);
}
@method ScanProcessClass, MSG_SCAN_RUN
{
    char c;
    int x, y, n, result;
    FilePushDir(); FileSetCurrentPath(SP_DOCUMENT, "");
    reportH=FileCreate("LMSCAN.TXT", FCF_NATIVE | FILE_CREATE_TRUNCATE |
        FILE_ACCESS_W | FILE_DENY_NONE, 0);
    if (reportH) {
        c='?'; x=y=n=-9;
        result=sscanf("W,2,3", "%c,%d,%d%n", &c, &x, &y, &n);
        Report("range-old",result,c,x,y,n);
        c='W'; x=y=n=-9;
        result=sscanf(",2,3", ",%d,%d%n", &x, &y, &n); n++;
        Report("range-consume-char",result,c,x,y,n);
        c='?'; x=y=n=-9;
        result=sscanf("S2,3", "%c%d,%d%n", &c, &x, &y, &n);
        Report("tracks-old",result,c,x,y,n);
        c='S'; x=y=n=-9;
        result=sscanf("2,3", "%d,%d%n", &x, &y, &n); n++;
        Report("tracks-consume-char",result,c,x,y,n);
        c='?'; x=y=n=-9;
        result=sscanf("1,2,3", "%c,%d,%d", &c, &x, &y);
        Report("unruly-old",result,c,x,y,n);
        c='1'; x=y=n=-9;
        result=sscanf(",2,3", ",%d,%d", &x, &y);
        Report("unruly-consume-char",result,c,x,y,n);
        c='?'; x=y=n=-9;
        result=sscanf("C2,3", "%c%d,%d", &c, &x, &y);
        Report("signpost-old",result,c,x,y,n);
        c='C'; x=y=n=-9;
        result=sscanf("2,3", "%d,%d", &x, &y);
        Report("signpost-consume-char",result,c,x,y,n);
        FileClose(reportH,FALSE); reportH=0;
    }
    FilePopDir();
    @call ScanApp::MSG_GEN_APPLICATION_SET_STATE(AS_QUITTING | AS_QUIT_DETACHING, 0);
    @send process::MSG_META_DETACH(0, (optr)0);
}
GOC
if ($formats) {
    $goc =~ s/Native scanf probe/Native scanf formats/g;
    $goc =~ s/LMSCAN\.TXT/LMSCAN2.TXT/;
    $goc =~ s/int x, y, n, result;/int x, y, n, result;\n    long longValue;\n    unsigned int hx, hy, hz;/;
    my $extra = <<'EXTRA';
        x=y=n=-9;
        result=sscanf("12,-3", "%d,%d%n", &x, &y, &n);
        Report("int-signed-n",result,'?',x,y,n);
        longValue=0; n=-9;
        result=sscanf("-123456", "%ld%n", &longValue, &n);
        sprintf(lineBuffer,"long-signed-n result=%d long=%ld n=%d\r\n",result,longValue,n);
        FileWrite(reportH,lineBuffer,strlen(lineBuffer),FALSE); FileCommit(reportH,FALSE);
        hx=hy=hz=0;
        result=sscanf("12abEF", "%2x%2x%2x", &hx, &hy, &hz);
        sprintf(lineBuffer,"hex-width result=%d x=%u y=%u z=%u\r\n",result,hx,hy,hz);
        FileWrite(reportH,lineBuffer,strlen(lineBuffer),FALSE); FileCommit(reportH,FALSE);
EXTRA
    $goc =~ s/(        FileClose\(reportH,FALSE\);)/$extra$1/;
}
writefile("$out/lowmemscanf.goc", $goc);
my $gp = <<'GP';
name lmscan.app
longname "Native scanf probe"
type appl, process, single
class ScanProcessClass
appobj ScanApp
tokenchars "LMSC"
tokenid 0
heapspace 4000
stack 2000
library geos
library ui
library ansic
resource AppResource ui-object
resource Interface ui-object
resource SCANPROBE code read-only shared
GP
my $geode = $formats ? 'lmscan2' : 'lmscan';
if ($formats) {
    $gp =~ s/lmscan\.app/lmscan2.app/;
    $gp =~ s/Native scanf probe/Native scanf formats/;
    $gp =~ s/LMSC/LMS2/;
}
writefile("$out/lowmemscanf.gp", $gp);
system("$tools/goc", '-cw', '-D__GEOS__', "-I$sdk/CInclude", "-I$sdk/CInclude/Ansi",
    '-w', '-l', '-o', "$out/lowmemscanf.c", "$out/lowmemscanf.goc") == 0 or die "GOC failed\n";
system("$watcom/binl64/wcc", '-q', '-za99', '-D__GEOS__', '-D__WATCOM__', '-fpc', '-zu',
    '-of', '-s', '-ecc', '-zp1', '-ei', '-zdp', '-d2', '-hc', '-ml', '-ntSCANPROBE',
    "-i=$sdk/CInclude", "-i=$source/CInclude", "-i=$sdk/CInclude/Ansi", "-i=$watcom/h", "-fo=$out/lowmemscanf.obj",
    "$out/lowmemscanf.c") == 0 or die "C compile failed\n";
system("$tools/glue", '-m', "-L$sdk/Installed/Include", '-Og', "$out/lowmemscanf.gp",
    '-o', "$out/$geode.geo", "$out/lowmemscanf.obj") == 0 or die "Link failed\n";
print "Built $out/$geode.geo; longname Native scanf ".($formats ? 'formats' : 'probe').
    "; report DOCUMENT/".($formats ? 'LMSCAN2.TXT' : 'LMSCAN.TXT')."\n";
