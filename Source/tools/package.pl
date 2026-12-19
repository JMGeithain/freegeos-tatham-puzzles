#!/usr/bin/env perl
use strict;
use warnings;
use FindBin;
use Cwd qw(abs_path);
use File::Path qw(make_path remove_tree);
use File::Copy qw(copy);
use File::Find;
use File::Basename qw(dirname);
use Digest::SHA;

my $root = abs_path("$FindBin::Bin/..");
my $test_skip = qr{(?:^|/)(?:(?:[a-z0-9]+-)*(?:build|bin)(?:-[a-z0-9]+)*|attempts?|attempt-\d+|probe-results)(?:/|$)|(?:^|/)ui-check/mines(?:/|$)|(?:^|/)map-check/busy(?:/|$)|(?:^|/)(?:ui-check|map-check)/(?:puzzle\.(?:c|goc|obj|rsc)|game(?:cfg\.h|icon\.goh|text\.goh)|(?:pzuitest|uimap)\.(?:geo|gp|sym)|(?:compile|goc|glue)\.log|pixel-review\.lst)$};
if (@ARGV) {
    die "Usage: $0 [--check-exclusions]\n"
        unless @ARGV == 1 && $ARGV[0] eq '--check-exclusions';
    for my $path (qw(animation-check/build/fifteen/puzzle.goc
        animation-check/build-full/blackbox/puzzle.goc animation-check/bin-full/ac00.geo
        menu-check/bin-en/mc04.geo menu-check/build-oracle/oracle-test
        map-check/attempts/old-point-api.TXT lowmem-results/attempt-1/LM00.TXT
        ui-check/gameicon.goh map-check/pixel-review.lst
        map-check/busy/uimbusy.geo)) {
        die "Should exclude $path\n" unless $path =~ $test_skip;
    }
    for my $path (qw(animation-check/build-animation-check.pl
        animation-check/flash-helpers/map.inc animation-check/results/AC15.TXT
        menu-check/results/MC00.TXT menu-check/check-menu-results.pl
        map-check/build-map-check.pl map-check/results/MAPCHK.TXT
        lowmem-results/LM00.TXT build-en-0.3.log)) {
        die "Should retain $path\n" if $path =~ $test_skip;
    }
    print "PASS release exclusions: generated files removed; sources and final reports retained\n";
    exit;
}
my $name = 'Tatham-Puzzles-PCGEOS-0.3';
my $out = "$root/../dist";
my $release = "$out/$name";
make_path($out);
remove_tree($release) if -d $release;
make_path($release);

sub put {
    my ($src, $dst) = @_;
    die "Missing $src\n" unless -f $src;
    make_path(dirname($dst));
    copy($src, $dst) or die "$src -> $dst: $!";
    chmod((stat($src))[2] & 0777, $dst) or die "chmod $dst: $!";
}
sub tree {
    my ($src, $dst, $skip) = @_;
    find({no_chdir => 1, wanted => sub {
        my $path = $File::Find::name;
        (my $relative = $path) =~ s/^\Q$src\E\/?//;
        if (-d $path && $skip && $relative =~ $skip) { $File::Find::prune = 1; return; }
        return unless -f $path;
        return if $skip && $relative =~ $skip;
        put($path, "$dst/$relative");
    }}, $src);
}

put("$root/README.txt", "$release/README.txt");
put("$root/README-DE.txt", "$release/README-DE.txt");
put("$root/LICENSE.txt", "$release/LICENSE.txt");
put("$root/README.txt", "$release/Source/README.txt");
put("$root/README-DE.txt", "$release/Source/README-DE.txt");
put("$root/LICENSE.txt", "$release/Source/LICENSE.txt");
open my $catalog, '<', "$root/icons/catalog.tsv" or die $!;
<$catalog>;
my @games;
while (<$catalog>) {
    chomp; my ($game, $title, $geode, $token) = split /\t/;
    for my $language (qw(English Deutsch)) {
        my $bin = $language eq 'English' ? 'bin' : 'bin-de';
        my $binary = "$root/$bin/$geode.geo";
        open my $b, '<:raw', $binary or die $!;
        read($b, my $magic, 4) == 4 or die "Truncated $binary\n";
        die "Invalid GEOS header: $binary\n" unless $magic eq "\xc7E\xc1S";
        close $b;
        put($binary, "$release/Install/$language/WORLD/PUZZLES/$geode.geo");
        put("$root/$bin/$geode.sym", "$release/Debug/$language/$geode.sym");
    }
    push @games, [$game, $title, $geode, $token];
}
die "Expected 40 games\n" unless @games == 40;
put("$root/icons/catalog.tsv", "$release/GAMES.tsv");
tree("$root/upstream", "$release/Source/upstream");
tree("$root/geos", "$release/Source/geos", qr{(?:^|/)(?:document-methods\.inc)$});
tree("$root/tools", "$release/Source/tools");
tree("$root/localization", "$release/Source/localization");
tree("$root/icons", "$release/Source/icons");
tree("$root/docs", "$release/Source/docs");
tree("$root/docs/games", "$release/Manuals/English");
tree("$root/docs/games-de", "$release/Manuals/Deutsch");
tree("$root/tests", "$release/Source/tests",
    $test_skip);
put("$root/icons/contact-sheet.png", "$release/Icons/large-preview.png");
put("$root/icons/contact-sheet-small.png", "$release/Icons/ISUI-preview.png");
tree("$root/screenshots", "$release/Screenshots") if -d "$root/screenshots";
for my $file (qw(results.log generation-results.log allocator-results.log
    native-callbacks.log callback-results.log native-results.tsv preset-inventory.tsv
    save-results.log source-rebuild.log source-rebuild-0.2.log
    lowmem-telemetry-results.log lowmem-parser-host-results.log
    build-en-0.3.log build-de-0.3.log build-en-0.3-final.log
    build-de-0.3-final.log number-format-results.log localization-results.log)) {
    put("$root/tests/$file", "$release/Verification/$file");
}
tree("$root/tests/native-results", "$release/Verification/native-results");
tree("$root/tests/lowmem-results", "$release/Verification/lowmem-results", $test_skip);
put("$root/tests/lowmem-results.tsv", "$release/Verification/lowmem-results.tsv");
put("$root/tests/lowmem-results-summary.txt", "$release/Verification/lowmem-results-summary.txt");
put("$root/tests/lowmem-README.txt", "$release/Verification/lowmem-method.txt");
put("$root/docs/VERIFICATION.txt", "$release/Verification/README.txt");
put("$root/docs/VERIFICATION-0.2.txt", "$release/Verification/baseline-0.2.txt");
for my $check (qw(menu-check map-check animation-check)) {
    my $results = "$root/tests/$check/results";
    die "Missing final native results: $results\n" unless -d $results;
    tree($results, "$release/Verification/$check", $test_skip);
}
# The first archive supplies Source for the independent rebuild. Repack after it.
put("$root/tests/source-rebuild-0.3.log", "$release/Verification/source-rebuild-0.3.log")
    if -f "$root/tests/source-rebuild-0.3.log";
put("$root/tests/ui-check/UICHK.TXT", "$release/Verification/UICHK.TXT");

open my $sizes, '>', "$release/Verification/resource-sizes.tsv" or die $!;
print {$sizes} "language\tgame\tdgroup_plus_stack_bytes\tresource_bytes\tfixed_bytes\texecutable_bytes\n";
for my $g (@games) {
    my ($game, $title, $geode) = @$g;
  for my $language (qw(English Deutsch)) {
    my $build = $language eq 'English' ? 'build' : 'build-de';
    my $bin = $language eq 'English' ? 'bin' : 'bin-de';
    open my $lf, '<', "$root/$build/$game/glue.log" or die $!;
    my $log = do { local $/; <$lf> };
    my ($data) = $log =~ /^dgroup\s+(\d+)/m;
    my ($stack) = $log =~ /Uninitialized data\/stack: (\d+) bytes/;
    my ($resources, $fixed) = $log =~ /Total size: (\d+) bytes\s+Fixed size: (\d+) bytes/;
    die "Missing link metrics for $game\n" unless defined $fixed && defined $stack && defined $data;
    die "DGROUP overflow: $game\n" if $data + $stack > 65535;
    print {$sizes} join("\t", $language, $game, $data+$stack, $resources, $fixed,
        -s "$root/$bin/$geode.geo"), "\n";
  }
}
close $sizes;

my @files;
find({no_chdir => 1, wanted => sub { push @files, $File::Find::name if -f $_; }}, $release);
open my $hashes, '>', "$release/SHA256SUMS" or die $!;
for my $file (sort @files) {
    open my $fh, '<:raw', $file or die $!;
    my $digest = Digest::SHA->new(256)->addfile($fh)->hexdigest;
    (my $relative = $file) =~ s/^\Q$release\E\///;
    print {$hashes} "$digest  $relative\n";
}
close $hashes;
my $zip = "$out/$name.zip";
unlink $zip if -e $zip;
chdir $out or die $!;
system('zip', '-q', '-r', $zip, $name) == 0 or die "zip failed\n";
print "$zip\n";
