#!/usr/bin/env perl
use strict; use warnings; use Cwd qw(abs_path); use FindBin;
use File::Copy qw(copy); use File::Path qw(make_path); use Getopt::Long qw(GetOptions); use JSON::PP;
my ($chain,$evidence,$suite,$subcost,$quick,$phase,$repeats,$netSmoke,$settled)=(0,1,'',0,0,0,0,0,0);
GetOptions('chain'=>\$chain,'evidence!'=>\$evidence,'suite=s'=>\$suite,'subcost'=>\$subcost,'quick'=>\$quick,'reviewed-phase-evidence'=>\$phase,'warm-repeats'=>\$repeats,'net-lock-smoke'=>\$netSmoke,'settled-max'=>\$settled) or die "Usage: $0 [--chain] [--no-evidence] [--suite name] [--subcost] [--quick] [--reviewed-phase-evidence] [--warm-repeats] [--net-lock-smoke] [--settled-max] [games]\n";
die "Invalid suite name\n" unless $suite =~ /^[a-z0-9-]*$/;
my $root=abs_path("$FindBin::Bin/../.."); my $work=abs_path("$root/..");
my $sdk=$ENV{GEOS_SDK}||"$work/sdk-research/sdk";
my $source=$ENV{GEOS_SOURCE}||"$work/sdk-research/pcgeos-src";
my $ow=$ENV{WATCOM}||"$work/sdk-research/ow";
my $tools=$ENV{GEOS_TOOLS}||"$work/sdk-research/bin";
my $suffix=$suite ne ''?"-$suite":'';
my $out="$FindBin::Bin/build$suffix"; my $bin="$FindBin::Bin/bin$suffix"; make_path($out,$bin);
sub readfile {my($p)=@_;open my$f,'<:raw',$p or die "$p: $!";local$/;return <$f>;}
sub writefile {my($p,$t)=@_;open my$f,'>:raw',$p or die "$p: $!";print{$f}$t;close$f or die$!;}
sub run {my($log,@cmd)=@_;my$pid=fork();defined($pid)or die$!;if(!$pid){open STDOUT,'>',$log or die$!;open STDERR,'>&',STDOUT;exec @cmd;die$!;}waitpid($pid,0);my$status=$?;my$t=readfile($log);die "$log\n$t" if$status||$t=~/(?:^Error\b|errors? found|Assertion Failed|ABNORMAL TERMINATION)/m;}
my@lines=split/\n/,readfile("$root/icons/catalog.tsv");shift@lines;
my@catalog=map{[split/\t/]}@lines;my%catalog=map{$_->[0]=>$_}@catalog;
my@games=@ARGV?map{$catalog{$_}||die "Unknown game $_\n"}@ARGV:@catalog;
my%support;@lines=split/\n/,readfile("$FindBin::Bin/animation-support.tsv");shift@lines;
for(@lines){my@row=split/\t/;$support{$row[0]}=\@row;}
my@opaque=qw(game_params game_state game_ui game_drawstate frontend midend blitter document random_state drawing psdata DSF tdq tree234_Tag node234_Tag tree234 node234 vector penrose_legacy_state PenroseTriangle Spectre Point Coord);
my$midend=-f"$root/build/engine-src/midend.c"?"$root/build/engine-src/midend.c":"$root/upstream/midend.c";
writefile("$out/midend-profile.c",readfile($midend)."\n".readfile("$root/tests/menu-check/midend-query.inc")."\n".readfile("$FindBin::Bin/midend-animation.inc"));
run("$out/midend-profile.log","$ow/binl64/wcc",'-q','-za99','-D__GEOS__','-D__WATCOM__','-DNO_STDINT_H','-DNO_TGMATH_H','-w2','-fpc','-zu','-of','-of+','-ol','-ol+','-s','-ecc','-zp1','-ei','-zdp','-d2','-hc','-ml','-ntMIDENDCODE',(map{"-D$_=${_}_acprofile"}@opaque),"-i=$root/geos/include","-i=$root/upstream","-i=$root/geos","-i=$root/tests/menu-check","-i=$sdk/CInclude","-i=$sdk/CInclude/Ansi","-i=$ow/h","-fo=$out/midend-profile.obj","$out/midend-profile.c");
if($subcost){
 my$draw=readfile("$root/geos/draw.c");
 $draw=~s{#include "draw.h"}{#include "draw.h"\n#include <timer.h>\n#include "draw-profile.h"\nstatic AnimDrawProfile acDrawProfile;};
 $draw=~s{(    word textWidth, baseline, height;)}{$1\n    dword acSubcostStarted;};
 $draw=~s{(    word r, g, b;)}{$1\n    dword acColourStarted;};
 $draw=~s{(    if \(index < 0 \|\| index >= drawP->ncolours\)\n        return;)}{$1\n    acDrawProfile.colourRequests++;} or die"colour request instrumentation failed\n";
 $draw=~s{    if \(drawP->lastColour\[target\] == index\)\n        return;}{    if (drawP->lastColour[target] == index) {\n        acDrawProfile.colourSuppressed++;\n        return;\n    }} or die"colour cache instrumentation failed\n";
 $draw=~s{(    if \(target == 0\)\n        GrSetAreaColor)}{    acColourStarted = TimerGetCount();\n$1} or die"colour setter start instrumentation failed\n";
 $draw=~s{(        GrSetTextColor\(drawP->gs, CF_RGB, r, g, b\);)}{$1\n    acDrawProfile.colourNative++;\n    acDrawProfile.colourTicks += TimerGetCount() - acColourStarted;} or die"colour setter end instrumentation failed\n";
 $draw=~s{(    GrSetFont\(drawP->gs,.*?;)}{    acSubcostStarted = TimerGetCount();\n$1\n    acDrawProfile.fontCalls++;\n    acDrawProfile.fontTicks += TimerGetCount() - acSubcostStarted;}s or die"font instrumentation failed\n";
 $draw=~s{(    textWidth = GrTextWidth\(drawP->gs,.*?;)}{    acSubcostStarted = TimerGetCount();\n$1\n    acDrawProfile.widthCalls++;\n    acDrawProfile.widthTicks += TimerGetCount() - acSubcostStarted;}s or die"width instrumentation failed\n";
 $draw=~s{(        baseline = .*?;\n        height = .*?;)}{        acSubcostStarted = TimerGetCount();\n$1\n        acDrawProfile.metricCalls += 2;\n        acDrawProfile.metricTicks += TimerGetCount() - acSubcostStarted;}s or die"metrics instrumentation failed\n";
 $draw=~s{(    GrDrawText\(drawP->gs,.*?;)}{    acSubcostStarted = TimerGetCount();\n$1\n    acDrawProfile.textCalls++;\n    acDrawProfile.textTicks += TimerGetCount() - acSubcostStarted;}s or die"text instrumentation failed\n";
 for my$pair(['start_draw','start'],['end_draw','end'],['rect','rect'],['line','line'],['polygon','polygon'],['circle','circle']){
  my($function,$field)=@$pair;
  $draw=~s{(static void geos_\Q$function\E\(.*?\n\{)(.*?)(\n\})}{my($a,$b,$c)=($1,$2,$3);$b="\n    dword acPrimitiveStarted;".$b;$b=~s{(    drawP = context\(dr\);)}{"    acPrimitiveStarted = TimerGetCount();\n    acDrawProfile.${field}Calls++;\n".$1}e or die"primitive start failed $function\n";$a.$b."\n    acDrawProfile.${field}Ticks += TimerGetCount() - acPrimitiveStarted;".$c;}se or die"primitive instrumentation failed $function\n";
 }
 $draw.="\n#pragma code_seg(\"DRAWPROFILECODE\")\nvoid _pascal AnimDrawProfileReset(void) { memset(&acDrawProfile,0,sizeof(acDrawProfile)); }\nvoid _pascal AnimDrawProfileQuery(AnimDrawProfile *result) { *result=acDrawProfile; }\n";
 writefile("$out/draw-profile.c",$draw);
 run("$out/draw-profile.log","$ow/binl64/wcc",'-q','-za99','-D__GEOS__','-D__WATCOM__','-DNO_STDINT_H','-DNO_TGMATH_H','-w2','-fpc','-zu','-of','-of+','-ol','-ol+','-s','-ecc','-zp1','-ei','-zdp','-d2','-hc','-ml','-ntDRAWCODE',(map{"-D$_=${_}_DRAW"}@opaque),"-i=$root/geos/include","-i=$root/upstream","-i=$root/geos","-i=$FindBin::Bin","-i=$sdk/CInclude","-i=$sdk/CInclude/Ansi","-i=$ow/h","-fo=$out/draw-profile.obj","$out/draw-profile.c");
}
open my$pipe,'-|',$^X,"$root/geos/object-info.pl",glob("$root/build/engine/*.obj")or die$!;
my$metadata=decode_json(do{local$/;<$pipe>});close$pipe or die"object-info failed\n";
for my$index(0..$#games){
 my($game)=@{$games[$index]};my$ci=0;$ci++while$catalog[$ci][0]ne$game;
 my$name=sprintf('ac%02d',$ci);my$next=$chain&&$index<$#games?"Animation check $games[$index+1][0]":'';
 my$previous='';
 if($chain&&$index>0){my$previousIndex=0;$previousIndex++while$catalog[$previousIndex][0]ne$games[$index-1][0];$previous=sprintf('ac%02d    ',$previousIndex);}
 my$dir="$out/$game";make_path($dir);my$goc=readfile("$root/geos/puzzle.goc");
 my$segment=uc($game);$segment=~s/[^A-Z0-9]/_/g;
 writefile("$dir/game-profile.c",readfile("$root/upstream/$game.c")."\n".readfile("$FindBin::Bin/flash-helpers/$game.inc"));
 run("$dir/game-profile.log","$ow/binl64/wcc",'-q','-za99','-D__GEOS__','-D__WATCOM__','-DNO_STDINT_H','-DNO_TGMATH_H','-w2','-fpc','-zu','-of','-of+','-ol','-ol+','-s','-ecc','-zp1','-ei','-zdp','-d2','-hc','-ml',"-nt${segment}CODE",(map{"-D$_=${_}_$segment"}@opaque),"-i=$root/geos/include","-i=$root/upstream","-i=$root/geos","-i=$sdk/CInclude","-i=$sdk/CInclude/Ansi","-i=$ow/h","-fo=$dir/game-profile.obj","$dir/game-profile.c");
 $goc=~s/\@class PuzzleProcessClass, GenProcessClass;/\@class PuzzleProcessClass, GenProcessClass;\n\@message void MSG_AC_STEP();/ or die"Process injection failed\n";
 $goc=~s/(\@object (?:GenPrimaryClass|PuzzlePrimaryClass) PuzzlePrimary = \{)/$1\n    HINT_DISPLAY_NOT_MAXIMIZED_ON_STARTUP;/ or die"Primary hint failed\n";
 $goc=~s/(\@include "gamecfg.h")/$1\nstatic void _pascal ACFrameBefore(dword now, float elapsed);\nstatic void _pascal ACFrameDrawDone(void);\nstatic void _pascal ACFrameAfter(void);\nstatic void _pascal ACProcessDetach(void);/ or die"Hook declaration failed\n";
 if($settled){
  $goc=~s/(\@include "gamecfg.h")/$1\nstatic void _pascal ACPaintComplete(void);/;
  $goc=~s{(static void _pascal Repaint\(Boolean force\)\n\{)(.*?)(\n\})}{$1.$2."\n    ACPaintComplete();".$3;}se or die"Repaint hook failed\n";
  $goc=~s{(\@method PuzzleProcessClass, MSG_META_EXPOSED\s*\{)(.*?)(\n\})}{$1.$2."\n    ACPaintComplete();".$3;}se or die"Expose hook failed\n";
 }
 $goc=~s/(\@method PuzzleProcessClass, MSG_GEN_PROCESS_CLOSE_APPLICATION\s*\{\n)/$1    ACProcessDetach();\n/ or die"Detach hook failed\n";
 $goc=~s/(\@method PuzzleProcessClass, MSG_PZ_TICK\s*\{)(.*?)(\n\})/my($a,$b,$c)=($1,$2,$3);$b=~s{(    fe.lastTick = now;)}{$1\n    ACFrameBefore(now, elapsed);} or die"Before hook failed\n";$b=~s{(    RefreshControls\(\);)}{    ACFrameDrawDone();\n$1\n    ACFrameAfter();} or die"After hook failed\n";$a.$b.$c;/se or die"Timer injection failed\n";
 $goc.="\n\@include \"animationcheck.inc\"\n";writefile("$dir/puzzle.goc",$goc);
 my$cfg=readfile("$root/build/$game/gamecfg.h");
 $cfg=~s/^#define PUZZLE_TITLE .*/#define PUZZLE_TITLE "Animation check $game"/m;
 $cfg=~s/^#define PUZZLE_TOKEN .*/#define PUZZLE_TOKEN "\U$name\E"/m;
 $cfg=~s/^#define PUZZLE_CATEGORY .*/#define PUZZLE_CATEGORY "AnimationCheck$game"/m;
 $cfg.=sprintf("\n#define AC_GAME \"%s\"\n#define AC_REPORT \"AC%02d.TXT\"\n#define AC_FILENAME \"Animation %s\"\n#define AC_NEXT \"%s\"\n#define AC_EVIDENCE %d\n#define AC_CLASS \"%s\"\n#define AC_HAS_ANIMATION %d\n#define AC_HAS_FLASH %d\n",$game,$ci,$game,$next,$evidence,@{$support{$game}}[1,2,3]);
 $cfg.="#define AC_FLASH_VARIANTS ".($game eq 'map'?3:$game=~/^(flood|inertia|mines)$/?2:$support{$game}[3]?1:0)."\n";
 $cfg.="#define AC_SUBCOST $subcost\n#define AC_QUICK $quick\n";
 $cfg.="#define AC_PREVIOUS \"$previous\"\n";
 my%reviewedPhase=(bridges=>150,flip=>105,net=>105,netslide=>105,range=>210,undead=>210);
 $cfg.="#define AC_EVIDENCE_PHASE_MS ".($phase?($reviewedPhase{$game}||0):0)."\n#define AC_WARM_REPEATS $repeats\n#define AC_NET_LOCK_SMOKE ".($netSmoke&&$game eq'net'?1:0)."\n";
 $cfg.="#define AC_SETTLED_MAX $settled\n";
 writefile("$dir/gamecfg.h",$cfg);writefile("$dir/gametext.goh",'@visMoniker PuzzleTextMoniker = "Animation check '.$game.'";'."\n");
 copy("$root/icons/$game.goh","$dir/gameicon.goh")or die$!;
 run("$dir/goc.log","$tools/goc",'-cw','-D__GEOS__',"-I$root/geos/include","-I$root/upstream","-I$root/geos","-I$dir","-I$FindBin::Bin","-I$root/tests/menu-check","-I$sdk/CInclude","-I$sdk/CInclude/Ansi",'-w','-l','-o',"$dir/puzzle.c","$dir/puzzle.goc");
 run("$dir/compile.log","$ow/binl64/wcc",'-q','-za99','-D__GEOS__','-D__WATCOM__','-DNO_STDINT_H','-DNO_TGMATH_H','-w2','-fpc','-zu','-of','-of+','-ol','-ol+','-s','-ecc','-zp1','-ei','-zdp','-d2','-hc','-ml','-ntPUZZLECODE',(map{"-D$_=${_}_$name"}@opaque),"-i=$root/geos/include","-i=$root/upstream","-i=$root/geos","-i=$dir","-i=$FindBin::Bin","-i=$root/tests/menu-check","-i=$sdk/CInclude","-i=$source/CInclude","-i=$sdk/CInclude/Ansi","-i=$ow/h","-fo=$dir/puzzle.obj","$dir/puzzle.c");
 my$gp=readfile("$root/build/$game/$game.gp");$gp=~s/^name .*/name $name.app/m;$gp=~s/^longname .*/longname "Animation check $game"/m;$gp=~s/^tokenchars .*/tokenchars "\U$name\E"/m;
 $gp.="resource ANIMATIONCHECKCODE code read-only shared\nresource MCHECKPROFILECODE code read-only shared\nresource ANIMFLASHCODE code read-only shared\n";
 $gp.="resource DRAWPROFILECODE code read-only shared\n" if$subcost;
 my@objects=("$dir/puzzle.obj",$subcost?"$out/draw-profile.obj":"$root/build/draw.obj",map{"$root/build/$_.obj"}qw(save errors));my%segments=map{$_=>1}$gp=~/^resource (\w+) code /mg;
 for my$path(sort keys%$metadata){next unless grep{$_->{bytes}&&$_->{class}eq'CODE'&&$segments{$_->{name}}}@{$metadata->{$path}{segments}};push@objects,$path=~m{/midend\.obj$}?"$out/midend-profile.obj":$path=~m{/\Q$game\E\.obj$}?"$dir/game-profile.obj":$path;}
 writefile("$dir/$name.gp",$gp);run("$dir/glue.log","$tools/glue",'-m',"-L$sdk/Installed/Include",'-Og',"$dir/$name.gp",'-o',"$bin/$name.geo",@objects);
 print "$game $bin/$name.geo longname=Animation check $game report=AC".sprintf('%02d',$ci).".TXT next=$next\n";
}
