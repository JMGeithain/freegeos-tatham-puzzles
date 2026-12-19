#!/usr/bin/env perl
use strict;
use warnings;
use FindBin;
use Cwd qw(abs_path);
use File::Find qw(find);
use Getopt::Long qw(GetOptions);
use JSON::PP;

# Reports native measurements only. A static capability is not proof that a
# particular run exercised its conditional completion/death flash.
my ($json, $strict, $help) = (0, 0, 0);
GetOptions('json' => \$json, 'strict' => \$strict, 'help' => \$help)
    or die "Usage: $0 [--json] [--strict] ACxx.TXT-or-directory ...\n";
if ($help) {
    print "Usage: $0 [--json] [--strict] ACxx.TXT-or-directory ...\n";
    print "Writes one TSV row per observed mode/pass, or JSON with --json.\n";
    print "--strict returns failure for incomplete reports, failed checks, or malformed profiles.\n";
    print "FPS is reported only for timing passes with at least two native frames.\n";
    exit 0;
}
die "Supply at least one report file or directory\n" unless @ARGV;

my (@paths, %seen, @warnings, @rows, %games);
for my $path (@ARGV) {
    die "Path does not exist: $path\n" unless -e $path;
    if (-d $path) {
        find({ no_chdir => 1, wanted => sub {
            return unless -f $_ && /(?:^|\/)AC[0-9]+\.TXT$/i;
            my $resolved = abs_path($File::Find::name);
            push @paths, $resolved unless $seen{$resolved}++;
        } }, $path);
    } elsif (-f $path) {
        my $resolved = abs_path($path);
        push @paths, $resolved unless $seen{$resolved}++;
    }
}
@paths = sort @paths;
die "No ACxx.TXT reports found\n" unless @paths;

my %capabilities;
if (open my $manifest, '<:raw', "$FindBin::Bin/animation-support.tsv") {
    <$manifest>;
    while (<$manifest>) {
        s/[\r\n]+$//;
        my @fields = split /\t/;
        $capabilities{$fields[0]} = $fields[1];
    }
    close $manifest;
}

sub fields {
    my ($line) = @_;
    my %values = $line =~ /([a-z_]+)=([^\s]+)/g;
    return \%values;
}
sub mean {
    my (@values) = @_;
    return undef unless @values;
    my $sum = 0; $sum += $_ for @values;
    return $sum / @values;
}
sub maximum {
    my (@values) = @_;
    return undef unless @values;
    my $max = $values[0];
    for (@values) { $max = $_ if $_ > $max; }
    return $max;
}

my ($validReports, $failedReports, $incompleteReports) = (0, 0, 0);
for my $path (@paths) {
    open my $file, '<:raw', $path or die "$path: $!";
    my ($game, $classification, $completion, $profile, $lineNumber);
    my (@profiles, @failures, @reportWarnings);
    $lineNumber = 0;
    while (my $line = <$file>) {
        ++$lineNumber; $line =~ s/[\r\n]+$//;
        if ($line =~ /^START (\w+) native production timer\/Gr animation profile$/) {
            $game = $1;
        } elsif ($line =~ /^SUPPORTED class=([\w-]+)/) {
            $classification = $1;
        } elsif ($line =~ /^PROFILE /) {
            $profile = { values => fields($line), frames => [],
                pixel_compare => 'missing', profile_index => scalar(@profiles) + 1 };
            push @profiles, $profile;
        } elsif ($line =~ /^FRAME (\d+) /) {
            if (!$profile) {
                push @reportWarnings, "line $lineNumber: FRAME without PROFILE";
                next;
            }
            my $index = 0 + $1;
            my $frame = fields($line); $frame->{index} = $index;
            my $okay = 1;
            for my $key (qw(start gap draw handler query capture)) {
                $okay = 0 unless defined($frame->{$key}) && $frame->{$key} =~ /^\d+$/;
            }
            $okay = 0 if defined($frame->{dt}) && $frame->{dt} !~ /^\d+$/;
            for my $kind (qw(anim flash)) {
                if (defined($frame->{$kind}) && $frame->{$kind} =~ /^(\d+)>(\d+)\/(\d+)$/) {
                    @{$frame}{"${kind}_before", "${kind}_after", "${kind}_length"} = (0+$1, 0+$2, 0+$3);
                } else { $okay = 0; }
            }
            if ($okay) { push @{$profile->{frames}}, $frame; }
            else { push @reportWarnings, "line $lineNumber: malformed FRAME"; }
        } elsif ($line =~ /^SUMMARY /) {
            if ($profile) { $profile->{summary} = fields($line); }
            else { push @reportWarnings, "line $lineNumber: SUMMARY without PROFILE"; }
        } elsif ($line =~ /^PHASE_EVIDENCE /) {
            $profile->{phase_evidence} = fields($line) if $profile;
        } elsif ($line =~ /^(PASS|FAIL) settled native pixels exactly equal forced full redraw$/) {
            if ($profile) { $profile->{pixel_compare} = $1; }
            else { push @reportWarnings, "line $lineNumber: pixel comparison without PROFILE"; }
        } elsif ($line =~ /^FAIL saved RGB24 reference for exact redraw comparison$/) {
            $profile->{pixel_compare} = 'FAIL' if $profile;
        } elsif ($line =~ /^PIXEL_COMPARE_SKIPPED /) {
            $profile->{pixel_compare} = 'SKIPPED' if $profile;
        } elsif ($line =~ /^PIXEL_COMPARE /) {
            $profile->{pixel_values} = fields($line) if $profile;
        }
        push @failures, $line if $line =~ /^FAIL / && $line !~ /^FAIL ANIMATION CHECK COMPLETE$/;
        $completion = $1 if $line =~ /^(PASS|FAIL) ANIMATION CHECK COMPLETE$/;
    }
    close $file;
    if (!$game) {
        push @warnings, "$path: missing valid START line; no game inferred";
        ++$incompleteReports; next;
    }
    ++$validReports; $games{$game}++;
    $completion ||= 'incomplete';
    ++$failedReports if @failures || $completion eq 'FAIL';
    push @reportWarnings, 'no PROFILE rows' unless @profiles;
    push @reportWarnings, 'missing final completion marker' if $completion eq 'incomplete';
    if ($capabilities{$game}) {
        if ($classification && $classification ne $capabilities{$game}) {
            push @reportWarnings, 'SUPPORTED class disagrees with source capability inventory';
        }
        $classification ||= $capabilities{$game};
    }
    $classification ||= 'unknown';
    for my $record (@profiles) {
        my $v = $record->{values};
        my @frames = @{$record->{frames}};
        my $count = scalar @frames;
        my @issues;
        my $reported = defined($v->{frames}) && $v->{frames} =~ /^\d+$/ ? 0+$v->{frames} : undef;
        push @issues, 'missing/invalid reported frame count' unless defined $reported;
        push @issues, 'reported frame count differs from parsed frames'
            if defined($reported) && $reported != $count;
        push @issues, 'missing SUMMARY' unless $record->{summary};
        push @issues, 'missing pixel comparison' if $record->{pixel_compare} eq 'missing';
        push @issues, 'unsupported pass name' unless ($v->{pass} || '') =~ /^(timing|pixel-evidence|phase-evidence)$/;
        push @issues, 'unsupported view mode' unless ($v->{mode} || '') =~ /^(normal|max)$/;
        my ($intermediate, $advancingIntermediate, %hashes) = (0, 0);
        my $phase = $record->{phase_evidence};
        my $phaseIntermediate = $phase && ($phase->{position_ms} || 0) > 0 &&
            $phase->{position_ms} < ($phase->{duration_ms} || 0) &&
            ($phase->{pixels} || '') =~ /^[0-9a-f]{8}$/i && $phase->{pixels} !~ /^0+$/;
        $hashes{lc $phase->{pixels}}++ if $phaseIntermediate;
        my (@intervals, @nativeElapsed, @progressErrors, @cadenceFrames);
        my ($progressChecks, $progressMismatches) = (0, 0);
        for my $index (0..$#frames) {
            my $frame = $frames[$index];
            push @issues, 'noncontiguous frame indices' if $frame->{index} != $index;
            ++$intermediate if ($frame->{anim_after} > 0 && $frame->{anim_after} < $frame->{anim_length}) ||
                ($frame->{flash_after} > 0 && $frame->{flash_after} < $frame->{flash_length});
            ++$advancingIntermediate if
                ($frame->{anim_after} > $frame->{anim_before} && $frame->{anim_after} < $frame->{anim_length}) ||
                ($frame->{flash_after} > $frame->{flash_before} && $frame->{flash_after} < $frame->{flash_length});
            if (grep { $frame->{"${_}_length"} > 0 &&
                    ($frame->{"${_}_after"} > $frame->{"${_}_before"} ||
                     (!$frame->{"${_}_after"} && ($frame->{dt} || 0) > 0)) } qw(anim flash)) {
                push @cadenceFrames, $frame;
            }
            if ($index > 0) {
                my $interval = $frame->{start} - $frames[$index-1]{start};
                push @intervals, $interval;
                push @issues, 'decreasing frame start times' if $interval < 0;
                push @issues, 'gap disagrees with consecutive starts' if $interval != $frame->{gap};
            }
            my $hash = $frame->{pixels};
            $hashes{lc $hash}++ if defined($hash) && $hash =~ /^[0-9a-f]{8}$/i && $hash !~ /^0+$/;
            if (defined $frame->{dt}) {
                push @nativeElapsed, 0+$frame->{dt};
                for my $phase (qw(anim flash)) {
                    my $length = $frame->{"${phase}_length"};
                    my $expected = $frame->{"${phase}_before"} + $frame->{dt};
                    # Avoid finish/reset boundaries and tolerate rounding of
                    # before, dt and after to integer milliseconds.
                    if ($length > 0 && $expected < $length - 2) {
                        ++$progressChecks;
                        my $error = abs($frame->{"${phase}_after"} - $expected);
                        push @progressErrors, $error;
                        ++$progressMismatches if $error > 2;
                    }
                }
            }
        }
        my $summaryIntermediate = $record->{summary} ? $record->{summary}{intermediate} : undef;
        push @issues, 'reported intermediate count differs from parsed frames'
            if defined($summaryIntermediate) && $summaryIntermediate != $intermediate;
        my ($width, $height) = ($v->{view} || '') =~ /^(\d+),(\d+)$/;
        my $effectExpected = ($v->{initial_anim_ms} || 0) > 0 ||
            ($v->{initial_flash_ms} || 0) > 0 ||
            scalar(grep { $_->{anim_length} > 0 || $_->{flash_length} > 0 } @frames);
        my $flashRequested = ($v->{kind} || '') eq 'test-only-flash';
        my $hashCount = scalar keys %hashes;
        my ($visualVariation, $visualStatus, $coverageStatus);
        if (($v->{pass} || '') =~ /^(pixel-evidence|phase-evidence)$/ && ($effectExpected || $flashRequested)) {
            $visualVariation = $hashCount >= 2 && ($intermediate >= 1 || $phaseIntermediate) ? 1 : 0;
            $visualStatus = $visualVariation ? 'PASS' : 'FAIL';
        }
        my $motionExpected = ($v->{initial_anim_ms} || 0) > 0 ||
            scalar(grep { $_->{anim_length} > 0 } @frames);
        if (($v->{pass} || '') eq 'timing' && $motionExpected) {
            $coverageStatus = $advancingIntermediate >= 2 ? 'PASS' : 'FAIL';
        }
        my $fps;
        if (($v->{pass} || '') eq 'timing' && $effectExpected && @cadenceFrames >= 2 &&
            $cadenceFrames[-1]{start} > $cadenceFrames[0]{start}) {
            $fps = 60 * ($#cadenceFrames) /
                ($cadenceFrames[-1]{start} - $cadenceFrames[0]{start});
        }
        my $settled;
        # midend_timer advances anim_pos even when anim_time is zero during a
        # flash. Such an inactive animation position must not hide settlement.
        if ($count && (!$frames[-1]{anim_length} || !$frames[-1]{anim_after}) &&
            !$frames[-1]{flash_after}) {
            $settled = $frames[-1]{start} + $frames[-1]{handler};
        }
        my @validationFailures;
        push @validationFailures, 'requested flash fixture unavailable'
            if $flashRequested && !$effectExpected;
        push @validationFailures, 'visual variation not demonstrated'
            if defined($visualStatus) && $visualStatus eq 'FAIL';
        push @validationFailures, 'insufficient advancing motion frames'
            if defined($coverageStatus) && $coverageStatus eq 'FAIL';
        push @validationFailures, 'native elapsed progress mismatch' if $progressMismatches;
        push @validationFailures, 'settled pixel mismatch' if $record->{pixel_compare} eq 'FAIL';
        my $row = {
            report => $path, game => $game, static_class => $classification,
            profile_index => $record->{profile_index}, mode => $v->{mode}, pass => $v->{pass},
            kind => $v->{kind}, variant => $v->{variant}, operation => $v->{operation},
            trial => $v->{trial},
            evidence_method => $phaseIntermediate ? 'reviewed-backend-phase' :
                ($v->{pass} || '') eq 'pixel-evidence' ? 'native-timer' : undef,
            reviewed_phase_ms => $phase ? $phase->{position_ms} : undef,
            view_width => $width, view_height => $height, tile => $v->{tile},
            frames_reported => $reported, frames_parsed => $count,
            intermediate_reported => $summaryIntermediate, intermediate_parsed => $intermediate,
            advancing_intermediate => $advancingIntermediate,
            cadence_frames_used => scalar(@cadenceFrames),
            move_ticks => $v->{move_ticks}, initial_anim_ms => $v->{initial_anim_ms},
            initial_flash_ms => $v->{initial_flash_ms},
            timed_effect_expected => $effectExpected ? 1 : 0,
            flash_renderer_requested => $flashRequested ? 1 : 0,
            fixture_status => $flashRequested ? ($effectExpected ? 'ACTIVE' : 'SKIP') : undef,
            mean_draw_ticks => mean(map { 0+$_->{draw} } @frames),
            max_draw_ticks => maximum(map { 0+$_->{draw} } @frames),
            mean_handler_ticks => mean(map { 0+$_->{handler} } @frames),
            max_handler_ticks => maximum(map { 0+$_->{handler} } @frames),
            mean_start_interval_ticks => mean(@intervals),
            max_start_interval_ticks => maximum(@intervals),
            native_elapsed_samples => scalar(@nativeElapsed),
            total_native_elapsed_ms => $count && @nativeElapsed == $count ?
                do { my $sum = 0; $sum += $_ for @nativeElapsed; $sum } : undef,
            max_native_elapsed_ms => maximum(@nativeElapsed),
            progress_checks => $progressChecks,
            progress_mismatches => $progressMismatches,
            progress_max_error_ms => maximum(@progressErrors),
            progress_status => $progressChecks ? ($progressMismatches ? 'FAIL' : 'PASS') : undef,
            observed_fps => $fps, first_start_tick => $count ? 0+$frames[0]{start} : undef,
            last_start_tick => $count ? 0+$frames[-1]{start} : undef,
            inferred_settled_ticks => $settled,
            inferred_settled_ms => defined($settled) ? $settled * 1000 / 60 : undef,
            evidence_pixel_hashes_distinct => ($v->{pass} || '') =~ /^(pixel-evidence|phase-evidence)$/ ? $hashCount : undef,
            visual_variation_demonstrated => $visualVariation,
            visual_evidence_status => $visualStatus,
            frame_coverage_status => $coverageStatus,
            evidence_capture_total_ticks => ($v->{pass} || '') =~ /^(pixel-evidence|phase-evidence)$/ ?
                do { my $sum = $phase ? ($phase->{capture_ticks} || 0) : 0; $sum += $_->{capture} for @frames; $sum } : undef,
            pixel_compare => $record->{pixel_compare}, completion => $completion,
            failed_checks => scalar(@failures),
            profile_status => @issues ? 'incomplete' : @validationFailures ? 'FAIL' : 'PASS',
            validation_failures => join('; ', @validationFailures),
            issues => join('; ', @issues),
        };
        push @rows, $row;
        push @reportWarnings, map { "profile $record->{profile_index}: $_" } @issues;
    }
    ++$incompleteReports if @reportWarnings;
    push @warnings, map { "$path: $_" } @reportWarnings;
}

my @columns = qw(report game static_class profile_index mode pass kind variant operation trial evidence_method reviewed_phase_ms view_width view_height tile
    frames_reported frames_parsed intermediate_reported intermediate_parsed advancing_intermediate cadence_frames_used move_ticks
    initial_anim_ms initial_flash_ms timed_effect_expected flash_renderer_requested fixture_status mean_draw_ticks max_draw_ticks mean_handler_ticks
    max_handler_ticks mean_start_interval_ticks max_start_interval_ticks native_elapsed_samples
    total_native_elapsed_ms max_native_elapsed_ms progress_checks progress_mismatches
    progress_max_error_ms progress_status observed_fps
    first_start_tick last_start_tick inferred_settled_ticks inferred_settled_ms
    evidence_pixel_hashes_distinct visual_variation_demonstrated visual_evidence_status
    frame_coverage_status evidence_capture_total_ticks pixel_compare completion
    failed_checks profile_status validation_failures issues);
my $failedProfiles = scalar grep { $_->{profile_status} eq 'FAIL' } @rows;
if ($json) {
    print JSON::PP->new->canonical->pretty->encode({
        reports_found => scalar(@paths), reports_with_valid_start => $validReports,
        games_reported => [sort keys %games], profiles_reported => scalar(@rows),
        failed_reports => $failedReports, incomplete_reports => $incompleteReports,
        failed_profiles => $failedProfiles,
        native_tick_hz => 60, requested_fps => 30,
        interval_definition => 'Differences between consecutive FRAME start values; first gap excluded.',
        fps_definition => 'Timing pass with an actual effect only: 60*(advancing/finishing frames-1)/(last_start-first_start). Zero-progress pending ticks, pixel-evidence passes and instant moves are excluded.',
        visual_evidence_definition => 'For pixel-evidence passes with a timed effect, demonstrated=1/PASS requires at least two distinct captured pixel hashes and at least one intermediate animation/flash position; otherwise demonstrated=0/FAIL. Timing passes and moves with no timed effect are N/A. Final-pixel equality is a separate check.',
        frame_coverage_definition => 'For timing passes with move animation, PASS requires at least two advancing intermediate positions. Discrete completion flashes use visual variation plus exact settled pixels; their motion coverage is N/A.',
        native_elapsed_definition => 'Sum of logged production elapsed dt values in milliseconds; includes delays between native timer callbacks and evidence capture delays; N/A if no complete dt sample set exists.',
        progress_definition => 'For animation/flash phases whose before+dt is at least 2ms below the positive phase length, compare after with before+dt using a 2ms rounding tolerance; finish/reset boundaries are excluded.',
        settlement_definition => 'Last FRAME start+handler when active phases have finished; inactive anim_pos may keep advancing during a flash. Excludes query and evidence capture.',
        profiles => \@rows, warnings => \@warnings,
    });
} else {
    print join("\t", @columns), "\n";
    for my $row (@rows) {
        my @values = map {
            my $value = $row->{$_};
            if (!defined $value) { 'N/A' }
            elsif (/^(?:mean_|observed_fps|inferred_settled_ms)/) { sprintf('%.3f', $value) }
            else { $value =~ s/[\t\r\n]/ /g; $value }
        } @columns;
        print join("\t", @values), "\n";
    }
}
print STDERR "Read " . scalar(@paths) . " report files; " . scalar(keys %games) .
    " games; " . scalar(@rows) . " profiles; " . scalar(@warnings) . " warnings.\n";
print STDERR "WARNING $_\n" for @warnings;
exit($strict && ($failedReports || $failedProfiles || $incompleteReports || @warnings) ? 1 : 0);
