#!/usr/bin/env perl
package PuzzlesLocale;
use strict;
use warnings;
use Encode qw(decode FB_CROAK);
use JSON::PP;
use File::Basename qw(dirname);
use File::Path qw(make_path);

# GEOS SBCS values from the SDK's CInclude/char.h. Source remains ASCII.
my %geos = (0x00c4=>0x80,0x00d6=>0x85,0x00dc=>0x86,
    0x00e4=>0x8a,0x00f6=>0x9a,0x00fc=>0x9f,0x00df=>0xa7,
    0x00e9=>0x8e,0x00e8=>0x8f,0x00e0=>0x88,0x00e2=>0x89,
    0x00ea=>0x90,0x00ee=>0x94,0x00f4=>0x99,0x00fb=>0x9e,
    0x00e7=>0x8d,0x00c9=>0x83,0x00a0=>0xca,0x00b0=>0xa1);
my %plain = (0x2013=>'-',0x2014=>'--',0x2018=>"'",0x2019=>"'",
    0x201a=>"'",0x201c=>'"',0x201d=>'"',0x201e=>'"',0x2026=>'...',
    0x00d7=>'x',0x2190=>'<-',0x2191=>'^',0x2192=>'->',0x2193=>'v',
    0x2264=>'<=',0x2265=>'>=',0x2260=>'!=',0x2022=>'*');
my %mnemonic = ('File'=>'D','Edit'=>'B','Type'=>'T','Help'=>'H',
    'Restart Game'=>'t','Game ID...'=>'I','Random Seed...'=>'Z',
    'About...'=>'r','Exit'=>'B','Undo'=>'R','Redo'=>'W','Solve'=>'L',
    'Presets...'=>'V','Presets'=>'V','Custom...'=>'B','Preferences...'=>'E','How to Play...'=>'S',
    'View'=>'A','Full Screen (F11)'=>'V','Game'=>'S','Options'=>'O',
    'Quick Start'=>'K','Show Quick Start on Startup'=>'K',
    'Show on Startup'=>'B');

sub read_raw {
    my ($path) = @_;
    open my $f, '<:raw', $path or die "$path: $!";
    my $s = do {local $/; <$f>}; close $f;
    return $s;
}
sub write_raw {
    my ($path,$s) = @_;
    make_path(dirname($path));
    open my $f, '>:raw', $path or die "$path: $!";
    print {$f} $s; close $f or die "$path: $!";
}
sub quote_c {
    my ($text) = @_;
    # \r bleibt: Absatzende im GEOS-Hilfetext (0.5)

    my $out = '';
    for my $u (unpack('U*', $text)) {
        if (exists $plain{$u}) {
            for my $c (split //, $plain{$u}) {
                $out .= $c eq '"' ? '\\"' : $c eq '\\' ? '\\\\' : $c;
            }
        } elsif ($u < 128) {
            my $c = chr($u);
            $out .= $c eq '\\' ? '\\\\' : $c eq '"' ? '\\"' :
                $c eq "\n" ? '\\n' : $c eq "\r" ? '\\r' : $c eq "\t" ? '\\t' :
                $u < 32 ? sprintf('\\%03o',$u) : $c;
        } elsif (exists $geos{$u}) {
            $out .= sprintf('\\%03o',$geos{$u});
        } else { die sprintf("Unsupported GEOS text character U+%04X\n",$u); }
    }
    return '"'.$out.'"';
}
sub decode_c {
    my ($s) = @_;
    $s = substr($s,1,length($s)-2);
    $s =~ s/\\\r?\n//g;
    my %esc = ('n'=>"\n",'r'=>"\r",'t'=>"\t",'a'=>chr(7),
        'b'=>chr(8),'f'=>chr(12),'v'=>chr(11));
    $s =~ s{\\(x[0-9a-fA-F]+|[0-7]{1,3}|.)}{do {
        my $e=$1;
        $e =~ /^x/ ? chr(hex(substr($e,1))) : $e =~ /^[0-7]/ ? chr(oct($e)) :
        exists($esc{$e}) ? $esc{$e} : $e}}ges;
    return $s;
}
sub tokens {
    my ($source) = @_;
    my @t;
    while ($source =~ /\G(\/\*.*?\*\/|\/\/[^\n]*|"(?:\\[\s\S]|[^"\\])*"|'(?:\\[\s\S]|[^'\\])*'|[^"'\/]+|\/)/gcs) {
        my $s=$1; my $start=$-[1]; my $end=$+[1];
        push @t, {text=>$s,out=>$s,start=>$start,end=>$end,
            type=>$s =~ /^"/ ? 'string' : $s =~ /^'/ ? 'char' :
                $s =~ m{^/[*\/]} ? 'comment' : 'other'};
    }
    die "Could not tokenize source\n" unless (pos($source)//0)==length($source);
    return \@t;
}
sub literal_groups {
    my ($source) = @_;
    my $t=tokens($source); my @groups;
    for (my $i=0;$i<@$t;$i++) {
        next unless $t->[$i]{type} eq 'string';
        my $end=$i; my $value=decode_c($t->[$i]{text});
        while (1) {
            my $j=$end+1;
            $j++ while $j<@$t && ($t->[$j]{type} eq 'comment' ||
                $t->[$j]{type} eq 'other' && $t->[$j]{text}=~/^\s*$/);
            last unless $j<@$t && $t->[$j]{type} eq 'string';
            $value.=decode_c($t->[$j]{text}); $end=$j;
        }
        push @groups,{first=>$i,last=>$end,text=>$value,start=>$t->[$i]{start},end=>$t->[$end]{end}};
        $i=$end;
    }
    return ($t,\@groups);
}
sub formats {
    my ($s) = @_;
    # Upstream uses "%age" as a literal abbreviation in island labels.
    $s =~ s/%age\b/percentage/g;
    $s =~ s/(?<!%)\b\d+%(?=\s|[.,!;)]|$)/percentage/g;
    my @f=$s=~/(%(?:[-+ #0]*\d*(?:\.\d+)?(?:hh|ll|h|l|L|z|t|j)?[diuoxXfFeEgGaAcspn%]))/g;
    return join("\0",@f);
}
sub dictionaries {
    my ($root) = @_;
    my (%map,%unchanged);
    for my $path (sort glob "$root/localization/*-de.json") {
        next if $path=~/-inventory/;
        my $d=JSON::PP->new->utf8->decode(read_raw($path));
        my $translations=$d->{translations}||{};
        for my $key (keys %$translations) {
            my $value=$translations->{$key}; next unless defined $value;
            my $sourceKey=$key;
            $sourceKey =~ s/^[a-z][a-z0-9_-]*:://;
            die "Conflicting German translation: $key ($path)\n"
                if exists $map{$key} && $map{$key} ne $value;
            die "Printf format changed: $key ($path)\n" if formats($sourceKey) ne formats($value);
            if ($sourceKey=~/^[|:\/;]/) {
                my $sep=substr($sourceKey,0,1);
                if (scalar(()=$sourceKey=~/\Q$sep\E/g)>1) {
                    die "Choice separator/count changed: $key ($path)\n"
                        if substr($value,0,1) ne $sep ||
                        scalar(()=$sourceKey=~/\Q$sep\E/g) != scalar(()=$value=~/\Q$sep\E/g);
                }
            }
            quote_c($value); $map{$key}=$value;
        }
        @unchanged{keys %{$d->{unchanged}||{}}}=values %{$d->{unchanged}||{}};
    }
    return (\%map,\%unchanged);
}
sub translate {
    my ($source,$map,$module) = @_;
    my $prefix=$module.'::';
    my @scoped=grep {index($_,$prefix)==0} keys %$map;
    if (@scoped) {
        my %active=%$map;
        $active{substr($_,length($prefix))}=$map->{$_} for @scoped;
        $map=\%active;
    }
    if ($source =~ /^[ \t]*#define[^\n]*(?<!#)#title\b/m) {
        my %titles;
        while ($source =~ /^[ \t]*#define[ \t]+\w+LIST\s*\([^\n)]+\)[ \t]*\\\r?\n((?:[^\n]*\\\r?\n)*[^\n]*)/mg) {
            my $body=$1;
            while ($body =~ /\b[A-Z_]+\s*,\s*([A-Z][A-Za-z_]*)\s*,/g) {
                $titles{$1}=1;
            }
        }
        my $prefix="#define PZDE_TITLE(x) PZDE_TITLE_ ## x\n";
        for my $title (sort keys %titles) {
            die "Missing macro title translation: $module/$title\n" unless exists $map->{$title};
            $prefix.="#define PZDE_TITLE_$title ".quote_c($map->{$title})."\n";
        }
        $source =~ s/^([ \t]*#define[^\n]*)$/do {
            my $line=$1; $line=~s{(?<!#)#title\b}{PZDE_TITLE(title)}g; $line
        }/mge;
        $source=$prefix.$source;
    }
    my ($t,$groups)=literal_groups($source); my %protected;
    while ($source=~/\bconst\s+(?:struct\s+)?game\s+thegame\s*=\s*\{\s*(")/g) {
        $protected{$-[1]}=1;
    }
    for my $g (@$groups) {
        next if $protected{$g->{start}} || !exists $map->{$g->{text}};
        my $first=$g->{first};
        $t->[$first]{out}=quote_c($map->{$g->{text}});
        $t->[$_]{out}='' for $first+1..$g->{last};
        if ($module eq 'puzzle' && exists $mnemonic{$g->{text}} && $first>=2) {
            my $j=$first-1;
            $j-- while $j>=0 && $t->[$j]{type} ne 'char';
            if ($j>=0 && substr($source,$t->[$j]{end},$g->{start}-$t->[$j]{end})=~/^\s*,\s*$/) {
                $t->[$j]{out}="'".$mnemonic{$g->{text}}."'";
            }
        }
    }
    my $out=join('',map {$_->{out}} @$t);
    if ($module eq 'blackbox') {
        # German "Fehler" has the same singular and plural form.
        $out =~ s/ui->errors\s*>\s*1\s*\?\s*"s"\s*:\s*""/""/g;
    }
    return $out;
}

sub main {
    require Getopt::Long;
    my ($lang,$input,$output,$module,$root,$inventory,$quoteText)=('de','','','','','','');
    Getopt::Long::GetOptions('lang=s'=>\$lang,'input=s'=>\$input,'output=s'=>\$output,
        'module=s'=>\$module,'root=s'=>\$root,'inventory=s'=>\$inventory,
        'quote-text=s'=>\$quoteText) or die "Invalid localization options\n";
    require Cwd; require FindBin;
    $root ||= Cwd::abs_path(dirname(__FILE__).'/..');
    if ($quoteText) {
        my $raw=read_raw($quoteText);
        print quote_c(decode('UTF-8',$raw,FB_CROAK)); return;
    }
    if ($inventory) {
        my %rows;
        for my $name (@ARGV) {
            my $path=$name =~ m{/} ? "$root/$name" : "$root/upstream/$name.c";
            my $s=read_raw($path);
            my ($t,$groups)=literal_groups($s);
            for my $g (@$groups) {
                my $v=$g->{text}; next unless $v=~/[A-Za-z]{3}/ &&
                    ($v=~/\s/ || $v=~/^[A-Z]/ || $v=~/^[:\/]/);
                my $before=substr($s,0,$g->{start}); my $line=1+($before=~tr/\n/\n/);
                my $context=substr($s,rindex($s,"\n",$g->{start})+1,
                    (index($s,"\n",$g->{end})<0?length($s):index($s,"\n",$g->{end}))-
                    rindex($s,"\n",$g->{start})-1);
                push @{$rows{$v}}, {module=>$name,line=>$line,context=>$context};
            }
        }
        write_raw($inventory,JSON::PP->new->ascii->canonical->pretty->encode(\%rows)); return;
    }
    die "Usage: localize.pl --lang en|de --input FILE --output FILE --module NAME\n"
        unless $input && $output && $lang=~/^(?:en|de)$/;
    my $s=read_raw($input);
    if ($lang eq 'de') {my($map)=dictionaries($root);$s=translate($s,$map,$module);}
    write_raw($output,$s);
}
main() unless caller;
1;
