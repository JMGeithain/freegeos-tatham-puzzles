#!/usr/bin/env perl
use strict;
use warnings;
use JSON::PP;

sub index_at {
    my ($data, $pos) = @_;
    my $value = ord(substr($data, $$pos, 1));
    $$pos++;
    if ($value & 128) {
        $value = (($value & 127) << 8) | ord(substr($data, $$pos, 1));
        $$pos++;
    }
    return $value;
}

my %objects;
for my $path (@ARGV) {
    open my $file, '<:raw', $path or die "$path: $!";
    my $bytes = do { local $/; <$file> };
    my (@names, @segments, @imports, @exports);
    push @names, '';
    for (my $at = 0; $at + 3 <= length($bytes);) {
        my ($kind, $length) = unpack('Cv', substr($bytes, $at, 3));
        my $data = substr($bytes, $at + 3, $length - 1);
        my $pos = 0;
        if ($kind == 0x96) {
            while ($pos < length($data)) {
                my $len = ord(substr($data, $pos++, 1));
                push @names, substr($data, $pos, $len);
                $pos += $len;
            }
        } elsif ($kind == 0x8c) {
            while ($pos < length($data)) {
                my $len = ord(substr($data, $pos++, 1));
                push @imports, substr($data, $pos, $len);
                $pos += $len;
                index_at($data, \$pos);
            }
        } elsif ($kind == 0x90 || $kind == 0x91) {
            index_at($data, \$pos);
            my $segment = index_at($data, \$pos);
            $pos += 2 unless $segment;
            while ($pos < length($data)) {
                my $len = ord(substr($data, $pos++, 1));
                push @exports, substr($data, $pos, $len);
                $pos += $len + ($kind == 0x91 ? 4 : 2);
                index_at($data, \$pos);
            }
        } elsif ($kind == 0x98) {
            my $attr = ord(substr($data, $pos++, 1));
            $pos += 3 if ($attr >> 5) == 0;
            my $size = unpack('v', substr($data, $pos, 2));
            $pos += 2;
            my $name = index_at($data, \$pos);
            my $class = index_at($data, \$pos);
            push @segments, { name => $names[$name], class => $names[$class], bytes => $size };
        }
        $at += 3 + $length;
    }
    $objects{$path} = { segments => \@segments, imports => \@imports, exports => \@exports };
}
print JSON::PP->new->canonical->pretty->encode(\%objects);
