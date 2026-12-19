#!/usr/bin/env perl
# Build the SDK's Linux GOC and Glue tools with the 64-bit Open Watcom host tools.
use strict;
use warnings;
use File::Path qw(make_path);
use Cwd qw(abs_path);

my $ow = $ENV{WATCOM} or die "Set WATCOM to the Open Watcom root\n";
my $geos = $ENV{GEOS_SOURCE} or die "Set GEOS_SOURCE to the PC/GEOS source checkout\n";
$ow = abs_path($ow); $geos = abs_path($geos);
my $out = $ENV{GEOS_HOST_OUT} || 'geos-host';
make_path($out); $out = abs_path($out);
my $src = "$geos/Tools";
die "Use dependency paths without whitespace\n" if "$ow$geos$out" =~ /\s/;
my $runner = $ENV{GEOS_I386_RUNNER} || '';
$runner = abs_path($runner) if length $runner;
make_path("$out/bin");
my @flags = ('-q', '-bt=linux', '-D_LINUX', '-w0', '-j', '-zp1',
    "-i=$src/include", "-i=$src/utils", "-i=$ow/lh", "-i=$ow/h");

sub run {
    system(@_) == 0 or die "Command failed: $_[0]\n";
}
sub write_file {
    my ($path, $text) = @_;
    open my $fh, '>:raw', $path or die "$path: $!";
    print {$fh} $text;
    close $fh or die "$path: $!";
}
sub shell_quote {
    my ($text) = @_;
    $text =~ s/'/'"'"'/g;
    return "'$text'";
}
for my $tool (qw(utils goc glue)) {
    make_path("$out/$tool");
    my @files = glob "$src/$tool/*.c";
    push @files, "$src/compat/queue.c" if $tool eq 'utils';
    my @objects;
    for my $file (@files) {
        (my $name = $file) =~ s{.*/}{};
        $name =~ s/\.c$/.o/;
        my $obj = "$out/$tool/$name";
        push @objects, $obj;
        my @extra = $tool eq 'goc' ? qw(-DGOC -DYYDEBUG=1 -DLEXDEBUG=1) : ();
        run("$ow/binl64/wcc386", @flags, "-i=$src/$tool", @extra, "-fo=$obj", $file);
    }
    if ($tool eq 'utils') {
        unlink "$out/utils.lib";
        run("$ow/binl64/wlib", '-q', '-n', "$out/utils.lib", map { "+$_" } @objects);
    } else {
        my $link = "name $out/$tool.e\nformat ELF\n".
            "libpath $ow/lib386\nlibpath $ow/lib386/linux\n".
            'file { '.join(' ', @objects)." }\n".
            "library $out/utils.lib\nlibrary $ow/lib386/linux/clib3r.lib\n".
            "library $ow/lib386/emu387.lib\nlibrary $ow/lib386/math387r.lib\n";
        write_file("$out/$tool.lnk", $link);
        run("$ow/binl64/wlink", "\@$out/$tool.lnk");
        my @exec = ((length($runner) ? ($runner) : ()), "$out/$tool.e");
        write_file("$out/bin/$tool", "#!/bin/sh\nexec ".join(' ', map {shell_quote($_)} @exec).' "$@"'."\n");
        chmod 0755, "$out/bin/$tool" or die $!;
    }
}
print "Set GEOS_TOOLS=$out/bin\n";
