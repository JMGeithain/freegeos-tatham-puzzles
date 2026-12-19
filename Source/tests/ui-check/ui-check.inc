
/* Test-only native UI automation. The production source is not modified. */
#include <sysstats.h>

static FileHandle uiReportH;
static word uiStep, uiRetries;
static Boolean uiFailed;
static word uiBaseWidth, uiBaseHeight, uiMaxWidth, uiMaxHeight;
static int uiBaseTile, uiMaxTile;
static char uiLine[256];
static char *uiSavedID;
static frontend uiLoadFrontend;

static void _pascal UIReport(const char *text)
{
    if (uiReportH) {
        FileWrite(uiReportH, text, strlen(text), FALSE);
        FileWrite(uiReportH, "\r\n", 2, FALSE);
        FileCommit(uiReportH, FALSE);
    }
}
static void _pascal UICheck(Boolean okay, const char *text)
{
    sprintf(uiLine, "%s %s", okay ? "PASS" : "FAIL", text);
    UIReport(uiLine);
    if (!okay) uiFailed = TRUE;
}
static void _pascal UIMemory(const char *phase)
{
    sprintf(uiLine, "MEMORY %s largest_free_raw=%lu", phase,
        SysGetInfo(SGIT_LARGEST_FREE_BLOCK));
    UIReport(uiLine);
}
static void _pascal UISchedule(void)
{
    word timerID;
    TimerStart(TIMER_EVENT_ONE_SHOT, ConstructOptr(GeodeGetProcessHandle(), 0),
        60, MSG_PZ_UI_CHECK_STEP, 0, &timerID);
}
@method PuzzleProcessClass, MSG_GEN_PROCESS_OPEN_APPLICATION
{
    @callsuper();
    FileSetStandardPath(SP_DOCUMENT);
    uiReportH = FileCreate("UICHK.TXT", FCF_NATIVE | FILE_CREATE_TRUNCATE |
        FILE_ACCESS_W | FILE_DENY_NONE, 0);
    UIReport("START " PUZZLE_TITLE " production UI integration check");
    uiStep = 0; UISchedule();
}
@include "capture.inc"
@method PuzzleProcessClass, MSG_PZ_UI_CHECK_STEP
{
    DocumentCommonParams params;
    word fileOrError;
    Boolean error, enabled;
    GeodeToken token;
    FileLongName filename;
    PuzzleSaveResult loaded;
    const char *loadError;
    midend *copy;
    char *copyID;
    GenDocumentAttrs attrs;
    word width, height;
    int tile;
#ifdef UI_CHECK_MINES
    VMFileHandle loadH;
#endif
#ifndef UI_CHECK_MINES
    int direction;
#endif

    if (uiStep == 0) {
        UIReport("STEP request native New");
        @send PuzzleDocuments::MSG_GEN_DOCUMENT_CONTROL_INITIATE_NEW_DOC();
        uiStep = 1; UISchedule(); return;
    }
    if (uiStep == 8) {
        if (currentDoc || currentFile || fe.me || engineReady) {
            if (++uiRetries < 60) { UISchedule(); return; }
            UICheck(FALSE, "native Close completed before timeout"); return;
        }
        UICheck(TRUE, "native Close released document, file and engine");
        UICheck(!fe.draw.status[0] && !lastStatus[0] && !controlsKnown && !dragButton,
            "native Close cleared status and input state");
        enabled = @call PuzzleView::MSG_GEN_GET_ENABLED();
        enabled |= @call Restart::MSG_GEN_GET_ENABLED();
        enabled |= @call GameID::MSG_GEN_GET_ENABLED();
        enabled |= @call RandomSeed::MSG_GEN_GET_ENABLED();
        enabled |= @call EditMenu::MSG_GEN_GET_ENABLED();
        enabled |= @call TypeMenu::MSG_GEN_GET_ENABLED();
        enabled |= @call GameButtons::MSG_GEN_GET_ENABLED();
        UICheck(!enabled, "native Close disabled document controls and view");
        enabled = @call UndoButton::MSG_GEN_CHECK_IF_FULLY_ENABLED();
        enabled |= @call RedoButton::MSG_GEN_CHECK_IF_FULLY_ENABLED();
        enabled |= @call RestartButton::MSG_GEN_CHECK_IF_FULLY_ENABLED();
        enabled |= @call SolveButton::MSG_GEN_CHECK_IF_FULLY_ENABLED();
        UICheck(!enabled, "native Close disabled gameplay buttons through their parent");
        enabled = @call NewButton::MSG_GEN_CHECK_IF_FULLY_ENABLED();
        UICheck(enabled, "native Close kept New available");
        if (fe.window) UICapture("UICLOSE.BIN");
        else UIReport("INFO disabled view has no live window to capture");
#ifdef UI_CHECK_MINES
        UIReport("INFO single-engine VM load after Close matches production ReadGame");
        UIMemory("before fresh VM load");
        FilePushDir(); FileSetStandardPath(SP_DOCUMENT);
        loadH = VMOpen("Puzzle UI Check", VMAF_FORCE_READ_ONLY, VMO_OPEN, 0);
        UICheck(loadH != 0, "reopened saved native VM file read-only after Close");
        if (loadH) {
            copy = midend_new(&uiLoadFrontend, &thegame, (const drawing_api *)0, (void *)0);
            loadError = (const char *)0;
            loaded = PuzzleLoadGame(loadH, copy, &loadError);
            UICheck(loaded == PUZZLE_SAVE_OK, "production VM file loaded into fresh engine");
            if (loaded == PUZZLE_SAVE_OK) {
                copyID = midend_get_game_id(copy);
                UICheck(!strcmp(copyID, uiSavedID), "native saved game identity round trip");
                sfree(copyID);
            }
            midend_free(copy); VMClose(loadH, FALSE);
        }
        FilePopDir();
        sfree(uiSavedID); uiSavedID = (char *)0;
        UIMemory("after fresh engine free and VM close");
#endif
        UIReport("STEP request native New after Close");
        @send PuzzleDocuments::MSG_GEN_DOCUMENT_CONTROL_INITIATE_NEW_DOC();
        uiStep = 9; uiRetries = 0; UISchedule(); return;
    }
    if (!engineReady || !currentDoc || !fe.window) {
        if (++uiRetries < 60) { UISchedule(); return; }
        UICheck(FALSE, "document/view ready before timeout"); return;
    }
    if (uiStep == 1) {
        uiBaseWidth = fe.width; uiBaseHeight = fe.height;
        uiBaseTile = midend_tilesize(fe.me);
        sprintf(uiLine, "INITIAL view=%u,%u tile=%d", fe.width, fe.height, uiBaseTile);
        UIReport(uiLine);
        UICheck(fe.width > 0 && fe.height > 0 && uiBaseTile > 0, "native board drawn");
#ifdef UI_CHECK_MINES
        Key(fe.draw.ox + fe.draw.width/2, fe.draw.oy + fe.draw.height/2, LEFT_BUTTON);
        Key(fe.draw.ox + fe.draw.width/2, fe.draw.oy + fe.draw.height/2, LEFT_RELEASE);
        UIReport("STEP native first click through production Key/draw");
#else
        Key(0, 0, CURSOR_UP);
        UIReport("STEP native Up through production Key/draw");
#endif
        uiStep = 2; UISchedule(); return;
    }
    if (uiStep == 2) {
#ifdef UI_CHECK_MINES
        UICheck(midend_can_undo(fe.me), "first click generated mines and created undo history");
#else
        for (direction = 1; direction < 4 && !midend_can_undo(fe.me); direction++)
            Key(0, 0, CURSOR_UP + direction);
        UICheck(midend_can_undo(fe.me), "directional key created undo history");
#endif
        Key(0, 0, UI_UNDO);
        UIReport("STEP native Undo through production Key/draw");
        uiStep = 3; UISchedule(); return;
    }
    if (uiStep == 3) {
        UIMemory("before first maximize");
        @call PuzzlePrimary::MSG_GEN_DISPLAY_SET_MAXIMIZED();
        uiStep = 4; UISchedule(); return;
    }
    if (uiStep == 4) {
        uiMaxWidth = fe.width; uiMaxHeight = fe.height;
        uiMaxTile = midend_tilesize(fe.me);
        sprintf(uiLine, "MAXIMIZED view=%u,%u tile=%d", fe.width, fe.height, uiMaxTile);
        UIReport(uiLine);
        UICheck(fe.width > uiBaseWidth && fe.height > uiBaseHeight && uiMaxTile > uiBaseTile,
            "maximize grew view and board tiles");
        @call PuzzlePrimary::MSG_GEN_DISPLAY_SET_NOT_MAXIMIZED();
        uiStep = 5; UISchedule(); return;
    }
    if (uiStep == 5) {
        width = fe.width; height = fe.height; tile = midend_tilesize(fe.me);
        sprintf(uiLine, "RESTORED view=%u,%u tile=%d", width, height, tile);
        UIReport(uiLine);
        UICheck(width < uiMaxWidth && height < uiMaxHeight && tile < uiMaxTile,
            "restore shrank view and board tiles");
        UIMemory("before Save As");
        memset(&params, 0, sizeof(params));
        strcpy(params.DCP_name, "Puzzle UI Check");
        params.DCP_diskHandle = SP_DOCUMENT;
        params.DCP_docAttrs = GDA_READ_WRITE;
        params.DCP_flags = DOF_SAVE_AS_OVERWRITE_EXISTING_FILE;
        uiSavedID = midend_get_game_id(fe.me);
        error = @call currentDoc::MSG_GEN_DOCUMENT_SAVE_AS(&fileOrError, &params);
        sprintf(uiLine, "SAVE_AS carry=%u result=%u", error, fileOrError);
        UIReport(uiLine);
        UICheck(!error, "native document Save As returned success");
        uiStep = 6; UISchedule(); return;
    }
    if (uiStep == 6) {
        memset(&token, 0, sizeof(token)); memset(filename, 0, sizeof(filename));
        error = FileGetHandleExtAttributes(currentFile, FEA_TOKEN, &token, sizeof(token));
        UICheck(!error && !memcmp(token.GT_chars, PUZZLE_TOKEN, 4),
            "saved document has native token " PUZZLE_TOKEN);
        @call currentDoc::MSG_GEN_DOCUMENT_GET_FILE_NAME(filename);
        sprintf(uiLine, "NATIVE_DOCUMENT_NAME %s", filename);
        UIReport(uiLine);
        UICheck(!strcmp(filename, "Puzzle UI Check"), "native saved filename has no extension");
        attrs = @call currentDoc::MSG_GEN_DOCUMENT_GET_ATTRS();
        UICheck(!(attrs & (GDA_DIRTY | GDA_UNTITLED)), "saved document is named and clean");
#ifdef UI_CHECK_MINES
        UIReport("INFO fresh VM verification deferred until Close releases old engine");
#else
        copy = midend_new(&uiLoadFrontend, &thegame, (const drawing_api *)0, (void *)0);
        loadError = (const char *)0;
        loaded = PuzzleLoadGame(currentFile, copy, &loadError);
        UICheck(loaded == PUZZLE_SAVE_OK, "production VM file loaded into fresh engine");
        if (loaded == PUZZLE_SAVE_OK) {
            copyID = midend_get_game_id(copy);
            UICheck(!strcmp(copyID, uiSavedID), "native saved game identity round trip");
            sfree(copyID);
        }
        midend_free(copy); sfree(uiSavedID); uiSavedID = (char *)0;
#endif
        UIMemory("before second maximize");
        @call PuzzlePrimary::MSG_GEN_DISPLAY_SET_MAXIMIZED();
        uiStep = 7; UISchedule(); return;
    }
    if (uiStep == 7) {
        UIMemory("after second maximize before capture");
        UICapture("UIPIX.BIN");
        UIReport("STEP close named clean native document");
        @send currentDoc::MSG_GEN_DOCUMENT_CLOSE(0);
        uiStep = 8; uiRetries = 0; UISchedule(); return;
    }
    if (uiStep == 9) {
        UICheck(fe.me && currentFile && midend_tilesize(fe.me) > 0,
            "native New after Close created a fresh playable board");
        enabled = @call PuzzleView::MSG_GEN_GET_ENABLED();
        enabled &= @call Restart::MSG_GEN_GET_ENABLED();
        enabled &= @call GameID::MSG_GEN_GET_ENABLED();
        enabled &= @call RandomSeed::MSG_GEN_GET_ENABLED();
        enabled &= @call EditMenu::MSG_GEN_GET_ENABLED();
        enabled &= @call TypeMenu::MSG_GEN_GET_ENABLED();
        enabled &= @call GameButtons::MSG_GEN_GET_ENABLED();
        UICheck(enabled, "native New re-enabled document controls and view");
        enabled = @call Undo::MSG_GEN_GET_ENABLED();
        enabled |= @call Redo::MSG_GEN_GET_ENABLED();
        enabled |= @call UndoButton::MSG_GEN_GET_ENABLED();
        enabled |= @call RedoButton::MSG_GEN_GET_ENABLED();
        UICheck(!enabled && !midend_can_undo(fe.me) && !midend_can_redo(fe.me),
            "native New preserved dynamic Undo and Redo disabled states");
        UICapture("UINEW.BIN");
        UIReport(uiFailed ? "FAIL COMPLETE" : "PASS COMPLETE");
        FileClose(uiReportH, FALSE); uiReportH = 0;
        uiStep = 10;
    }
}
