#!/usr/bin/env perl
use strict;
use warnings;
use FindBin;
use Cwd qw(abs_path);
use Digest::SHA qw(sha256_hex);
use JSON::PP;
use Getopt::Long qw(GetOptions);
my $root=abs_path("$FindBin::Bin/../..");
my $results="$FindBin::Bin/results";
my $postfix="$results/postfix-cpu-max/raw";
my $numfix="$results/numfix-cpu-max/raw";
GetOptions('postfix=s'=>\$postfix,'numfix=s'=>\$numfix)
 or die"Usage: $0 [--postfix complete-report-directory] [--numfix complete-report-directory]\n";
die"Unexpected arguments\n" if @ARGV;
die"Post-fix report directory is required\n" if $postfix eq '';
$postfix=abs_path($postfix) or die"Post-fix report directory does not exist\n";
die"Post-fix selection requires complete AC10.TXT and AC31.TXT\n"
 unless -f "$postfix/AC10.TXT" && -f "$postfix/AC31.TXT";
die"Numeric-fix report directory is required\n" if $numfix eq '';
$numfix=abs_path($numfix) or die"Numeric-fix report directory does not exist\n";
for my$name(qw(AC18.TXT AC19.TXT AC25.TXT AC16.TXT AC39.TXT)) {
 die"Numeric-fix selection requires complete AC18/19/25/16/39.TXT\n"
  unless -f "$numfix/$name";
}
sub readfile {my($p)=@_;open my$f,'<:raw',$p or die"$p: $!";local$/;return<$f>;}
sub writefile {my($p,$t)=@_;open my$f,'>:raw',$p or die"$p: $!";print{$f}$t;close$f or die$!;}
my @catalog=split/\n/,readfile("$root/icons/catalog.tsv");shift@catalog;
my %retry=map{$_=>1}qw(bridges flip mines net netslide range undead untangle);
my %numericGame=map{$_=>1}qw(net netslide rect mines untangle);
my(@paths,@provenance);my($pixelPass,$pixelFail,$rawFail)=(0,0,0);
for my$i(0..$#catalog){
 my($game)=split/\t/,$catalog[$i];my$name=sprintf('AC%02d.TXT',$i);
 my$isNumeric=$numfix ne '' && $numericGame{$game};
 my$isPostfix=$postfix ne '' && ($game eq 'inertia' || $game eq 'solo');
 my$set=$isNumeric?'numfix-cpu-max':$isPostfix?'postfix-cpu-max':$retry{$game}?'retry-cpu-max':'final-cpu-max';
 my$path=$isNumeric?"$numfix/$name":$isPostfix?"$postfix/$name":"$results/$set/raw/$name";
 my$text=readfile($path);
 die"Wrong game in $path\n"unless$text=~/^START \Q$game\E native production timer\/Gr animation profile\r?$/m;
 die"Incomplete $path\n"unless$text=~/^(?:PASS|FAIL) ANIMATION CHECK COMPLETE\r?$/m;
 die"Missing retry marker $path\n"if$retry{$game}&&$text!~/^PROFILE .* trial=\d/m;
 $pixelPass+=()=$text=~/^PASS settled native pixels exactly equal forced full redraw\r?$/mg;
 $pixelFail+=()=$text=~/^FAIL settled native pixels exactly equal forced full redraw\r?$/mg;
 $rawFail++if$text=~/^FAIL ANIMATION CHECK COMPLETE\r?$/m;
 push@paths,$path;push@provenance,[$game,$set,$path,sha256_hex($text)];
}
open my$pipe,'-|',$^X,"$FindBin::Bin/summarize-animation-check.pl",'--strict','--json',@paths or die$!;
my$json=do{local$/;<$pipe>};close$pipe;my$strict=$?>>8;
die"Analyzer execution failed ($strict)\n"if$strict>1;
my$j=decode_json($json);
$j->{authoritative_report_selection}=$numfix ne ''?
 '29 first-pass reports plus 4 corrected retries plus 2 post-fix reports plus 5 numeric-fix reports; original reports retained':
 '30 first-pass reports plus 8 corrected retries plus 2 post-fix reports; original reports retained';
$j->{qualification_pending_games}=$numfix ne ''?[]:[qw(net netslide rect mines untangle)];
$j->{numeric_formatter_reexecution_scope}=$numfix ne ''?
 'Only Net, Netslide, Rect, Mines and Untangle rerun after formatter changes; 35 reports retained based on unchanged drawing/timer function bodies, not reexecution of every rebuilt GEO':
 'Five-game numeric-formatter delta native run pending; prior measured reports retained';
$j->{native_strict_exit}=$strict;$j->{exact_pixel_comparisons_passed}=$pixelPass;
$j->{exact_pixel_comparisons_failed}=$pixelFail;$j->{native_failed_complete_reports}=$rawFail;
writefile("$results/authoritative-summary.json",JSON::PP->new->canonical->pretty->encode($j));
writefile("$results/authoritative-reports.tsv","game\trun\treport\tsha256\n".join('',map{join("\t",@$_)."\n"}@provenance));
my@motion=qw(blackbox cube fifteen flip inertia net netslide sixteen twiddle untangle);
sub row {my($game,$mode,$operation,$trial)=@_;return(grep{$_->{game}eq$game&&$_->{mode}eq$mode&&$_->{kind}eq'legal-move'&&$_->{pass}eq'timing'&&($_->{operation}||0)==$operation&&($_->{trial}||0)==$trial}@{$j->{profiles}})[0];}
sub value {my($p,$key)=@_;return'N/A'unless$p&&defined$p->{$key};return sprintf('%.3f',$p->{$key});}
my$table="game\tnormal_undo_fps\tmax_first_undo_fps\tmax_repeat_undo_fps\tmax_repeat_redo_fps\tmax_first_intermediate_frames\tmax_first_draw_ticks\tqualification_note\n";
for my$game(@motion){my$n=row($game,'normal',1,0);my$m=row($game,'max',$game eq'blackbox'?3:1,0);my$u=row($game,'max',1,1);my$r=row($game,'max',2,2);
 my$note=$game eq'blackbox'?'max uses fresh keyboard laser feedback':$game eq'net'?'corrected 32-bit render flags; original Net obsolete':$game eq'untangle'?($m->{profile_status}eq'FAIL'?'FAIL first maximized Undo coverage; warm results do not waive cold failure':'current cold sample measured; prior cold failures retained in earlier runs'):'measured cadence; requested 30Hz is not guaranteed';
 $table.=join("\t",$game,value($n,'observed_fps'),value($m,'observed_fps'),value($u,'observed_fps'),value($r,'observed_fps'),$m->{advancing_intermediate},$m->{max_draw_ticks},$note)."\n";
}
writefile("$results/cadence.tsv",$table);
my$out="game\tmode\tkind\tvariant\toperation\ttrial\tnative_timer_cadence_fps\tmean_draw_ticks\tmax_draw_ticks\n";
for my$p(sort{$a->{observed_fps}<=>$b->{observed_fps}}grep{$_->{pass}eq'timing'&&defined$_->{observed_fps}}@{$j->{profiles}}){$out.=join("\t",@$p{qw(game mode kind variant operation)},defined$p->{trial}?$p->{trial}:0,sprintf('%.3f',$p->{observed_fps}),sprintf('%.3f',$p->{mean_draw_ticks}),$p->{max_draw_ticks})."\n";}
writefile("$results/timing-outliers.tsv",$out);
my$visual=grep{($_->{visual_evidence_status}||'')eq'PASS'}@{$j->{profiles}};
my$phases=grep{($_->{evidence_method}||'')eq'reviewed-backend-phase'}@{$j->{profiles}};
print"reports=40 profiles=$j->{profiles_reported} strict_exit=$strict failed_profiles=$j->{failed_profiles} exact_pixels_pass=$pixelPass exact_pixels_fail=$pixelFail visual_pass=$visual reviewed_phases=$phases\n";
