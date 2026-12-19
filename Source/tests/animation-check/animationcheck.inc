/* Test-only process-owned driver. Retains production timer and Gr calls. */
#include <file.h>
#include <geode.h>
#include <sysstats.h>
#include "menustate.h"
#if AC_SUBCOST
#include "draw-profile.h"
#endif
extern void _pascal AnimMidendQuery(midend *me, MenuEngineState *stateP);
extern float _pascal AnimMidendFlash(midend *me, int variant);
extern float _pascal AnimMidendFlashAt(midend *me, int variant, float position);
#if defined(__GEOS__) && defined(__WATCOM__)
#pragma code_seg("ANIMATIONCHECKCODE")
#endif
#define AC_MAX_FRAMES 128
typedef struct {
    dword tick, interval, drawTicks, handlerTicks, queryTicks;
    float elapsed;
    float animBefore, animAfter, animLength, flashBefore, flashAfter, flashLength;
    dword pixelHash, captureTicks;
#if AC_SUBCOST
    AnimDrawProfile drawing;
#endif
#if AC_SETTLED_MAX
    dword paintSerial, paintAge;
#endif
} ACFrame;
static ACFrame acFrames[AC_MAX_FRAMES];
static word acCount, acStep, acRetries, acFailures, acMode, acPass;
static word acKind, acVariant, acOperation;
static word acTrial, acPhasePosition;
static dword acPhaseHash, acPhaseTicks, acLockBeforeHash;
static Boolean acActive, acFramePending;
static Boolean acLegalOkay;
static Boolean acPreviousChecked;
static Boolean acForcePixelCheck;
static dword acPaintSerial, acPaintTick, acRequestedPaint, acSettledPaint, acPreflightHash;
static dword acDrawStart, acDrawEnd, acBeforeQuery, acLastStart, acStartTick;
static dword acMoveTicks, acHash, acHashTicks;
static word acInitialAnim, acInitialFlash, acNormalW, acNormalH;
static FileHandle acReportH;
static char acLine[256];
static byte acPixels[3072];
#if AC_SUBCOST
static AnimDrawProfile acKeyDrawing;
#endif
static void _pascal ACPaintComplete(void)
{
    acPaintSerial++; acPaintTick = TimerGetCount();
}
static void _pascal ACReport(const char *text)
{
    if (!acReportH) return;
    FileWrite(acReportH, text, strlen(text), FALSE);
    FileWrite(acReportH, "\r\n", 2, FALSE); FileCommit(acReportH, FALSE);
}
static void _pascal ACCheck(Boolean okay, const char *text)
{
    sprintf(acLine, "%s %s", okay ? "PASS" : "FAIL", text); ACReport(acLine);
    if (!okay) acFailures++;
}
static void _pascal ACMemory(const char *phase)
{
    dword paragraphs;
    /* Kernel SGI_LargestFreeBlock returns HM_size (paragraphs); its C wrapper
     * does not convert to bytes despite the public C reference's wording. */
    paragraphs = SysGetInfo(SGIT_LARGEST_FREE_BLOCK);
    sprintf(acLine, "MEMORY phase=%s largest_free_paragraphs=%lu largest_free_bytes=%lu processes=%lu",
        phase, paragraphs, paragraphs << 4,
        SysGetInfo(SGIT_NUMBER_OF_PROCESSES)); ACReport(acLine);
}
static void _pascal ACComplete(void)
{
    ACReport(acFailures ? "FAIL ANIMATION CHECK COMPLETE" : "PASS ANIMATION CHECK COMPLETE");
    FileClose(acReportH, FALSE); acReportH = 0;
}
static void _pascal ACProcessDetach(void)
{
    if (!acReportH) return;
    if (acStep == 180) {
        ACCheck(!currentDoc && !currentFile && !fe.me && !engineReady,
            "native application detach follows complete document release");
        ACMemory("native-detach"); ACComplete();
    } else {
        ACReport("ABORTED before native animation suite completed");
        FileClose(acReportH, FALSE); acReportH = 0;
    }
}
static word _pascal ACMilliseconds(float time)
{
    if (time <= 0.0F) return 0;
    if (time >= 60.0F) return 60000;
    return (word)(time * 1000.0F + 0.5F);
}
static void _pascal ACSchedule(void)
{
    word timerID;
    TimerStart(TIMER_EVENT_ONE_SHOT, ConstructOptr(GeodeGetProcessHandle(), 0),
        30, MSG_AC_STEP, 0, &timerID);
}
/* op=0 hashes actual pixels; op=1 writes reference; op=2 compares bytes.
 * Only RGB24 pixel payload is used, excluding pointer and allocation padding.
 * All IO/full-board comparison occurs outside performance passes. */
static Boolean _pascal ACPixelStream(word op, FileHandle reference)
{
    GStateHandle gs;
    MemHandle bitmapH;
    Bitmap *bitmapP;
    byte *pixelP;
    byte pointerFlags;
    XYSize copied;
    word x, y, w, h, bytes, i;
    Boolean okay;
    dword started, hash;
    started = TimerGetCount(); hash = 5381UL; okay = TRUE;
    pointerFlags = PuzzleDrawHidePointer(); gs = GrCreateState(fe.window);
    for (y = 0; y < fe.height && okay; y += 16) {
        for (x = 0; x < fe.width && okay; x += 64) {
            w = fe.width - x; if (w > 64) w = 64;
            h = fe.height - y; if (h > 16) h = 16;
            bitmapH = GrGetBitmap(gs, x, y, w, h, &copied);
            if (!bitmapH) { okay = FALSE; break; }
            bitmapP = MemLock(bitmapH); bytes = w * h * 3;
            if (bitmapP->B_type != BMF_24BIT || bitmapP->B_compact ||
                bitmapP->B_width != w || bitmapP->B_height != h) okay = FALSE;
            if (okay) {
                pixelP = (byte *)(bitmapP + 1);
                if (op == 1) FileWrite(reference, pixelP, bytes, FALSE);
                else if (op == 2) {
                    if (FileRead(reference, acPixels, bytes, FALSE) != bytes ||
                        memcmp(acPixels, pixelP, bytes)) okay = FALSE;
                } else for (i = 0; i < bytes; i++) hash = hash * 33UL + pixelP[i];
            }
            MemUnlock(bitmapH); MemFree(bitmapH);
        }
    }
    GrDestroyState(gs); PuzzleDrawRestorePointer(pointerFlags);
    acHash = hash; acHashTicks = TimerGetCount() - started; return okay;
}
static void _pascal ACCompareRedraw(void)
{
    FileHandle pixelsH;
    Boolean saved, equal;
    dword started;
    if (AC_QUICK && !acForcePixelCheck) {
        ACReport("PIXEL_COMPARE_SKIPPED quick_subcost_probe_prior_baseline_has_exact_pixel_evidence=1");
        return;
    }
    started = TimerGetCount(); FilePushDir(); FileSetStandardPath(SP_DOCUMENT);
    pixelsH = FileCreate("ACPIX.TMP", FCF_NATIVE | FILE_CREATE_TRUNCATE |
        FILE_ACCESS_RW | FILE_DENY_NONE, 0);
    saved = pixelsH && ACPixelStream(1, pixelsH);
    if (saved) {
        FilePos(pixelsH, 0, FILE_POS_START); Repaint(TRUE);
        equal = ACPixelStream(2, pixelsH);
        ACCheck(equal, "settled native pixels exactly equal forced full redraw");
    } else ACCheck(FALSE, "saved RGB24 reference for exact redraw comparison");
    if (pixelsH) FileClose(pixelsH, FALSE);
    FileDelete("ACPIX.TMP"); FilePopDir();
    sprintf(acLine, "PIXEL_COMPARE mode=%s ticks=%lu", acMode ? "max" : "normal",
        TimerGetCount() - started); ACReport(acLine);
}
static void _pascal ACFrameBefore(dword now, float elapsed)
{
    MenuEngineState state;
    ACFrame *frame;
    acFramePending = FALSE;
    if (!acActive || acCount >= AC_MAX_FRAMES) return;
    acBeforeQuery = TimerGetCount(); AnimMidendQuery(fe.me, &state);
    if (state.animTime <= 0.0F && state.flashTime <= 0.0F) return;
    frame = &acFrames[acCount]; memset(frame, 0, sizeof(*frame));
    frame->elapsed = elapsed;
    frame->animBefore = state.animPosition;
    frame->animLength = state.animTime;
    frame->flashBefore = state.flashPosition;
    frame->flashLength = state.flashTime;
#if AC_SETTLED_MAX
    frame->paintSerial = acPaintSerial; frame->paintAge = now - acPaintTick;
#endif
#if AC_SUBCOST
    AnimDrawProfileReset();
#endif
    acDrawStart = TimerGetCount(); frame->tick = now;
    frame->interval = now - acLastStart;
    frame->queryTicks = acDrawStart - acBeforeQuery;
    acLastStart = now; acFramePending = TRUE;
}
static void _pascal ACFrameDrawDone(void)
{
    if (acFramePending) acDrawEnd = TimerGetCount();
}
static void _pascal ACFrameAfter(void)
{
    MenuEngineState state;
    ACFrame *frame;
    dword ended;
    if (!acFramePending) return;
    ended = TimerGetCount(); frame = &acFrames[acCount];
    frame->drawTicks = acDrawEnd - acDrawStart;
    frame->handlerTicks = ended - acDrawStart;
    AnimMidendQuery(fe.me, &state);
    frame->animAfter = state.animPosition;
    frame->flashAfter = state.flashPosition;
#if AC_SUBCOST
    AnimDrawProfileQuery(&frame->drawing);
#endif
    frame->queryTicks += TimerGetCount() - ended;
    if (acPass && AC_EVIDENCE && !AC_QUICK &&
        ((state.animTime > 0.0F && state.animPosition > 0.0F) ||
         (state.flashTime > 0.0F && state.flashPosition > 0.0F) ||
         (state.animTime <= 0.0F && state.flashTime <= 0.0F))) {
        if (ACPixelStream(0, 0)) frame->pixelHash = acHash;
        frame->captureTicks = acHashTicks;
    }
    acCount++; acFramePending = FALSE;
}
static void _pascal ACBegin(word pass, word kind, word operation)
{
    acCount = 0; acPass = pass; acKind = kind; acOperation = operation;
    acActive = TRUE; acStartTick = acLastStart = TimerGetCount();
    acPhasePosition = 0; acPhaseHash = acPhaseTicks = 0;
#if AC_SUBCOST
    AnimDrawProfileReset();
#endif
}
static void _pascal ACInitialState(dword started)
{
    MenuEngineState state;
    acMoveTicks = TimerGetCount() - started;
    MenuMidendQuery(fe.me, &state);
    acInitialAnim = ACMilliseconds(state.animTime);
    acInitialFlash = ACMilliseconds(state.flashTime);
#if AC_SUBCOST
    AnimDrawProfileQuery(&acKeyDrawing);
#endif
}
static void _pascal ACStart(word pass, int key)
{
    dword started;
    ACBegin(pass, 0, key == UI_UNDO ? 1 : 2);
    started = TimerGetCount(); Key(0, 0, key); ACInitialState(started);
}
static void _pascal ACFreshLaser(word pass)
{
    dword started;
    ACBegin(pass, 0, 3); started = TimerGetCount();
    Key(0, 0, CURSOR_RIGHT); Key(0, 0, CURSOR_SELECT);
    ACInitialState(started);
}
static void _pascal ACStartFlash(word pass)
{
    config_item *prefs;
    char *title;
    const char *error;
    word i;
    dword started;
    if (!strcmp(AC_GAME, "map")) {
        prefs = midend_get_config(fe.me, CFG_PREFS, &title); sfree(title);
        if (prefs) {
            for (i = 0; prefs[i].type != C_END; i++)
                if (prefs[i].kw && !strcmp(prefs[i].kw, "flash-type"))
                    prefs[i].u.choices.selected = acVariant;
            error = midend_set_config(fe.me, CFG_PREFS, prefs);
            ACCheck(error == (const char *)0, "Map flash preference selected through backend config");
            free_cfg(prefs);
        }
    }
    ACBegin(pass, 1, 4); started = TimerGetCount();
    fe.draw.gs = GrCreateState(fe.window); PuzzleDrawReset(&fe.draw, fe.draw.gs);
    if (pass && AC_EVIDENCE_PHASE_MS) {
        acPhasePosition = AC_EVIDENCE_PHASE_MS;
        AnimMidendFlashAt(fe.me, acVariant, (float)acPhasePosition / 1000.0F);
    } else AnimMidendFlash(fe.me, acVariant);
    GrDestroyState(fe.draw.gs); fe.draw.gs = 0; RefreshControls();
    ACInitialState(started);
    if (acPhasePosition && ACPixelStream(0, 0)) {
        acPhaseHash = acHash; acPhaseTicks = acHashTicks;
    }
}
static Boolean _pascal ACSettled(void)
{
    MenuEngineState state;
    MenuMidendQuery(fe.me, &state);
    return state.animTime <= 0.0F && state.flashTime <= 0.0F;
}
static void _pascal ACFinish(void)
{
    word i, j, intermediate, distinct;
    Boolean newHash;
    ACFrame *frame;
    dword totalDraw, maxDraw, maxGap;
    acActive = FALSE; intermediate = 0; distinct = acPhaseHash ? 1 : 0;
    totalDraw = maxDraw = maxGap = 0;
    sprintf(acLine, "PROFILE mode=%s pass=%s kind=%s variant=%u operation=%u trial=%u view=%u,%u tile=%d frames=%u move_ticks=%lu initial_anim_ms=%u initial_flash_ms=%u",
        acMode ? "max" : "normal", acPhasePosition ? "phase-evidence" :
            acPass && !AC_QUICK ? "pixel-evidence" : "timing",
        acKind ? "test-only-flash" : "legal-move", acVariant, acOperation, acTrial,
        fe.width, fe.height, midend_tilesize(fe.me), acCount, acMoveTicks,
        acInitialAnim, acInitialFlash); ACReport(acLine);
    if (acPhasePosition) {
        sprintf(acLine, "PHASE_EVIDENCE position_ms=%u duration_ms=%u pixels=%08lx capture_ticks=%lu native_timer_frame=0 fps_applicable=0",
            acPhasePosition, acInitialFlash, acPhaseHash, acPhaseTicks); ACReport(acLine);
    }
#if AC_SUBCOST
    sprintf(acLine, "KEY_PRIMITIVES start=%u/%lu end=%u/%lu rect=%u/%lu line=%u/%lu polygon=%u/%lu circle=%u/%lu counts_ticks=1",
        acKeyDrawing.startCalls, acKeyDrawing.startTicks, acKeyDrawing.endCalls, acKeyDrawing.endTicks,
        acKeyDrawing.rectCalls, acKeyDrawing.rectTicks, acKeyDrawing.lineCalls, acKeyDrawing.lineTicks,
        acKeyDrawing.polygonCalls, acKeyDrawing.polygonTicks, acKeyDrawing.circleCalls, acKeyDrawing.circleTicks);
    ACReport(acLine);
#endif
    for (i = 0; i < acCount; i++) {
        frame = &acFrames[i];
        if ((frame->animAfter && frame->animAfter < frame->animLength) ||
            (frame->flashAfter && frame->flashAfter < frame->flashLength)) intermediate++;
        if (frame->pixelHash) {
            newHash = frame->pixelHash != acPhaseHash;
            for (j = 0; j < i; j++) if (acFrames[j].pixelHash == frame->pixelHash) newHash = FALSE;
            if (newHash) distinct++;
        }
        totalDraw += frame->drawTicks;
        if (frame->drawTicks > maxDraw) maxDraw = frame->drawTicks;
        if (frame->interval > maxGap) maxGap = frame->interval;
        sprintf(acLine, "FRAME %u start=%lu gap=%lu draw=%lu handler=%lu query=%lu dt=%u anim=%u>%u/%u flash=%u>%u/%u pixels=%08lx capture=%lu",
            i, frame->tick - acStartTick, frame->interval, frame->drawTicks,
            frame->handlerTicks, frame->queryTicks, ACMilliseconds(frame->elapsed), ACMilliseconds(frame->animBefore),
            ACMilliseconds(frame->animAfter), ACMilliseconds(frame->animLength),
            ACMilliseconds(frame->flashBefore), ACMilliseconds(frame->flashAfter),
            ACMilliseconds(frame->flashLength), frame->pixelHash, frame->captureTicks);
        ACReport(acLine);
#if AC_SETTLED_MAX
        sprintf(acLine, "PAINT_STATE frame=%u serial=%lu age_ticks=%lu", i,
            frame->paintSerial, frame->paintAge); ACReport(acLine);
#endif
#if AC_SUBCOST
        sprintf(acLine, "SUBCOST frame=%u text_calls=%u font_calls=%u width_calls=%u metric_calls=%u font_ticks=%lu width_ticks=%lu metric_ticks=%lu text_ticks=%lu other_ticks=%lu",
            i, frame->drawing.textCalls, frame->drawing.fontCalls,
            frame->drawing.widthCalls, frame->drawing.metricCalls,
            frame->drawing.fontTicks, frame->drawing.widthTicks,
            frame->drawing.metricTicks, frame->drawing.textTicks,
            frame->drawTicks - frame->drawing.fontTicks - frame->drawing.widthTicks -
                frame->drawing.metricTicks - frame->drawing.textTicks);
        ACReport(acLine);
        sprintf(acLine, "PRIMITIVES frame=%u start=%u/%lu end=%u/%lu rect=%u/%lu line=%u/%lu polygon=%u/%lu circle=%u/%lu counts_ticks=1",
            i, frame->drawing.startCalls, frame->drawing.startTicks,
            frame->drawing.endCalls, frame->drawing.endTicks, frame->drawing.rectCalls, frame->drawing.rectTicks,
            frame->drawing.lineCalls, frame->drawing.lineTicks,
            frame->drawing.polygonCalls, frame->drawing.polygonTicks,
            frame->drawing.circleCalls, frame->drawing.circleTicks); ACReport(acLine);
        sprintf(acLine, "COLOUR frame=%u requests=%u native_setters=%u suppressed=%u native_ticks=%lu subset_of_other_graphics=1",
            i, frame->drawing.colourRequests, frame->drawing.colourNative,
            frame->drawing.colourSuppressed, frame->drawing.colourTicks);
        ACReport(acLine);
#endif
    }
    sprintf(acLine, "SUMMARY intermediate=%u draw_total=%lu draw_max=%lu gap_max=%lu timer_hz=60 requested_fps=30 evidence_capture_in_fps=0 pixel_hashes_distinct=%u",
        intermediate, totalDraw, maxDraw, maxGap, distinct); ACReport(acLine);
    if (!acPass && !acKind && acInitialAnim)
        ACCheck(intermediate >= 2, "timing pass recorded at least two intermediate native frames");
    if (acPass && AC_EVIDENCE && !AC_QUICK && (acInitialAnim || acInitialFlash)) {
        if (distinct >= 2 && (intermediate || (acPhasePosition && acPhaseHash)))
            ACReport("EVIDENCE distinct_intermediate_pixels=1");
        else ACReport("LIMITATION distinct_intermediate_pixels=0 visual variation was not demonstrated by this capture pass");
    }
    if (!acCount) ACReport(acKind ?
        "SKIP flash renderer fixture invariant unavailable; no flash FPS measured" :
        "OBSERVED instant move: FPS not applicable; conditional completion flashes may remain unexercised");
    if (acCount == AC_MAX_FRAMES) ACCheck(FALSE, "frame collector did not overflow");
}
/* Legal input search adapted from tests/menu-check's process-owned helper. */
static Boolean _pascal ACChanged(dword before)
{
    MenuEngineState state;
    MenuMidendQuery(fe.me, &state); return state.activeHash != before;
}
static Boolean _pascal ACGesture(int x, int y, int tx, int ty, dword before)
{
    Key(x, y, LEFT_BUTTON);
    if (x != tx || y != ty) Key(tx, ty, LEFT_DRAG);
    Key(tx, ty, LEFT_RELEASE); return ACChanged(before);
}
static Boolean _pascal ACEntry(dword before)
{
    const char *keys;
    keys = "1234567890gGvVzZbBwW";
    while (*keys) {
        Key(0, 0, *keys++);
        if (ACChanged(before)) return TRUE;
    }
    return FALSE;
}
static Boolean _pascal ACLegalMove(void)
{
    int i, j, k, l, x, y, tx, ty, n;
    MenuEngineState before;
    MenuMidendQuery(fe.me, &before);
    if (!strcmp(AC_GAME, "blackbox")) {
        Key(0, 0, CURSOR_UP); Key(0, 0, CURSOR_SELECT);
        if (ACChanged(before.activeHash)) return TRUE;
    }
    if (!strcmp(AC_GAME, "untangle")) {
        Key(0, 0, CURSOR_SELECT); Key(0, 0, CURSOR_SELECT);
        Key(0, 0, CURSOR_RIGHT); Key(0, 0, CURSOR_SELECT);
        if (ACChanged(before.activeHash)) return TRUE;
    }
    if (!strcmp(AC_GAME, "guess")) {
        for (i = 0; i < 16; i++) Key(0, 0, CURSOR_LEFT);
        for (i = '1'; i <= '9'; i++) Key(0, 0, i);
        Key(0, 0, CURSOR_SELECT);
        if (ACChanged(before.activeHash)) return TRUE;
    }
    for (i = 0; i < 4; i++) {
        Key(0, 0, CURSOR_UP + i); Key(0, 0, CURSOR_SELECT);
        if (ACChanged(before.activeHash)) return TRUE;
        if (ACEntry(before.activeHash)) return TRUE;
    }
    for (i = 1; i <= 3; i++) for (j = 1; j <= 3; j++) {
        x = fe.draw.ox + fe.draw.width * i / 4;
        y = fe.draw.oy + fe.draw.height * j / 4;
        if (ACGesture(x, y, x, y, before.activeHash)) return TRUE;
        if (ACEntry(before.activeHash)) return TRUE;
        Key(x, y, RIGHT_BUTTON); Key(x, y, RIGHT_RELEASE);
        if (ACChanged(before.activeHash)) return TRUE;
    }
    if (!strcmp(AC_GAME, "samegame")) for (i = 0; i < 24; i++) {
        for (j = 0; j < 24; j++) {
            Key(0, 0, CURSOR_SELECT); Key(0, 0, CURSOR_SELECT);
            if (ACChanged(before.activeHash)) return TRUE;
            Key(0, 0, CURSOR_RIGHT);
        }
        Key(0, 0, CURSOR_DOWN);
    }
    if (!strcmp(AC_GAME, "pegs")) {
        n = 7;
        for (i = 0; i < n; i++) for (j = 0; j < n; j++) {
            x = fe.draw.ox + fe.draw.width * (2*i+1) / (2*n);
            y = fe.draw.oy + fe.draw.height * (2*j+1) / (2*n);
            for (k = 0; k < 4; k++) {
                tx = i + (k == 0 ? -2 : k == 1 ? 2 : 0);
                ty = j + (k == 2 ? -2 : k == 3 ? 2 : 0);
                if (tx < 0 || ty < 0 || tx >= n || ty >= n) continue;
                tx = fe.draw.ox + fe.draw.width * (2*tx+1) / (2*n);
                ty = fe.draw.oy + fe.draw.height * (2*ty+1) / (2*n);
                if (ACGesture(x, y, tx, ty, before.activeHash)) return TRUE;
            }
        }
    }
    if (!strcmp(AC_GAME, "signpost") || !strcmp(AC_GAME, "map")) {
        n = !strcmp(AC_GAME, "map") ? 6 : 4;
        for (i = 0; i < n; i++) for (j = 0; j < n; j++) {
            x = fe.draw.ox + fe.draw.width * (2*i+1) / (2*n);
            y = fe.draw.oy + fe.draw.height * (2*j+1) / (2*n);
            for (k = 0; k < n; k++) for (l = 0; l < n; l++) {
                if (i == k && j == l) continue;
                tx = fe.draw.ox + fe.draw.width * (2*k+1) / (2*n);
                ty = fe.draw.oy + fe.draw.height * (2*l+1) / (2*n);
                if (ACGesture(x, y, tx, ty, before.activeHash)) return TRUE;
            }
        }
    }
    return FALSE;
}
@method PuzzleProcessClass, MSG_GEN_PROCESS_OPEN_APPLICATION
{
    @callsuper();
    FilePushDir(); FileSetStandardPath(SP_DOCUMENT);
    acReportH = FileCreate(AC_REPORT, FCF_NATIVE | FILE_CREATE_TRUNCATE |
        FILE_ACCESS_W | FILE_DENY_NONE, 0); FilePopDir();
    ACReport("START " AC_GAME " native production timer/Gr animation profile");
    ACReport("SUPPORTED class=" AC_CLASS " native_ticks=60Hz timer_period=2ticks source_callbacks=production");
    ACReport("MEASUREMENT timing pass has no bitmap capture or IO; evidence pass is excluded from FPS");
    acStep = 0; ACSchedule();
}
@method PuzzleProcessClass, MSG_AC_STEP
{
    DocumentCommonParams params;
    word fileOrError;
    Boolean error;
    GeodeLoadError loadError;
    GeodeHandle next;
    const char *solveError;
    dword started;
    if (acStep == 91) {
        if (currentDoc || currentFile || fe.me || engineReady) {
            if (++acRetries < 120) { ACSchedule(); return; }
            ACCheck(FALSE, "native document closed and released engine before handoff");
            ACComplete(); acStep = 100; return;
        }
        ACCheck(TRUE, "native document closed and released engine before handoff");
        ACMemory("after-document-close");
        next = UserLoadApplication(0, 0, 0, AC_NEXT, SP_APPLICATION, &loadError);
        ACCheck(next != 0xffff, "launched next native animation checker");
        if (next == 0xffff) { ACComplete(); acStep = 100; return; }
        acStep = 180;
        @send PuzzleApp::MSG_META_QUIT();
        return;
    }
    if (acStep == 0) {
        if (!acPreviousChecked && AC_PREVIOUS[0]) {
            if (GeodeFind(AC_PREVIOUS, 8, GA_PROCESS, 0)) {
                if (++acRetries < 120) { ACSchedule(); return; }
                ACCheck(FALSE, "previous native application released before New");
                ACComplete(); acStep = 100; return;
            }
            ACCheck(TRUE, "previous native application released before New");
            acPreviousChecked = TRUE; acRetries = 0;
        }
        ACMemory("before-native-New");
        @send PuzzleDocuments::MSG_GEN_DOCUMENT_CONTROL_INITIATE_NEW_DOC();
        acStep = 1; ACSchedule(); return;
    }
    if (!engineReady || !currentDoc || !fe.window || !fe.me) {
        if (++acRetries < 120) { ACSchedule(); return; }
        ACCheck(FALSE, "document and native view became ready"); return;
    }
    if (acStep == 1) {
        char *gameID;
        gameID = midend_get_game_id(fe.me);
        ACReport("GAME_ID (the next line is the exact reproducible native fixture)");
        ACReport(gameID); sfree(gameID);
        acNormalW = fe.width; acNormalH = fe.height;
        ACBegin(0, 0, 0); started = TimerGetCount();
        acLegalOkay = ACLegalMove(); ACInitialState(started);
        acStep = 11; ACSchedule(); return;
    }
    if (acStep == 11) {
        if (!ACSettled()) { ACSchedule(); return; }
        ACFinish(); ACCheck(acLegalOkay, "legal native input created a real history state");
        ACCompareRedraw(); acStep = 2; ACSchedule(); return;
    }
    if (acStep == 2 || acStep == 6) {
        if (!ACSettled()) { ACSchedule(); return; }
        if (acStep == 6 && !strcmp(AC_GAME, "blackbox")) ACFreshLaser(0);
        else ACStart(0, UI_UNDO);
        acStep++; ACSchedule(); return;
    }
    if (acStep == 3 || acStep == 7) {
        if (!ACSettled()) { ACSchedule(); return; }
        ACFinish(); ACCompareRedraw();
        if (acStep == 7 && !strcmp(AC_GAME, "blackbox")) ACFreshLaser(1);
        else ACStart(1, UI_REDO);
        acStep++; ACSchedule(); return;
    }
    if (acStep == 4 || acStep == 8) {
        if (!ACSettled()) { ACSchedule(); return; }
        ACFinish(); ACCompareRedraw();
        if (!acMode) {
            @send PuzzlePrimary::MSG_GEN_DISPLAY_SET_MAXIMIZED();
            acMode = 1; acStep = 5; ACSchedule(); return;
        }
        if (AC_WARM_REPEATS && AC_HAS_ANIMATION) {
            acTrial = 1; ACStart(0, UI_UNDO);
            acStep = 81; ACSchedule(); return;
        }
        acStep = 9; ACSchedule(); return;
    }
    if (acStep == 81) {
        if (!ACSettled()) { ACSchedule(); return; }
        ACFinish(); ACCompareRedraw();
        acTrial = 2; ACStart(0, UI_REDO);
        acStep = 82; ACSchedule(); return;
    }
    if (acStep == 82) {
        if (!ACSettled()) { ACSchedule(); return; }
        ACFinish(); ACCompareRedraw(); acTrial = 0;
        if (AC_NET_LOCK_SMOKE) {
            ACCheck(ACPixelStream(0, 0), "captured Net board before real lock input");
            acLockBeforeHash = acHash;
            Key(0, 0, CURSOR_SELECT2);
            acStep = 83; ACSchedule(); return;
        }
        acStep = 9; ACSchedule(); return;
    }
    if (acStep == 83) {
        if (!ACSettled()) { ACSchedule(); return; }
        ACCheck(ACPixelStream(0, 0), "captured Net board after real lock input");
        sprintf(acLine, "NET_LOCK_PIXELS before=%08lx after=%08lx input=CURSOR_SELECT2 legitimate_transition=1",
            acLockBeforeHash, acHash); ACReport(acLine);
        ACCheck(acHash != acLockBeforeHash, "Net lock high-bit state changed actual native pixels");
        ACCompareRedraw(); Key(0, 0, UI_UNDO);
        acStep = 84; ACSchedule(); return;
    }
    if (acStep == 84) {
        if (!ACSettled()) { ACSchedule(); return; }
        ACCompareRedraw(); acStep = 9; ACSchedule(); return;
    }
    if (acStep == 5) {
        if (fe.width <= acNormalW || fe.height <= acNormalH) {
            if (++acRetries < 120) { ACSchedule(); return; }
            ACCheck(FALSE, "maximize enlarged the native view"); return;
        }
        ACCheck(TRUE, "maximize enlarged the native view");
        if (AC_SETTLED_MAX) {
            acForcePixelCheck = TRUE; ACCompareRedraw(); acForcePixelCheck = FALSE;
            ACCheck(ACPixelStream(0, 0), "captured explicitly repainted max view before diagnostic");
            acPreflightHash = acHash; acRequestedPaint = acPaintSerial;
            @send PuzzleView::MSG_GEN_VIEW_REDRAW_CONTENT();
            acRetries = 0; acStep = 55; ACSchedule(); return;
        }
        acStep = 6; ACSchedule(); return;
    }
    if (acStep == 55) {
        if (acPaintSerial <= acRequestedPaint || TimerGetCount() - acPaintTick < 30) {
            if (++acRetries < 120) { ACSchedule(); return; }
            ACCheck(FALSE, "max diagnostic received a completed stable native expose");
            acStep = 90; ACSchedule(); return;
        }
        ACCheck(ACPixelStream(0, 0), "captured max view after native expose acknowledgement");
        sprintf(acLine, "MAX_PAINT_ACK requested_serial=%lu completed_serial=%lu stable_ticks=%lu pre_hash=%08lx post_hash=%08lx",
            acRequestedPaint, acPaintSerial, TimerGetCount() - acPaintTick, acPreflightHash, acHash); ACReport(acLine);
        ACCheck(acHash == acPreflightHash, "settled max expose pixels match explicit prepaint");
        acSettledPaint = acPaintSerial; acStep = 56; ACSchedule(); return;
    }
    if (acStep == 56) {
        if (acPaintSerial != acSettledPaint || TimerGetCount() - acPaintTick < 30) {
            acStep = 55; ACSchedule(); return;
        }
        ACReport("MAX_PREFLIGHT_READY actual_paint_ack=1 full_pixel_equality=1 stable_wait_ticks=30");
        acStep = 6; ACSchedule(); return;
    }
    if (acStep == 9) {
        if (!AC_HAS_FLASH || AC_QUICK) { acStep = 90; ACSchedule(); return; }
        ACReport("TEST_ONLY_FLASH_TRIGGER legitimate_completion_transition=0 production_game_state_flags_changed=0");
        solveError = (const char *)0;
        if (thegame.can_solve) {
            fe.draw.gs = GrCreateState(fe.window); PuzzleDrawReset(&fe.draw, fe.draw.gs);
            solveError = midend_solve(fe.me);
            GrDestroyState(fe.draw.gs); fe.draw.gs = 0; RefreshControls();
        }
        sprintf(acLine, "FLASH_FIXTURE solve_available=%u solve_error=%u status=%d board=%s",
            thegame.can_solve, solveError != (const char *)0, midend_status(fe.me),
            thegame.can_solve && !solveError ? "production-Solve" : "current-native-board");
        ACReport(acLine);
        if (solveError) ACReport(solveError);
        acMode = 0; acVariant = 0; acRetries = 0;
        @send PuzzlePrimary::MSG_GEN_DISPLAY_SET_NOT_MAXIMIZED();
        acStep = 20; ACSchedule(); return;
    }
    if (acStep == 20) {
        if (!ACSettled() || (!acMode && (fe.width > acNormalW || fe.height > acNormalH)) ||
            (acMode && (fe.width <= acNormalW || fe.height <= acNormalH))) {
            if (++acRetries < 120) { ACSchedule(); return; }
            ACCheck(FALSE, "flash fixture settled and view reached requested size");
            acStep = 90; ACSchedule(); return;
        }
        ACStartFlash(0); acStep = 21; ACSchedule(); return;
    }
    if (acStep == 21) {
        if (!ACSettled()) { ACSchedule(); return; }
        ACFinish(); ACCompareRedraw(); ACStartFlash(1);
        acStep = 22; ACSchedule(); return;
    }
    if (acStep == 22) {
        if (!ACSettled()) { ACSchedule(); return; }
        ACFinish(); ACCompareRedraw(); acVariant++;
        if (acVariant < AC_FLASH_VARIANTS) { acStep = 20; ACSchedule(); return; }
        if (!acMode) {
            acMode = 1; acVariant = 0; acRetries = 0;
            @send PuzzlePrimary::MSG_GEN_DISPLAY_SET_MAXIMIZED();
            acStep = 20; ACSchedule(); return;
        }
        acStep = 90; ACSchedule(); return;
    }
    if (acStep == 90) {
        if (AC_NEXT[0]) {
            memset(&params, 0, sizeof(params)); strcpy(params.DCP_name, AC_FILENAME);
            params.DCP_diskHandle = SP_DOCUMENT; params.DCP_docAttrs = GDA_READ_WRITE;
            params.DCP_flags = DOF_SAVE_AS_OVERWRITE_EXISTING_FILE;
            error = @call currentDoc::MSG_GEN_DOCUMENT_SAVE_AS(&fileOrError, &params);
            ACCheck(!error, "saved clean native test document before chain handoff");
            if (!error) {
                @send currentDoc::MSG_GEN_DOCUMENT_CLOSE(0);
                acStep = 91; acRetries = 0; ACSchedule(); return;
            }
        }
        ACComplete(); acStep = 100;
    }
}
