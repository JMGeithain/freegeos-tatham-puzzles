#ifndef MENU_CHECK_STATE_H
#define MENU_CHECK_STATE_H

typedef struct {
    word nstates, statepos;
    dword historyHash, activeHash;
    float animTime, animPosition, flashTime, flashPosition;
} MenuEngineState;

void _pascal MenuMidendQuery(midend *me, MenuEngineState *stateP);
int _pascal MenuMidendLastMove(midend *me);
float _pascal MenuMidendElapsed(midend *me);
void _pascal MenuMidendSetElapsed(midend *me, float elapsed);

#endif
