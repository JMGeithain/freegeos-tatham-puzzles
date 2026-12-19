#!/usr/bin/perl
use strict;
use warnings;
use FindBin;
use Cwd qw(abs_path);
use File::Path qw(make_path remove_tree);
use File::Copy qw(copy);

# Compile real typed C ASTs with GEOS branches enabled. Replace only the known
# movable-call bridges by opaque external direct calls. Keep their arguments
# and nonconstant returns so no unbridged call disappears through folding.
my $root=abs_path("$FindBin::Bin/..");
my $up="$root/upstream";
my $out="$FindBin::Bin/build-callbacks";
my $shadow="$out/source";
my $objects="$out/objects";
my $gcc=$ENV{CC}||'gcc';
remove_tree($out) if -d $out;
make_path($shadow,$objects);

sub read_text {
    my ($path)=@_;open my $fh,'<:raw',$path or die "$path: $!";
    local $/;return <$fh>;
}
sub write_text {
    my ($path,$text)=@_;open my $fh,'>:raw',$path or die "$path: $!";
    print {$fh} $text;close $fh or die $!;
}

my @common=qw(combi divvy draw-poly drawing dsf findloop grid latin laydomino
    loopgen matching midend misc penrose penrose-legacy random sort tdq tree234
    version hat spectre printing);
my @games=grep {$_ ne 'nullgame'} read_text("$up/CMakeLists.txt")=~/^puzzle\((\w+)/mg;
die "Expected all 40 games\n" unless @games==40;
for my $path (glob "$up/*.[ch]") {
    my ($base)=$path=~m{([^/]+)$};next if $base eq 'puzzles.h';
    copy($path,"$shadow/$base") or die $!;
}
my $header=read_text("$up/puzzles.h");
$header=~s{"\.\./geos/compat\.h"}{"$root/geos/compat.h"};
$header=~s{"\.\./geos/calls\.h"}{"audit-calls.h"};
write_text("$shadow/puzzles.h",$header);
write_text("$shadow/generated-games.h",join('',map {"GAME($_)\n"} @games));
my $macros="extern unsigned long audit_opaque_callback(void);\n".
    "#define C_CALLBACK(ret, routine, ...) ((void)(routine), (void)(__VA_ARGS__), ((ret (*)(void))audit_opaque_callback)())\n";
my $calls=read_text("$root/geos/calls.h");
my $bridge_count=0;
while ($calls=~/^typedef (.*?) \(_cdecl \*Geos_((?:GAMECALL|DRAWCALL)_\w+)\)/mg) {
    $macros.="#define $2(...) ((void)(__VA_ARGS__), (($1 (*)(void))audit_opaque_callback)())\n";
    $bridge_count++;
}
die "No native bridge declarations found\n" unless $bridge_count;
write_text("$shadow/audit-calls.h",$macros);
# compat.c has no dependency on any GEOS declaration, but includes geos.h.
write_text("$shadow/geos.h","/* Host AST audit only. */\n");
my $compat=read_text("$root/geos/compat.c");
$compat=~s{"\.\./upstream/puzzles\.h"}{"puzzles.h"};
write_text("$shadow/geos-compat.c",$compat);

sub compile_ast {
    my ($name)=@_;
    my @command=($gcc,'-std=c99','-O0','-g','-w',"-I$shadow",'-DCOMBINED',
        '-D__GEOS__','-DNO_TGMATH_H','-DHAVE_STDINT_H=1','-D__based(x)=','-D_pascal=',
        '-fdump-tree-original-raw','-c',"$shadow/$name.c",'-o',"$objects/$name.o");
    system(@command)==0 or die "Could not compile AST for $name\n";
}

sub indirect_calls {
    my ($path)=@_;
    my @rows;
    for my $block (split /(?=^;; Function )/m,read_text($path)) {
        my ($function)=$block=~/^;; Function (\S+)/m;next unless $function;
        my %nodes;
        while ($block=~/^\@(\d+)\s+(\w+)\s+(.*?)(?=^\@\d+|\z)/msg) {
            $nodes{$1}={kind=>$2,text=>$3};
        }
        my $describe;
        $describe=sub {
            my ($id,$depth)=@_;return '?' unless $id && $nodes{$id};
            my ($kind,$body)=@{$nodes{$id}}{qw(kind text)};
            return "[$kind]" if $depth>8;
            if ($kind eq 'identifier_node') {
                my ($name)=$body=~/strg:\s*(.*?)\s+lngt:/s;return $name||'?';
            }
            if ($kind=~/^(function_decl|parm_decl|var_decl|field_decl)$/) {
                my ($name)=$body=~/name:\s*\@(\d+)/;return $describe->($name,$depth+1);
            }
            if ($kind eq 'component_ref') {
                my ($a,$b)=$body=~/op 0:\s*\@(\d+)\s+op 1:\s*\@(\d+)/;
                return $describe->($a,$depth+1).'->'.$describe->($b,$depth+1);
            }
            if ($kind eq 'array_ref') {
                my ($a)=$body=~/op 0:\s*\@(\d+)/;return $describe->($a,$depth+1).'[]';
            }
            my ($a)=$body=~/op 0:\s*\@(\d+)/;
            return $describe->($a,$depth+1) if $a;
            return "[$kind]";
        };
        for my $call (grep {$nodes{$_}{kind} eq 'call_expr'} keys %nodes) {
            my ($fn)=$nodes{$call}{text}=~/fn\s*:\s*\@(\d+)/;
            die "Unrecognised call AST in $path: $function\n" unless $fn;
            my $target=$fn;
            while ($nodes{$target}{kind}=~/^(addr_expr|nop_expr|convert_expr|non_lvalue_expr)$/) {
                my ($next)=$nodes{$target}{text}=~/op 0:\s*\@(\d+)/;
                last unless $next;$target=$next;
            }
            next if $nodes{$target}{kind} eq 'function_decl';
            my ($short)=$path=~m{([^/]+)\.c\.\d+t\.original$};
            push @rows,join("\t",$short,$function,$nodes{$target}{kind},$describe->($target,0));
        }
    }
    return @rows;
}

my @sources=(@common,@games,'geos-compat');
compile_ast($_) for @sources;
my @unbridged;
for my $path (glob "$objects/*.original") {push @unbridged,indirect_calls($path);}
my %seen;
@unbridged=sort grep {!$seen{$_}++} @unbridged;
write_text("$out/unbridged.tsv",join('',map {"$_\n"} @unbridged));
if (@unbridged) {
    print STDERR "Unbridged function-pointer calls:\n",join("\n",@unbridged),"\n";
    exit 1;
}

# Positive control: reproduce the missed iterator pattern in a shadow copy.
my $probe=read_text("$up/findloop.c");
my $replaced=$probe=~s/C_CALLBACK\(int, neighbour, ([^,]+), ctx\)/neighbour($1, ctx)/g;
die "Positive control needs updating\n" unless $replaced;
write_text("$shadow/probe-control.c",$probe);
compile_ast('probe-control');
my @probe_files=glob "$objects/probe-control.c.*.original";
die "Missing positive-control AST\n" unless @probe_files==1;
my @probe_calls=indirect_calls($probe_files[0]);
die "Audit missed the raw neighbour callback\n" unless grep {/\tfindloop_run\tparm_decl\tneighbour$/} @probe_calls;
my $result="PASS: ".scalar(@sources)." production units; no unbridged indirect calls.\n".
    "PASS: positive control detects raw findloop neighbour callback.\n";
write_text("$FindBin::Bin/callback-results.log",$result);
print $result;
remove_tree($out) unless $ENV{KEEP_CALLBACK_AST};
