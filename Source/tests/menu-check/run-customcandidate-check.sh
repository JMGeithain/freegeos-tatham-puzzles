#!/bin/sh
# Host rollback/selection check only; actual game acceptance is tested natively.
set -eu
cd "$(dirname "$0")"
mkdir -p build-oracle
cat > build-oracle/oracle-test.c <<'C'
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "puzzles.h"
#define _pascal
typedef unsigned long dword;
typedef int Boolean;
#define TRUE 1
#define FALSE 0
struct game_params { int width, choice, flag, percent; };
static struct game testgame;
#define thegame testgame
static struct { midend *me; } fe;
static config_item items[4];
static config_item *config = items;
static int configKind = CFG_SETTINGS, configCount = 3;
static int mode, live;
static struct game_params original;

void *smalloc(size_t bytes)
{
    void *p;
    p = calloc(1, bytes ? bytes : 1);
    assert(p); live++; return p;
}
void sfree(void *p) { if (p) { live--; free(p); } }
char *dupstr(const char *s)
{
    char *p;
    p = smalloc(strlen(s) + 1); strcpy(p, s); return p;
}
game_params *midend_get_params(midend *unused)
{
    game_params *p;
    (void)unused;
    p = smalloc(sizeof(*p)); *p = original; return p;
}
static game_params *custom_params(const config_item *cfg)
{
    game_params *p;
    p = smalloc(sizeof(*p));
    p->width = atoi(cfg[0].u.string.sval);
    if (!p->width) p->width = 4;
    p->percent = strchr(cfg[0].u.string.sval, '%') != NULL;
    p->choice = cfg[1].u.choices.selected;
    p->flag = cfg[2].u.boolean.bval;
    return p;
}
static const char *validate_params(const game_params *p, bool full)
{
    (void)full;
    if (mode == 0) return p->width > 0 && p->width % 2 ? NULL : "odd width required";
    if (mode == 1) return p->percent && p->width >= 1 && p->width <= 50 ? NULL : "percent required";
    if (mode == 2) return p->width == 4 && p->choice == 1 ? NULL : "choice one required";
    if (mode == 3) return p->width == 4 && p->flag == 1 ? NULL : "true required";
    return p->width == 30000 && !p->choice && !p->flag ? NULL : "no changed candidate allowed";
}
static char *encode_params(const game_params *p, bool full)
{
    char buffer[64];
    (void)full;
    sprintf(buffer, "%d,%d,%d,%d", p->width, p->choice, p->flag, p->percent);
    return dupstr(buffer);
}
static void free_params(game_params *p) { sfree(p); }
static dword MCStringHash(const char *s)
{
    dword hash;
    hash = 5381UL;
    while (*s) hash = hash * 33UL + (unsigned char)*s++;
    return hash;
}
static int ChoiceCount(const char *s)
{
    char sep;
    int n;
    if (!s || !*s) return 0;
    sep = *s++; n = 1;
    while (*s) if (*s++ == sep) n++;
    return n;
}
#include "customcandidate.inc"

static void setup(const char *width, const char *choices)
{
    game_params *p;
    memset(items, 0, sizeof(items));
    items[0].type = C_STRING; items[0].u.string.sval = (char *)width;
    items[1].type = C_CHOICES; items[1].u.choices.choicenames = choices;
    items[2].type = C_BOOLEAN;
    p = custom_params(items); original = *p; free_params(p);
    fe.me = (midend *)1; config = items; configKind = CFG_SETTINGS;
}
static void check_unchanged(config_item *saved)
{
    assert(!memcmp(items, saved, sizeof(items)));
    assert(live == 0);
}
int main(void)
{
    config_item saved[4];
    testgame.custom_params = custom_params;
    testgame.validate_params = validate_params;
    testgame.encode_params = encode_params;
    testgame.free_params = free_params;

    mode = 0; setup("7", ":one:two"); memcpy(saved, items, sizeof(items));
    MCPrepareCustomCandidate();
    assert(mcCandidateField == 0 && mcCandidateType == C_STRING);
    assert(!strcmp(mcCandidateText, "9")); check_unchanged(saved);

    mode = 1; setup("20%", ":one:two"); memcpy(saved, items, sizeof(items));
    MCPrepareCustomCandidate();
    assert(mcCandidateField == 0 && !strcmp(mcCandidateText, "21%")); check_unchanged(saved);

    mode = 2; setup("shape", ":one:two"); memcpy(saved, items, sizeof(items));
    MCPrepareCustomCandidate();
    assert(mcCandidateField == 1 && mcCandidateType == C_CHOICES && mcCandidateChoice == 1);
    check_unchanged(saved);

    mode = 3; setup("shape", ":only"); memcpy(saved, items, sizeof(items));
    MCPrepareCustomCandidate();
    assert(mcCandidateField == 2 && mcCandidateType == C_BOOLEAN && mcCandidateChoice == 1);
    check_unchanged(saved);

    mode = 4; setup("30000", ":one:two"); memcpy(saved, items, sizeof(items));
    MCPrepareCustomCandidate(); assert(mcCandidateField == -1); check_unchanged(saved);

    configKind = CFG_PREFS; MCPrepareCustomCandidate();
    assert(mcCandidateField == -1); check_unchanged(saved);
    puts("PASS Custom oracle: validation fallback, percent suffix, choices, boolean, no-candidate rollback and zero retained allocations");
    return 0;
}
C
gcc -std=c99 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
    -I../../upstream -I. build-oracle/oracle-test.c -o build-oracle/oracle-test
ASAN_OPTIONS=detect_leaks=0 ./build-oracle/oracle-test
