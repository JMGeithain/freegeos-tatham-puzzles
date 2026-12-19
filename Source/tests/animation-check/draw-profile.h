#ifndef ANIM_DRAW_PROFILE_H
#define ANIM_DRAW_PROFILE_H
typedef struct {
    word textCalls, fontCalls, widthCalls, metricCalls;
    dword fontTicks, widthTicks, metricTicks, textTicks;
    word colourRequests, colourNative, colourSuppressed;
    dword colourTicks;
    word startCalls, endCalls, rectCalls, lineCalls, polygonCalls, circleCalls;
    dword startTicks, endTicks, rectTicks, lineTicks, polygonTicks, circleTicks;
} AnimDrawProfile;
void _pascal AnimDrawProfileReset(void);
void _pascal AnimDrawProfileQuery(AnimDrawProfile *result);
#endif
