#!/usr/bin/env perl
use strict; use warnings; use Cwd qw(abs_path); use FindBin; use File::Copy qw(copy); use File::Path qw(make_path); use JSON::PP;
my $root=abs_path("$FindBin::Bin/../..");
my $work=abs_path("$root/..");
my $sdk=$ENV{GEOS_SDK}||"$work/sdk-research/sdk";
my $source=$ENV{GEOS_SOURCE}||"$work/sdk-research/pcgeos-src";
my $ow=$ENV{WATCOM}||"$work/sdk-research/ow";
my $tools=$ENV{GEOS_TOOLS}||"$work/sdk-research/bin";
my $game=shift(@ARGV)||'fifteen';
die "Usage: $0 [game]\n" if @ARGV || $game!~/^[a-z]+$/ || !-f "$root/build/$game/$game.gp";
my $out=$game eq 'fifteen' ? $FindBin::Bin : "$FindBin::Bin/$game";
my $checker=$game eq 'fifteen' ? 'pzuitest' : substr("ui$game",0,8);
make_path($out);
sub writefile {my($path,$text)=@_;open my$f,'>:raw',$path or die$!;print $f $text;close$f;}
sub run {my($log,@cmd)=@_;my$pid=fork();defined$pid or die$!;if(!$pid){open STDOUT,'>',$log or die$!;open STDERR,'>&',STDOUT;exec @cmd;die$!;}waitpid($pid,0);open my$f,'<',$log or die$!;my$t=do{local$/;<$f>};if($?||$t=~/(?:^Error\b|errors? found|Assertion Failed|ABNORMAL TERMINATION)/m){die$t."\n$log\n";}}
open my$in,'<',"$root/geos/puzzle.goc" or die$!;my$goc=do{local$/;<$in>};close$in;
$goc=~s/\@class PuzzleProcessClass, GenProcessClass;/\@class PuzzleProcessClass, GenProcessClass;\n\@message void MSG_PZ_UI_CHECK_STEP();/ or die "Process class injection failed";
$goc=~s/(\@object (?:GenPrimaryClass|PuzzlePrimaryClass) PuzzlePrimary = \{)/$1\n    HINT_DISPLAY_NOT_MAXIMIZED_ON_STARTUP;/ or die "Primary injection failed";
open my$add,'<',"$FindBin::Bin/ui-check.inc" or die$!;$goc.=do{local$/;<$add>};close$add;
writefile("$out/puzzle.goc",$goc);
open my$cfg,'<',"$root/build/$game/gamecfg.h" or die$!;my$c=do{local$/;<$cfg>};close$cfg;
my($title)=$c=~/^#define PUZZLE_TITLE "([^"]+)"/m;
my($token)=$c=~/^#define PUZZLE_TOKEN "PZ([^"]+)"/m;
die "Missing game title or token\n" unless defined($title) && defined($token);
$title.=' UI Check';$token=$game eq 'fifteen' ? 'PZUT' : "UI$token";
$c=~s/^#define PUZZLE_TITLE .*/#define PUZZLE_TITLE "$title"/m;
$c=~s/^#define PUZZLE_TOKEN .*/#define PUZZLE_TOKEN "$token"/m;
my$category=$game eq 'fifteen' ? 'TathamUITest' : "TathamUITest$game";
$c=~s/^#define PUZZLE_CATEGORY .*/#define PUZZLE_CATEGORY "$category"/m;
$c.="\n#define UI_CHECK_MINES 1\n" if $game eq 'mines';
writefile("$out/gamecfg.h",$c);writefile("$out/gametext.goh",'@visMoniker PuzzleTextMoniker = "'.$title.'";'."\n");
copy("$root/icons/$game.goh","$out/gameicon.goh")or die$!;
run("$out/goc.log","$tools/goc",'-cw','-D__GEOS__',"-I$root/geos/include","-I$root/upstream","-I$root/geos","-I$out","-I$FindBin::Bin","-I$sdk/CInclude","-I$sdk/CInclude/Ansi",'-w','-l','-o',"$out/puzzle.c","$out/puzzle.goc");
my@opaque=qw(game_params game_state game_ui game_drawstate frontend midend blitter document random_state drawing psdata DSF tdq tree234_Tag node234_Tag tree234 node234 vector penrose_legacy_state PenroseTriangle Spectre Point Coord);
run("$out/compile.log","$ow/binl64/wcc",'-q','-za99','-D__GEOS__','-D__WATCOM__','-DNO_STDINT_H','-DNO_TGMATH_H','-w2','-fpc','-zu','-of','-of+','-ol','-ol+','-s','-ecc','-zp1','-ei','-zdp','-d2','-hc','-ml','-ntPUZZLECODE',(map{"-D$_=${_}_pzuitest"}@opaque),"-i=$root/geos/include","-i=$root/upstream","-i=$root/geos","-i=$out","-i=$sdk/CInclude","-i=$source/CInclude","-i=$sdk/CInclude/Ansi","-i=$ow/h","-fo=$out/puzzle.obj","$out/puzzle.c");
open my$gp,'<',"$root/build/$game/$game.gp"or die$!;my$p=do{local$/;<$gp>};close$gp;
$p=~s/^name .*/name $checker.app/m;$p=~s/^longname .*/longname "$title"/m;$p=~s/^tokenchars .*/tokenchars "$token"/m;
my@obj=("$out/puzzle.obj",map{"$root/build/$_.obj"}qw(draw save errors));
my%segments=map{$_=>1}$p=~/^resource (\w+) code /mg;
open my$index,'-|',$^X,"$root/geos/object-info.pl",glob("$root/build/engine/*.obj") or die$!;
my$metadata=decode_json(do{local$/;<$index>});close$index or die "object-info failed\n";
for my$path(sort keys%$metadata) {
    next unless grep{$_->{bytes} && $_->{class} eq 'CODE' && $segments{$_->{name}}}@{$metadata->{$path}{segments}};
    push@obj,$path;
    for my$segment(@{$metadata->{$path}{segments}}) {
        next unless $segment->{bytes} && $segment->{class} eq 'CODE';
        next if $segment->{name}=~/^_BOGUS/ || $segments{$segment->{name}}++;
        $p.="resource $segment->{name} code read-only shared\n";
    }
}
writefile("$out/$checker.gp",$p);
run("$out/glue.log","$tools/glue",'-m',"-L$sdk/Installed/Include",'-Og',"$out/$checker.gp",'-o',"$out/$checker.geo",@obj);
print "$out/$checker.geo\n";
