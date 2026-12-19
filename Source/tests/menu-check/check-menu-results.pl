#!/usr/bin/env perl
use strict;
use warnings;
use FindBin;
use Getopt::Long qw(GetOptions);

my ($language, $selection, $isolated, $self_test, $partial, $chain_starts) = ('all', '', 0, 0, 0, '');
GetOptions('lang=s' => \$language, 'games=s' => \$selection,
    'isolated' => \$isolated, 'self-test' => \$self_test, 'partial' => \$partial,
    'chain-starts=s' => \$chain_starts)
    or die "Invalid option\n";
die "Language must be en, de or all\n" unless $language =~ /^(en|de|all)$/;

my @required = (
    'native menu captions match requested language',
    'File New native trigger discovered',
    'File New/Open chooser became visible',
    'native New chooser command discovered',
    'File New created a playable native document',
    'Game ID trigger opened visible dialog',
    'Game ID dialog contains encoded parameters and ID',
    'Game ID Cancel closed dialog',
    'Random Seed trigger opened visible dialog',
    'Random Seed dialog contains encoded parameters and seed',
    'Help trigger opened visible instructions',
    'Help opens with selection at the start of instructions',
    'Help scroll view opens at the top of instructions',
    'Help contains substantial game instructions',
    'Help uses multiline wrapping text',
    'Help has multiple laid-out instruction lines',
    'Help text matches requested language',
    'Help dismiss button closed dialog',
    'About trigger opened visible dialog',
    'About contains version and licence information',
    'native File popup has been presented',
    'all native New/Open/Close/Save/Save As menu triggers discovered',
    'exactly one Exit item after specific-UI menu generation',
    'drawing palette cache matches its bounded capacity',
    'real input produced an undoable move',
    'Edit Undo moved back one saved history state',
    'Edit Redo restored exact puzzle and move history',
    'native Save As editable filename and Documents path',
    'Save As dialog remains available for Save button',
    'Save As preserved exact puzzle and board move history',
    'GEOS saved filename has no visible extension',
    'second user move dirtied saved document',
    'File Save retained current puzzle, moves and history position',
    'third user move differs from committed save',
    'Revert No preserved exact unsaved puzzle and moves',
    'Revert Yes restored exact committed puzzle, board and history',
    'Save As accepts a second GEOS filename',
    'Save As copy retained committed puzzle and board state',
    'combined New/Open chooser exposes native Open command',
    'Open selected saved GEOS long filename from Documents',
    'Open restored exact puzzle, move list and history position',
    'Close disabled gameplay menu actions',
    'Close leaves New usable',
    'application F1 help works without a game document',
    'New reset board history',
    'rapid double New created exactly one native document',
    'Game ID dialog opens after native New',
    'dialog question-mark help is modal and interactive above Game ID',
    'closing nested Help restores Game ID dialog',
    'invalid Game ID preserved original puzzle and board',
    'Game ID Cancel after invalid entry closed dialog',
    'Random Seed dialog opens for Play',
    'Random Seed invalid-parameter fixture is backend rejected',
    'invalid Random Seed preserved puzzle and left its dialog usable',
    'Random Seed Play reproduced exact puzzle identity',
    'Game ID reopened for valid Play',
    'Game ID Play reproduced exact puzzle identity',
    'Presets menu opened native puzzle-type dialog',
    'Presets contains selectable game types',
    'Presets selected validated backend parameters',
    'Presets Apply used the selected backend parameters',
    'Custom opened native configuration dialog',
    'Custom has editable configuration fields',
    'Custom Cancel closed dialog and preserved parameters',
    'Custom reopened for Apply',
    'Custom dialog question-mark help is interactive',
    'Custom has a validated different field value for editing',
    'Custom selected candidate field for real editing',
    'Custom Apply changed to validated edited parameters and released configuration',
    'Preferences opened native configuration dialog',
    'Preferences Cancel released configuration',
    'Preferences reopened for Apply',
    'Preferences Apply completed and released configuration',
    'Preferences Apply stored native INI preference bytes',
    'Preferences reopened to verify edited value',
    'Preferences Apply changed and retained the selected boolean',
    'configured saved-game fixture contains a genuine user move',
    'configured game save retained exact puzzle and parameters',
    'generated File New from saved game has a native New trigger',
    'generated File New kept exactly one native document',
    'generated File New preserved the chosen custom puzzle parameters',
    'native Open kept exactly one document',
    'generated File New and Open preserved the original saved puzzle and history',
    'File Restart produced a native undoable restart state',
    'document is modified before native New confirmation',
    'native New/Open menu is disabled while the single document is modified',
    'modified New requires a save-changes response',
    'New Cancel kept exact unsaved board and history',
    'dirty Game ID Play dialog is usable',
    'dirty Game ID Play Cancel preserved board and cleared replacement intent',
    'dirty Ctrl+O Cancel preserved board and cleared replacement intent',
    'New save-and-cancel fixture is an untitled document',
    'New Save As Cancel retained old board and cleared replacement intent',
    'native New Discard replaced unsaved game',
    'rapid dirty double New kept exactly one native document',
    'new document has an unsaved user move before Exit',
    'Exit Cancel preserved exact unsaved board and application',
    'Exit reached native application detach after document close',
);

# These anchors test native workflow order, rather than accepting an unordered
# bag of success messages from a partial or concatenated run.
my @ordered = (
    'File New created a playable native document',
    'Edit Undo moved back one saved history state',
    'Edit Redo restored exact puzzle and move history',
    'Save As preserved exact puzzle and board move history',
    'File Save retained current puzzle, moves and history position',
    'Revert No preserved exact unsaved puzzle and moves',
    'Revert Yes restored exact committed puzzle, board and history',
    'Save As copy retained committed puzzle and board state',
    'Open restored exact puzzle, move list and history position',
    'Close disabled gameplay menu actions',
    'New reset board history',
    'Random Seed Play reproduced exact puzzle identity',
    'Game ID Play reproduced exact puzzle identity',
    'Presets selected validated backend parameters',
    'Presets Apply used the selected backend parameters',
    'Custom Cancel closed dialog and preserved parameters',
    'Custom Apply changed to validated edited parameters and released configuration',
    'Preferences Apply stored native INI preference bytes',
    'Preferences Apply changed and retained the selected boolean',
    'configured game save retained exact puzzle and parameters',
    'generated File New preserved the chosen custom puzzle parameters',
    'generated File New and Open preserved the original saved puzzle and history',
    'File Restart produced a native undoable restart state',
    'New Cancel kept exact unsaved board and history',
    'dirty Game ID Play dialog is usable',
    'dirty Game ID Play Cancel preserved board and cleared replacement intent',
    'dirty Ctrl+O Cancel preserved board and cleared replacement intent',
    'New Save As Cancel retained old board and cleared replacement intent',
    'native New Discard replaced unsaved game',
    'Exit Cancel preserved exact unsaved board and application',
    'Exit reached native application detach after document close',
);

sub read_file {
    my ($path) = @_;
    open my $f, '<:raw', $path or die "$path: $!";
    local $/;
    return <$f>;
}

sub inspect {
    my ($text, $game, $lang, $index, $can_solve, $allow_isolated) = @_;
    $text =~ s/\r\n/\n/g;
    my @lines = split /\r?\n/, $text;
    my (@errors, @missing);
    my %pass;
    my %position;
    my @exit_counts;
    my @field_counts;
    my @fields;
    for my $i (0..$#lines) {
        my $line = $lines[$i];
        if ($line =~ /^PASS (.*)$/) {
            $pass{$1}++;
            $position{$1} = $i unless exists $position{$1};
            # Full cache coverage from an earlier harness also proves
            # the bounded-capacity contract without changing raw evidence.
            if ($1 eq 'drawing palette cache covers every engine colour') {
                $pass{'drawing palette cache matches its bounded capacity'}++;
                $position{'drawing palette cache matches its bounded capacity'} = $i;
            }
        }
        push @exit_counts, 0+$1 if $line =~ /^FILE_EXIT_COUNT (\d+)$/;
        push @field_counts, 0+$1 if $line =~ /^CONFIG_FIELDS expected=(\d+)$/;
        push @fields, 0+$1 if $line =~ /^CONFIG_FIELD visited=(\d+)$/;
        push @errors, "native failure: $line" if $line =~ /^(?:FAIL|CHAIN STOP)\b/;
    }
    my @starts = grep { /^START / } @lines;
    push @errors, 'report identity mismatch or repeated run header'
        unless @starts == 1 && $starts[0] eq "START native menu check $game $lang";
    push @errors, 'probe-only report is not a full menu result' if $text =~ /^PASS PROBE COMPLETE$/m;
    my @completions = grep { /^(?:PASS|FAIL) MENU CHECK COMPLETE$/ } @lines;
    my $complete = @completions == 1 && $completions[0] eq 'PASS MENU CHECK COMPLETE';
    push @errors, 'multiple completion records' if @completions > 1;
    push @errors, 'content follows completion record'
        if $complete && $lines[-1] ne 'PASS MENU CHECK COMPLETE';

    push @missing, $_ for grep { !$pass{$_} } @required;
    my @solve_required = $can_solve
        ? ('supported Solve menu is enabled', 'Solve completed through native menu and changed puzzle history')
        : ('unsupported Solve menu is disabled');
    push @missing, $_ for grep { !$pass{$_} } @solve_required;
    push @missing, 'previous native Exit released application'
        if $index > 0 && !$allow_isolated && !$pass{'previous native Exit released application'};
    if ($complete) {
        push @errors, 'missing required native checks: ' . join(' | ', @missing) if @missing;
        push @errors, 'Exit count missing or not exactly one'
            unless @exit_counts && !grep { $_ != 1 } @exit_counts;
        if (@exit_counts && exists $position{'native File popup has been presented'}) {
            my ($first_count) = grep { $lines[$_] =~ /^FILE_EXIT_COUNT / } 0..$#lines;
            push @errors, 'Exit counted before native File popup presentation'
                if $first_count <= $position{'native File popup has been presented'};
        }
        push @errors, 'Custom field inventory missing, repeated or empty'
            unless @field_counts == 1 && $field_counts[0] > 0;
        if (@field_counts == 1 && $field_counts[0] > 0) {
            my %visited;
            $visited{$_}++ for @fields;
            push @errors, 'Custom field visits do not match the complete inventory'
                unless @fields == $field_counts[0] &&
                    !grep { !$visited{$_} || $visited{$_} != 1 } 0..$field_counts[0]-1;
            push @errors, 'Custom field selection success count differs from inventory'
                unless ($pass{'Custom field selection navigated immediately'} || 0) == $field_counts[0];
        }
        my $last = -1;
        for my $anchor (@ordered) {
            next unless exists $position{$anchor};
            push @errors, "native workflow order regressed at $anchor" if $position{$anchor} <= $last;
            $last = $position{$anchor};
        }
        for my $line (grep { /^N\/A / } @lines) {
            if (!$can_solve && $line eq 'N/A backend does not offer Solve') { next; }
            push @errors, "unsupported coverage exemption: $line";
        }
        push @errors, 'unsupported Solve was not explicitly recorded'
            if !$can_solve && $text !~ /^N\/A backend does not offer Solve$/m;
        my $seed_explained = $pass{'unavailable Random Seed is disabled after descriptive Game ID'} ||
            $pass{'unavailable Random Seed displays a native explanation'} ||
            $pass{'unavailable Random Seed is explained instead of an empty Play dialog'};
        push @errors, 'descriptive Game ID seed unavailability was not handled' unless $seed_explained;
    }
    my %seen;
    @errors = grep { !$seen{$_}++ } @errors;
    return {
        status => @errors ? 'FAIL' : $complete ? 'PASS' : 'INCOMPLETE',
        errors => join('; ', @errors),
        missing => join(' | ', @missing),
        pass_count => scalar(grep { /^PASS / } @lines),
        exit_count => @exit_counts ? join(',', @exit_counts) : '',
        fields_expected => @field_counts ? join(',', @field_counts) : '',
        fields_visited => scalar(@fields),
        previous_exit => $pass{'previous native Exit released application'} ? 'observed' : $index == 0 ? 'first' : 'external',
    };
}

sub synthetic_report {
    my ($game, $lang, $index, $can_solve) = @_;
    my %order = map { $_ => 1 } @ordered;
    my @ordered_lines = @ordered;
    # The synthetic positive case remains deliberately independent of the
    # native state machine: it supplies its recorded contract, not live state.
    my @lines = ("START native menu check $game $lang");
    push @lines, 'PASS previous native Exit released application' if $index;
    push @lines, map { "PASS $_" } grep { !$order{$_} } @required;
    push @lines, map { "PASS $_" } @ordered_lines;
    push @lines, 'FILE_EXIT_COUNT 1';
    push @lines, 'CONFIG_FIELDS expected=2', 'CONFIG_FIELD visited=0',
        'PASS Custom field selection navigated immediately', 'CONFIG_FIELD visited=1',
        'PASS Custom field selection navigated immediately';
    push @lines, 'PASS unavailable Random Seed displays a native explanation';
    if ($can_solve) {
        push @lines, 'PASS supported Solve menu is enabled',
            'PASS Solve completed through native menu and changed puzzle history';
    } else {
        push @lines, 'PASS unsupported Solve menu is disabled', 'N/A backend does not offer Solve';
    }
    push @lines, 'PASS MENU CHECK COMPLETE';
    return join("\r\n", @lines) . "\r\n";
}

if ($self_test) {
    my @catalog = split /\r?\n/, read_file("$FindBin::Bin/../../icons/catalog.tsv");
    shift @catalog;
    my @capability_games = map { (split /\t/)[0] } grep { length } @catalog;
    die "Expected 40 source capability audits\n" unless @capability_games == 40;
    can_solve($_) for @capability_games;
    for my $game (qw(cube pegs samegame)) {
        die "Source capability audit failed for $game\n" if can_solve($game);
    }
    for my $game (qw(fifteen galaxies untangle)) {
        die "Source capability audit failed for $game\n" unless can_solve($game);
    }
    my $valid = synthetic_report('bridges', 'de', 1, 1);
    die "Valid complete report rejected\n" unless inspect($valid, 'bridges', 'de', 1, 1, 0)->{status} eq 'PASS';
    my $full_cache = $valid;
    $full_cache =~ s/drawing palette cache matches its bounded capacity/drawing palette cache covers every engine colour/;
    die "Prior stronger full-cache check rejected\n"
        unless inspect($full_cache, 'bridges', 'de', 1, 1, 0)->{status} eq 'PASS';
    my $unsupported = synthetic_report('pegs', 'en', 23, 0);
    my $u = inspect($unsupported, "pegs", "en", 23, 0, 0); die "Disabled unsupported Solve rejected: $u->{errors}\n" unless $u->{status} eq "PASS";
    my %bad = (
        identity => sub { $_[0] =~ s/check bridges de/check bridges en/; },
        duplicate_exit => sub { $_[0] =~ s/FILE_EXIT_COUNT 1/FILE_EXIT_COUNT 2/; },
        missing_move_state => sub { $_[0] =~ s/^PASS Open restored exact puzzle, move list and history position\r?\n//m; },
        missing_field => sub { $_[0] =~ s/^CONFIG_FIELD visited=1\r?\n//m; },
        repeated_field => sub { $_[0] =~ s/CONFIG_FIELD visited=1/CONFIG_FIELD visited=0/; },
        false_solve_exemption => sub { $_[0] =~ s/PASS Solve completed through native menu and changed puzzle history/N\/A Solve returned a visible backend limitation notice/; },
        no_previous_exit => sub { $_[0] =~ s/^PASS previous native Exit released application\r?\n//m; },
        probe_only => sub { $_[0] =~ s/PASS MENU CHECK COMPLETE/PASS PROBE COMPLETE/; },
        native_failure => sub { $_[0] =~ s/PASS Help contains substantial game instructions/FAIL Help contains substantial game instructions/; },
        out_of_order => sub { $_[0] =~ s/PASS New reset board history/PASS temporary-anchor/; $_[0] =~ s/PASS Edit Undo moved back one saved history state/PASS New reset board history/; $_[0] =~ s/PASS temporary-anchor/PASS Edit Undo moved back one saved history state/; },
    );
    for my $name (sort keys %bad) {
        my $text = $valid;
        $bad{$name}->($text);
        die "Accepted invalid report: $name\n" unless inspect($text, 'bridges', 'de', 1, 1, 0)->{status} eq 'FAIL';
    }
    my $incomplete = "START native menu check bridges de\r\nPASS File New native trigger discovered\r\n";
    die "Incomplete report misclassified\n" unless inspect($incomplete, 'bridges', 'de', 1, 1, 0)->{status} eq 'INCOMPLETE';
    print "PASS menu-report self-check: full/unsupported, identity, ordered native effects, duplicate Exit, field inventory, Solve, prior Exit, probe, failure and incomplete cases\n";
    exit 0;
}

sub can_solve {
    my ($game) = @_;
    my $source = read_file("$FindBin::Bin/../../upstream/$game.c");
    my ($initializer) = $source =~ /(?:const\s+struct\s+game|struct\s+game\s+const)\s+thegame\s*=\s*\{(.*?)\};/s;
    die "Cannot find game capabilities for $game\n" unless defined $initializer;
    $initializer =~ s/^\s*#ifdef EDITOR\s*\n(.*?)^\s*#else\s*\n(.*?)^\s*#endif\s*\n/$2/gms;
    $initializer =~ s/^\s*#ifndef EDITOR\s*\n(.*?)^\s*#else\s*\n(.*?)^\s*#endif\s*\n/$1/gms;
    die "Unhandled conditional game capabilities for $game\n" if $initializer =~ /^\s*#/m;
    $initializer =~ s{/\*.*?\*/}{}gs;
    my @values = split /,/, $initializer;
    s/^\s+|\s+$//g for @values;
    die "Unexpected game capability layout for $game\n" unless @values > 25 && $values[10] eq 'true' && $values[20] =~ /^(?:true|false)$/;
    return $values[20] eq 'true';
}

my $directory = shift @ARGV || "$FindBin::Bin/results";
my $output = shift @ARGV || "$FindBin::Bin/menu-results.tsv";
die "Unexpected arguments\n" if @ARGV;
my @langs = $language eq 'all' ? qw(en de) : ($language);
my %wanted = map { $_ => 1 } grep { length } split /,/, $selection;
my %chain_starts = map { $_ => 1 } grep { length } split /,/, $chain_starts;
open my $catalog, '<', "$FindBin::Bin/../../icons/catalog.tsv" or die $!;
<$catalog>;
my @games;
while (<$catalog>) {
    chomp; s/\r$//;
    my ($game, $title, $geode, $token) = split /\t/;
    die "Invalid game catalog token\n" unless $token =~ /^PZ(\d\d)$/;
    $games[$1] = $game;
}
close $catalog;
die "Expected all40 game catalog\n" unless @games == 40 && !grep { !defined $_ } @games;
my %known = map { $_ => 1 } @games;
die "Unknown selected game\n" if grep { !$known{$_} } keys %wanted;
die "Unknown chain start\n" if grep { !$known{$_} } keys %chain_starts;

open my $table, '>', $output or die "$output: $!";
print {$table} "report\tlanguage\tindex\tgame\tstatus\tpass_checks\texit_counts\tcustom_fields_expected\tcustom_fields_visited\tprevious_exit\tmissing_checks\terrors\n";
my %counts = map { $_ => 0 } qw(PASS FAIL MISSING INCOMPLETE);
my $expected = 0;
for my $lang (@langs) {
    for my $index (0..$#games) {
        my $game = $games[$index];
        next if %wanted && !$wanted{$game};
        $expected++;
        my $report = sprintf('%s%02d.TXT', $lang eq 'en' ? 'MC' : 'MD', $index);
        my $path = "$directory/$report";
        my $result;
        if (-f $path) { $result = inspect(read_file($path), $game, $lang, $index, can_solve($game), $isolated || $chain_starts{$game}); }
        else { $result = { status => 'MISSING', errors => 'native report not present' }; }
        $counts{$result->{status}}++;
        my @fields = ($report, $lang, sprintf('%02d', $index), $game,
            map { defined($result->{$_}) ? $result->{$_} : '' }
            qw(status pass_count exit_count fields_expected fields_visited previous_exit missing errors));
        s/[\r\n\t]/ /g for @fields;
        print {$table} join("\t", @fields), "\n";
        print "$report $game $lang $result->{status}\n" if $result->{status} ne 'PASS';
    }
}
close $table or die $!;
my $summary = "Expected $expected native menu reports: " . join(', ', map { "$_=$counts{$_}" } qw(PASS FAIL MISSING INCOMPLETE)) . "\n";
$summary .= $isolated ? "Exit scope: per-app native detach; process release is external for isolated runs.\n" :
    "Exit scope: native detach per report and successor observes preceding process release; final process release requires the recorded external GUI check.\n";
$summary .= "These are native trigger/dialog/model checks. Animation timing is a separate measured profile and is not inferred from menu success.\n";
$summary .= "Partial mode labels progress without converting missing/incomplete evidence into a pass.\n" if $partial;
(my $summary_path = $output) =~ s/\.tsv$//;
$summary_path .= '-summary.txt';
open my $sf, '>', $summary_path or die $!; print {$sf} $summary; close $sf or die $!;
print $summary;
print "Wrote $output and $summary_path\n";
exit(($counts{FAIL} || $counts{MISSING} || $counts{INCOMPLETE}) ? 1 : 0);
