/* Test-only oracle for one valid, genuinely changed Custom field value. */
static int mcCandidateField = -1;
static int mcCandidateType;
static int mcCandidateChoice;
static char mcCandidateText[64];
static dword mcCandidateHash;

static Boolean _pascal MCCandidateParamsHash(dword *hashP)
{
    game_params *params;
    const char *error;
    char *encoded;
    Boolean valid;

    params = GAMECALL_custom_params(&thegame, config);
    if (!params) return FALSE;
    error = GAMECALL_validate_params(&thegame, params, true);
    valid = error == (const char *)0;
    if (valid) {
        encoded = GAMECALL_encode_params(&thegame, params, true);
        *hashP = MCStringHash(encoded);
        sfree(encoded);
    }
    GAMECALL_free_params(&thegame, params);
    return valid;
}

static void _pascal MCPrepareCustomCandidate(void)
{
    game_params *params;
    char *encoded;
    char *originalText;
    char *replacement;
    char candidate[64];
    const char *p;
    dword originalHash, hash;
    long value, changed;
    int i, j, pass, originalChoice, count;
    int deltas[3];
    Boolean percent, valid;

    mcCandidateField = -1;
    mcCandidateText[0] = 0;
    mcCandidateHash = 0;
    if (!fe.me || !config || configKind != CFG_SETTINGS) return;
    params = midend_get_params(fe.me);
    encoded = GAMECALL_encode_params(&thegame, params, true);
    originalHash = MCStringHash(encoded);
    sfree(encoded);
    GAMECALL_free_params(&thegame, params);
    deltas[0] = 1; deltas[1] = 2; deltas[2] = -1;

    for (pass = 0; pass < 3; pass++) {
        for (i = 0; i < configCount; i++) {
            if (pass == 0 && config[i].type == C_STRING) {
                originalText = config[i].u.string.sval;
                if (!originalText || !*originalText || strlen(originalText) >= sizeof(candidate)) continue;
                p = originalText;
                while (*p >= '0' && *p <= '9') p++;
                if (p == originalText) continue;
                percent = *p == '%' && !p[1];
                if (*p && !percent) continue;
                value = strtol(originalText, (char **)0, 10);
                if (value < 0 || value > 30000) continue;
                for (j = 0; j < 3; j++) {
                    changed = value + deltas[j];
                    if (changed < 0 || changed > 30000) continue;
                    sprintf(candidate, "%ld%s", changed, percent ? "%" : "");
                    replacement = dupstr(candidate);
                    config[i].u.string.sval = replacement;
                    valid = MCCandidateParamsHash(&hash);
                    config[i].u.string.sval = originalText;
                    sfree(replacement);
                    if (!valid || hash == originalHash) continue;
                    mcCandidateField = i;
                    mcCandidateType = C_STRING;
                    strcpy(mcCandidateText, candidate);
                    mcCandidateHash = hash;
                    return;
                }
            } else if (pass == 1 && config[i].type == C_CHOICES) {
                count = ChoiceCount(config[i].u.choices.choicenames);
                originalChoice = config[i].u.choices.selected;
                for (j = 0; j < count; j++) {
                    if (j == originalChoice) continue;
                    config[i].u.choices.selected = j;
                    valid = MCCandidateParamsHash(&hash);
                    config[i].u.choices.selected = originalChoice;
                    if (!valid || hash == originalHash) continue;
                    mcCandidateField = i;
                    mcCandidateType = C_CHOICES;
                    mcCandidateChoice = j;
                    mcCandidateHash = hash;
                    return;
                }
            } else if (pass == 2 && config[i].type == C_BOOLEAN) {
                originalChoice = config[i].u.boolean.bval;
                config[i].u.boolean.bval = !originalChoice;
                valid = MCCandidateParamsHash(&hash);
                config[i].u.boolean.bval = originalChoice;
                if (!valid || hash == originalHash) continue;
                mcCandidateField = i;
                mcCandidateType = C_BOOLEAN;
                mcCandidateChoice = !originalChoice;
                mcCandidateHash = hash;
                return;
            }
        }
    }
}
