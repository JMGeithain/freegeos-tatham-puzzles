#!/usr/bin/env perl
use strict;
use warnings;
use FindBin;
use Cwd qw(abs_path);
use JSON::PP;

my $root=abs_path("$FindBin::Bin/..");
require "$root/tools/localize.pl";
my ($map,$unchanged)=PuzzlesLocale::dictionaries($root);
sub check {die "FAIL $_[1]\n" unless $_[0];}

my $german=join('',map {chr($_)} (0x00c4,0x00d6,0x00dc,0x00e4,0x00f6,0x00fc,0x00df));
my $encoded=PuzzlesLocale::decode_c(PuzzlesLocale::quote_c($german));
check($encoded eq pack('C*',0x80,0x85,0x86,0x8a,0x9a,0x9f,0xa7),
    'German umlauts and sharp-s use the SDK GEOS SBCS bytes');
my $fixture=<<'C';
/* "Mines" remains a comment. */
const struct game thegame = { "Mines", "mines" };
const char *label = "Mines";
const char *move = "M%d,%d";
const char *keyword = "mines";
const char *error = "This game has no " "additional preferences.";
C
my $localized=PuzzlesLocale::translate($fixture,$map,'mines');
check($localized=~/thegame = \{ "Mines", "mines" \}/,
    'canonical game name and protocol identifier remain English');
check($localized=~/label = "Minen"/,'same word is translated in a display field');
check($localized=~/move = "M%d,%d"/ && $localized=~/keyword = "mines"/,
    'move and saved-preference formats are invariant');
check($localized=~/\/\* "Mines" remains a comment\. \*\//,
    'quoted text in comments is untouched');
check($localized!~/additional preferences/,'adjacent C literals translate as one message');
check(PuzzlesLocale::formats('%ld %2x %% %d%n') eq
    PuzzlesLocale::formats('%ld %2x %% %d%n'),'supported format signature');
check(PuzzlesLocale::formats('%d') ne PuzzlesLocale::formats('%s'),
    'format type change is detected');
check(PuzzlesLocale::formats('5% and 100%') eq '' &&
    PuzzlesLocale::formats('%age of squares') eq '',
    'literal percentages are not treated as printf arguments');
my $macro=<<'C';
#define DIFFLIST(A) \
    A(EASY,Easy,e) \
    A(HARD,Hard,h)
#define TITLE(upper,title,lower) #title,
#define ENCODE(upper,title,lower) #lower
const char *titles[] = { DIFFLIST(TITLE) };
const char *codes = DIFFLIST(ENCODE);
C
my $macrode=PuzzlesLocale::translate($macro,$map,'example');
check($macrode=~/#define PZDE_TITLE_Easy "Einfach"/ &&
    $macrode=~/#define PZDE_TITLE_Hard "Schwer"/,
    'stringified display names receive German literals');
check($macrode=~/#define ENCODE\(upper,title,lower\) #lower/,
    'stringified protocol values are unchanged');
my $moniker=PuzzlesLocale::translate("GI_visMoniker = 'I', \"Game ID...\";",$map,'puzzle');
check($moniker=~/= 'I', "Spiel-ID\.\.\."/,'German menu mnemonic occurs in its label');
my $front=PuzzlesLocale::translate(PuzzlesLocale::read_raw("$root/geos/puzzle.goc"),$map,'puzzle');
my %menu;
while ($front=~/\@object\s+\w+\s+(\w+)\s*=\s*\{(.*?)^\}/msg) {
    my ($name,$body)=($1,$2);
    if ($body=~/GI_visMoniker\s*=\s*'(.)',\s*("(?:\\.|[^"\\])*")/) {
        $menu{$name}=[$1,PuzzlesLocale::decode_c($2)];
    }
}
for my $group ([qw(FileMenu EditMenu TypeMenu ViewMenu HelpMenu)],
        [qw(Restart GameID RandomSeed About Exit)], [qw(Undo Redo Solve)],
        [qw(ChooseType Custom Preferences)], [qw(FullScreen)], [qw(Instructions)]) {
    my %used;
    for my $name (@$group) {
        check(exists $menu{$name},"German menu object $name has a mnemonic");
        my ($key,$label)=@{$menu{$name}};
        check(index($label,$key)>=0,"$name mnemonic occurs in its German label");
        check(!$used{lc($key)}++,"$name mnemonic is unique within its menu");
    }
}
my $blackbox=PuzzlesLocale::translate('ui->errors > 1 ? "s" : ""',$map,'blackbox');
check($blackbox eq '""','German Fehler has no English plural-s suffix');
check(PuzzlesLocale::translate('"easy" "medium" "hard"',$map,'bridges') eq
    '"easy" "medium" "hard"','unrelated adjacent source text is not substring-translated');
check(PuzzlesLocale::translate('f("easy", "medium", "hard");',$map,'bridges') eq
    'f("Einfach", "Mittel", "Schwer");','Bridges lowercase preset words are localized');
check(PuzzlesLocale::translate('f("easy", "tricky", "hard");',$map,'lightup') eq
    'f("Einfach", "Knifflig", "Schwer");','Light Up lowercase preset words are localized');
check(PuzzlesLocale::translate('"hard"',$map,'example') eq '"hard"',
    'module-qualified words do not change protocol text in other modules');

my %modules;
my $classified=0;
for my $part(qw(backend-a backend-b common)) {
    my $path="$root/localization/$part-inventory.json";
    my $rows=JSON::PP->new->utf8->decode(PuzzlesLocale::read_raw($path));
    for my $text(keys %$rows) {
        check(exists($map->{$text}) || exists($unchanged->{$text}),
            "unclassified original literal: $part/$text");
        $classified++;
        $modules{$_->{module}}=1 for @{$rows->{$text}};
    }
}
my %missing;
for my $module(sort keys %modules) {
    my $path=$module=~m{/} ? "$root/$module" : "$root/upstream/$module.c";
    my $source=PuzzlesLocale::read_raw($path);
    my ($tokens,$groups)=PuzzlesLocale::literal_groups($source);
    for my $group(@$groups) {
        my $s=$group->{text};
        next unless $s=~/[A-Za-z]{3}/ && ($s=~/\s/ || $s=~/^[A-Z]/ || $s=~/^[:\/]/);
        $missing{$s}{$module}=1 unless exists($map->{$s}) || exists($unchanged->{$s});
    }
    my $de=PuzzlesLocale::translate($source,$map,$module eq 'geos/puzzle.goc' ? 'puzzle' : $module);
    my @enkeys=$source=~/\.(?:kw|choicekws)\s*=\s*("(?:\\.|[^"\\])*")/g;
    my @dekeys=$de=~/\.(?:kw|choicekws)\s*=\s*("(?:\\.|[^"\\])*")/g;
    check(join("\0",@enkeys) eq join("\0",@dekeys),
        "$module preference keywords and choice encodings stay invariant");
}
for my $text(sort keys %missing) {
    die "FAIL unclassified current literal in ".join(',',sort keys %{$missing{$text}}).": $text\n";
}
print 'PASS German localization: '.scalar(keys %$map)." reviewed translations; $classified inventoried literals classified; ".
    scalar(keys %modules)." current modules covered; charset, protocol, formats, macros and mnemonics checked\n";
