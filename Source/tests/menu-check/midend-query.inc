/* Appended to a test-only copy of the production middle layer. */
#include "menustate.h"

#if defined(__GEOS__) && defined(__WATCOM__)
#pragma code_seg("MCHECKPROFILECODE")
#endif

void _pascal MenuMidendQuery(midend *me, MenuEngineState *stateP)
{
    int i;
    const unsigned char *p;
    dword hash;

    memset(stateP, 0, sizeof(*stateP));
    if (!me) return;
    stateP->nstates = me->nstates;
    stateP->statepos = me->statepos;
    stateP->animTime = me->anim_time;
    stateP->animPosition = me->anim_pos;
    stateP->flashTime = me->flash_time;
    stateP->flashPosition = me->flash_pos;
    hash = 5381UL;
    for (i = 0; i < me->nstates; i++) {
        hash = hash * 33UL + me->states[i].movetype;
        p = (const unsigned char *)me->states[i].movestr;
        if (p) while (*p) hash = hash * 33UL + *p++;
        hash = hash * 33UL + 255;
        if (i + 1 == me->statepos) stateP->activeHash = hash;
    }
    stateP->historyHash = hash;
}

int _pascal MenuMidendLastMove(midend *me)
{
    return me && me->statepos ? me->states[me->statepos - 1].movetype : -1;
}
float _pascal MenuMidendElapsed(midend *me)
{
    return me ? me->elapsed : 0.0F;
}
void _pascal MenuMidendSetElapsed(midend *me, float elapsed)
{
    if (me) me->elapsed = elapsed;
}
