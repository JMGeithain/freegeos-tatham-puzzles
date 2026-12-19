#!/usr/bin/env perl
use strict;
use warnings;
use FindBin;
use Cwd qw(abs_path);
use File::Path qw(make_path);
use JSON::PP;
my $root=abs_path("$FindBin::Bin/..");
my $work=abs_path("$root/..");
my $sdk=$ENV{GEOS_SDK}||"$work/sdk-research/sdk";
my $source=$ENV{GEOS_SOURCE}||"$work/sdk-research/pcgeos-src";
my $ow=$ENV{WATCOM}||"$work/sdk-research/ow";
my $tools=$ENV{GEOS_TOOLS}||"$work/sdk-research/bin";
my @games=qw(blackbox bridges cube dominosa fifteen filling flip flood galaxies guess inertia keen lightup loopy magnets map mines mosaic net netslide palisade pattern pearl pegs range rect samegame signpost singles sixteen slant solo tents towers tracks twiddle undead unequal unruly untangle);
my %game=map {$_=>1} @games;
my %wanted=map {$_=>1} @ARGV;
my $out="$root/tests/native-build";
my $bin="$root/tests/native-bin";
make_path($out,$bin);
sub run {
    my ($log,@cmd)=@_;
    my $pid=fork(); defined($pid) or die $!;
    if (!$pid) { open STDOUT,'>',$log or die $!; open STDERR,'>&',STDOUT or die $!; exec @cmd; die $!; }
    waitpid($pid,0);
    if ($?) { open my $f,'<',$log; print STDERR do {local $/;<$f>}; die "Build failed: $log\n"; }
    open my $f,'<',$log; my $text=do {local $/;<$f>};
    if ($text =~ /(?:^Error\b|errors? found|ABNORMAL TERMINATION|Assertion Failed)/m) {die "$log\n$text";}
}
sub textfile {my($p,$s)=@_;open my $f,'>:raw',$p or die $!;print $f $s;close $f;}
my @objects=glob "$root/build/engine/*.obj";
push @objects,"$root/build/save.obj";
open my $read,'-|',$^X,"$root/geos/object-info.pl",@objects or die $!;
my $metadata=decode_json(do {local $/;<$read>});close $read;
my %providers;
for my $p (sort keys %$metadata) {
    (my $n=$p)=~s{.*/}{};$n=~s/\.obj$//;next if $game{$n};
    $providers{$_}=$p for @{$metadata->{$p}{exports}};
}
for my $i (0..$#games) {
    my $name=$games[$i];next if @ARGV && !$wanted{$name};
    my $dir="$out/$name";make_path($dir);
    my $next=$i<$#games?"Native check $games[$i+1]":'';
    my $requireUndo=$name=~/^(range|tracks|unruly)$/?1:0;
    my $signpostUnlink=$name eq 'signpost'?1:0;
    my $minesCache=$name eq 'mines'?1:0;
    textfile("$dir/nativetitle.goh", '@visMoniker NativeCheckTitle = "Native engine check: '.$name.'";'."\n");
    textfile("$dir/nativecfg.h",sprintf("#define TEST_TITLE \"Native engine check: %s\"\n#define TEST_REPORT \"PN%02d.TXT\"\n#define TEST_SAVE \"PN%02d.VM\"\n#define TEST_NEXT \"%s\"\n#define TEST_REQUIRE_UNDO %d\n#define TEST_SIGNPOST_UNLINK %d\n#define TEST_MINES_CACHE %d\n",$name,$i,$i,$next,$requireUndo,$signpostUnlink,$minesCache));
    run("$dir/goc.log","$tools/goc",'-cw','-D__GEOS__',"-I$root/geos/include","-I$root/upstream","-I$root/geos","-I$dir","-I$sdk/CInclude","-I$sdk/CInclude/Ansi",'-w','-l','-o',"$dir/nativecheck.c","$FindBin::Bin/nativecheck.goc");
    my @opaque=qw(game_params game_state game_ui game_drawstate frontend midend blitter document random_state drawing psdata DSF tdq tree234_Tag node234_Tag tree234 node234 vector penrose_legacy_state PenroseTriangle Spectre Point Coord);
    run("$dir/compile.log","$ow/binl64/wcc",'-q','-za99','-D__GEOS__','-D__WATCOM__','-DNO_STDINT_H','-DNO_TGMATH_H','-w2','-fpc','-zu','-of','-of+','-ol','-ol+','-s','-ecc','-zp1','-ei','-zdp','-d2','-hc','-ml','-ntNATIVECHECKCODE',(map {"-D$_=${_}_nativecheck"} @opaque),"-i=$root/geos/include","-i=$root/upstream","-i=$root/geos","-i=$dir","-i=$sdk/CInclude","-i=$source/CInclude","-i=$sdk/CInclude/Ansi","-i=$ow/h","-fo=$dir/nativecheck.obj","$dir/nativecheck.c");
    open my $r,'-|',$^X,"$root/geos/object-info.pl","$dir/nativecheck.obj" or die $!;
    my $ui=decode_json(do {local $/;<$r>});close $r; @{$metadata}{keys %$ui}=values %$ui;
    my %selected=map {$_=>1} ("$dir/nativecheck.obj","$root/build/engine/$name.obj","$root/build/save.obj");
    my $changed=1;
    while($changed) {
        $changed=0;my %defined;
        for my $p(keys %selected){$defined{$_}=1 for @{$metadata->{$p}{exports}};}
        for my $p(keys %selected){for my $sym(@{$metadata->{$p}{imports}}){
            next if $defined{$sym};my $provider=$providers{$sym};
            if($provider && !$selected{$provider}){$selected{$provider}=1;$changed=1;}
        }}
    }
    my (%segments,%far_segments);
    for my $p(keys %selected){for my $s(@{$metadata->{$p}{segments}}){
        $far_segments{$s->{name}}=1 if $s->{class} eq 'FAR_DATA' && $s->{bytes};
        $segments{$s->{name}}=1 if $s->{class} eq 'CODE' && $s->{bytes} && $s->{name}!~/^_BOGUS/;
    }}
    my $gp=sprintf("name nt%02d.app\nlongname \"Native check %s\"\ntype appl, process, single\nclass NativeCheckProcessClass\nappobj NativeCheckApp\ntokenchars \"NT%02d\"\ntokenid 0\nheapspace 16000\nstack 8000\nlibrary geos\nlibrary ui\nlibrary ansic\nresource AppResource ui-object\nresource Interface ui-object\n",$i,$name,$i);
    $gp.="resource $_ code read-only shared\n" for sort keys %segments;
    $gp.="resource $_ data read-only shared fixed\n" for sort keys %far_segments;
    my $gpfile="$dir/nativecheck.gp";textfile($gpfile,$gp);
    my $geode=sprintf("$bin/nt%02d.geo",$i);
    run("$dir/glue.log","$tools/glue",'-m',"-L$sdk/Installed/Include",'-Og',$gpfile,'-o',$geode,"$dir/nativecheck.obj",sort grep {$_ ne "$dir/nativecheck.obj"} keys %selected);
    die "Missing $geode" unless -s $geode;
    print "$name $geode\n";
}
