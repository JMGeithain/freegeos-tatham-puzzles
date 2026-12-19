/* Native menu regression controller. This object runs on the UI thread. */
#include <file.h>
#include <geode.h>
#if MC_DIAGNOSTIC
#include <sysstats.h>
#endif
#include "menustate.h"

@class MenuCheckClass, GenClass;
@message void MSG_MCHECK_STEP();
@message void MSG_MCHECK_REPLY(word request);
@message void MSG_MCHECK_FILE_ACTIVATE();
@endc
@classdecl MenuCheckClass, neverSaved;
@start MenuCheckResource;
@object MenuCheckClass MenuCheck = { }
@end MenuCheckResource;

#if defined(__GEOS__) && defined(__WATCOM__)
#pragma code_seg("MCHECKUTILITYCODE")
#endif

static FileHandle mcReportH;
static word mcStep, mcRetries, mcFailures;
static word mcQueryWait;
static word mcQueryID;
static word mcPendingFile, mcPendingFileRetries;
static Boolean mcPreviousChecked;
static Boolean mcReady, mcUndo, mcRedo;
static Boolean mcDirty;
static Boolean mcNewPending, mcUntitled;
static Boolean mcQueryPending, mcGotQuery;
static Boolean mcMoveFallback;
#if MC_FLOAT_CHECK
static Boolean mcClockFixture;
static float mcElapsed;
static dword mcClockOrigin;
static void _pascal MCFloatChecks(void);
static void _pascal MCClockCheck(const char *stage);
#endif
static MenuEngineState mcEngine;
static MenuEngineState mcBefore, mcSaved;
static optr mcDocument;
static optr mcFileClose, mcFileNew, mcFileOpen, mcFileSave, mcFileSaveAs, mcFileRevert;
static word mcField, mcFields;
static word mcDocCount;
static word mcDocWaits;
static word mcExpectedPref;
static int mcPreset, mcFirstPreset, mcExpectedPreset, mcConfigIndex, mcConfigCount;
static word mcPresetSelection;
static Boolean mcPresetDifferent;
static dword mcPresetExpectedHash, mcPresetOriginalHash;
static Boolean mcPalette;
static word mcColours, mcCachedColours;
static Boolean mcHasConfig;
static dword mcIDHash, mcParamsHash, mcExpectedID, mcExpectedParams;
static dword mcBeforeID, mcBeforeParams, mcSavedIDHash, mcSavedParams;
static optr mcNodes[512];
static word mcCount;
static char mcLine[256];
#define MC_TEXT_CAPACITY 4097
static MemHandle mcTextH, mcSavedIDH;
static char *mcText, *mcSavedID;
static optr mcExitModal;
static char mcInvalidSeed[64];
static FileLongName mcName;
static GenControlChildInfo mcChildren[32];
static void _pascal MCDiscoverFile(void);
static Boolean _pascal MCSameHistory(MenuEngineState *a, MenuEngineState *b);
static void _pascal MCReportR(optr description);
static void _pascal MCCheckR(Boolean okay, optr description);
static Boolean _pascal MCWaitR(Boolean okay, optr description);
#if MC_DIAGNOSTIC
static void _pascal MCHeap(const char *phase);
static void _pascal MCLogWindows(const char *phase);
static void _pascal MCDiagInput(const char *phase, MenuEngineState *stateP);
static void _pascal MCDiagRevert(optr modal);
#endif

static void _pascal MCReport(const char *text)
{
    if (mcReportH) {
        FileWrite(mcReportH, text, strlen(text), FALSE);
        FileWrite(mcReportH, "\r\n", 2, FALSE);
        FileCommit(mcReportH, FALSE);
    }
}
static void _pascal MCCheck(Boolean okay, const char *description)
{
    sprintf(mcLine, "%s %s", okay ? "PASS" : "FAIL", description);
    MCReport(mcLine);
    if (!okay) mcFailures++;
}
static void _pascal MCSchedule(void)
{
    word timerID;
    TimerStart(TIMER_EVENT_ONE_SHOT, @MenuCheck, 6, MSG_MCHECK_STEP, 0, &timerID);
}
static Boolean _pascal MCIsClass(optr object, ClassStruct *classP)
{
    return @call object::MSG_META_IS_OBJECT_IN_CLASS(classP);
}
static void _pascal MCWalk(optr object, word depth)
{
    word i, count;
    optr child;
    if (!object || depth > 12 || mcCount >= 512) return;
    for (i = 0; i < mcCount; i++) if (mcNodes[i] == object) return;
    mcNodes[mcCount++] = object;
    if (!MCIsClass(object, (ClassStruct *)&GenClass)) return;
    count = @call object::MSG_GEN_COUNT_CHILDREN();
    if (count > 128) count = 128;
    for (i = 0; i < count; i++) {
        child = @call object::MSG_GEN_FIND_CHILD_AT_POSITION(i);
        MCWalk(child, depth + 1);
    }
}
static optr _pascal MCFindAction(optr root, Message action)
{
    word i;
    Message found;
    mcCount = 0; MCWalk(root, 0);
    for (i = 0; i < mcCount; i++) {
        if (!MCIsClass(mcNodes[i], (ClassStruct *)&GenTriggerClass)) continue;
        found = @call mcNodes[i]::MSG_GEN_TRIGGER_GET_ACTION_MSG();
        if (found == action) return mcNodes[i];
    }
    return (optr)0;
}
static Boolean _pascal MCVisible(optr object)
{
    WindowHandle window;
    VisAttrs attrs;
    attrs = @call object::MSG_VIS_GET_ATTRS();
    window = @call object::MSG_VIS_QUERY_WINDOW();
    return window != 0 && (attrs & VA_REALIZED);
}
static void _pascal MCActivate(optr trigger)
{
    Boolean enabled;
    word fileAction;
    word timerID;
    if (!trigger) { MCCheck(FALSE, "native trigger exists"); return; }
    if (trigger == @ConfigCancel) MCReport("TRACE UI ConfigCancel activation begin");
    fileAction = trigger == mcFileNew ? 1 : trigger == mcFileOpen ? 2 :
        trigger == mcFileClose ? 3 : trigger == mcFileSave ? 4 :
        trigger == mcFileSaveAs ? 5 : trigger == mcFileRevert ? 6 : 0;
    if (fileAction) {
        mcPendingFile = fileAction; mcPendingFileRetries = 0;
        @send, forceQueue FileMenu::MSG_GEN_INTERACTION_INITIATE();
        TimerStart(TIMER_EVENT_ONE_SHOT, @MenuCheck, 3,
            MSG_MCHECK_FILE_ACTIVATE, 0, &timerID);
        return;
    }
    enabled = @call trigger::MSG_GEN_CHECK_IF_FULLY_ENABLED();
    if (trigger == @ConfigCancel) MCReport("TRACE UI ConfigCancel enable query returned");
    if (!enabled) { MCCheck(FALSE, "requested native trigger is enabled"); return; }
    @send, forceQueue trigger::MSG_GEN_ACTIVATE();
    if (trigger == @ConfigCancel) MCReport("TRACE UI ConfigCancel action queued");
}
static void _pascal MCDismiss(optr dialog)
{
    @send, forceQueue dialog::MSG_GEN_INTERACTION_ACTIVATE_COMMAND(IC_DISMISS);
}
static void _pascal MCDumpFileMenu(void)
{
    word i;
    Message action;
    optr destination;
    mcCount = 0; MCWalk(@FileMenu, 0);
    sprintf(mcLine, "FILE_MENU generic_nodes=%u", mcCount); MCReport(mcLine);
    for (i = 0; i < mcCount; i++) {
        if (!MCIsClass(mcNodes[i], (ClassStruct *)&GenTriggerClass)) continue;
        action = @call mcNodes[i]::MSG_GEN_TRIGGER_GET_ACTION_MSG();
        destination = @call mcNodes[i]::MSG_GEN_TRIGGER_GET_DESTINATION();
        sprintf(mcLine, "FILE_TRIGGER object=%lu action=%u destination=%lu", mcNodes[i], action, destination);
        MCReport(mcLine);
    }
}
static Boolean _pascal MCQuery(void)
{
    if (!mcQueryPending) {
        mcQueryPending = TRUE; mcGotQuery = FALSE;
        mcQueryWait = 0;
        @send process::MSG_MCHECK_QUERY(++mcQueryID);
        return FALSE;
    }
    if (!mcGotQuery) {
        if (++mcQueryWait > 600) { MCCheck(FALSE, "asynchronous process reply before timeout"); mcStep = 99; }
        return FALSE;
    }
    mcQueryPending = FALSE;
    return TRUE;
}
static void _pascal MCNext(word step)
{
    mcStep = step; mcRetries = 0;
    mcDocWaits = 0;
    mcQueryPending = FALSE; mcGotQuery = FALSE; mcQueryID++;
    mcMoveFallback = FALSE;
    MCSchedule();
}
static Boolean _pascal MCWait(Boolean okay, const char *description)
{
    if (okay) { mcRetries = 0; return TRUE; }
    if (++mcRetries < 600) { MCSchedule(); return FALSE; }
    MCCheck(FALSE, description); mcStep = 99; MCSchedule(); return FALSE;
}
static void _pascal MCReportR(optr description)
{
    MemHandle handle;
    handle = OptrToHandle(description);
    MemLock(handle);
    MCReport((const char *)LMemDeref(description));
    MemUnlock(handle);
}
static void _pascal MCCheckR(Boolean okay, optr description)
{
    MemHandle handle;
    handle = OptrToHandle(description);
    MemLock(handle);
    MCCheck(okay, (const char *)LMemDeref(description));
    MemUnlock(handle);
}
static Boolean _pascal MCWaitR(Boolean okay, optr description)
{
    MemHandle handle;
    Boolean result;
    handle = OptrToHandle(description);
    MemLock(handle);
    result = MCWait(okay, (const char *)LMemDeref(description));
    MemUnlock(handle);
    return result;
}
static Boolean _pascal MCNativeHistoryFallback(void)
{
    optr trigger;
    if (mcMoveFallback || (mcDirty && !MCSameHistory(&mcEngine, &mcSaved)))
        return FALSE;
    mcMoveFallback = TRUE;
    trigger = mcUndo ? @Undo : mcRedo ? @Redo : (optr)0;
    if (!trigger) return FALSE;
    MCReport(mcUndo ? "INPUT_FALLBACK activating native Undo to edit saved history" :
        "INPUT_FALLBACK activating native Redo to edit saved history");
    MCActivate(trigger);
    MCSchedule();
    return TRUE;
}
static optr _pascal MCFeatureOtherAction(WordFlags feature, Message excluded)
{
    GenControlBuildInfo info;
    TempGenControlInstance instance;
    word count, i, j, bytes;
    optr object;
    Message action;

    memset(&info, 0, sizeof(info)); memset(&instance, 0, sizeof(instance));
    @call PuzzleDocuments::MSG_GEN_CONTROL_GET_INFO(&info);
    count = info.GCBI_childCount;
    if (count > 32) count = 32;
    memcpy(mcChildren, info.GCBI_childList, count * sizeof(mcChildren[0]));
    bytes = @call PuzzleDocuments::MSG_META_GET_VAR_DATA(
        TEMP_GEN_CONTROL_INSTANCE, sizeof(instance), &instance);
    sprintf(mcLine, "CONTROL_INFO children=%u template=%u temp_return=%u temp_size=%u child_block=%u",
        count, info.GCBI_dupBlock, bytes, sizeof(instance), instance.TGCI_childBlock);
    MCReport(mcLine);
    if (!instance.TGCI_childBlock) return (optr)0;
    for (i = 0; i < count; i++) {
        if (mcChildren[i].GCCI_featureMask != feature) continue;
        object = ConstructOptr(instance.TGCI_childBlock, mcChildren[i].GCCI_object);
        mcCount = 0; MCWalk(object, 0);
        for (j = 0; j < mcCount; j++) {
            if (!MCIsClass(mcNodes[j], (ClassStruct *)&GenTriggerClass)) continue;
            action = @call mcNodes[j]::MSG_GEN_TRIGGER_GET_ACTION_MSG();
            if (action != excluded) return mcNodes[j];
        }
    }
    return (optr)0;
}
static void _pascal MCDiscoverFile(void)
{
    ChunkHandle closeChunk;
    word result;
    mcFileNew = MCFindAction(@FileMenu, MSG_GEN_DOCUMENT_CONTROL_DISPLAY_DIALOG);
    mcFileOpen = MCFindAction(@FileMenu, MSG_GEN_DOCUMENT_CONTROL_INITIATE_OPEN_DOC);
    mcFileSave = MCFindAction(@FileMenu, MSG_GEN_DOCUMENT_CONTROL_INITIATE_SAVE_DOC);
    mcFileSaveAs = MCFindAction(@FileMenu, MSG_GEN_DOCUMENT_CONTROL_INITIATE_SAVE_AS_DOC);
    mcFileRevert = MCFindAction(@FileMenu, MSG_GEN_DOCUMENT_REVERT);
    mcFileClose = MCFeatureOtherAction(GDCF_OPEN_CLOSE,
        MSG_GEN_DOCUMENT_CONTROL_INITIATE_OPEN_DOC);
    if (!mcFileClose && mcFileOpen) {
        closeChunk = 0;
        result = @call mcFileOpen::MSG_META_GET_VAR_DATA(
            ATTR_GEN_FEATURE_LINK, sizeof(closeChunk), &closeChunk);
        sprintf(mcLine, "OPEN_FEATURE_LINK return=%u close_chunk=%u", result, closeChunk);
        MCReport(mcLine);
        if (closeChunk) mcFileClose = ConstructOptr((MemHandle)(mcFileOpen >> 16), closeChunk);
    }
    MCCheck(mcFileNew && mcFileOpen && mcFileSave && mcFileSaveAs && mcFileClose,
        "all native New/Open/Close/Save/Save As menu triggers discovered");
}
static optr _pascal MCFindClass(optr root, ClassStruct *classP)
{
    word i;
    mcCount = 0; MCWalk(root, 0);
    for (i = 0; i < mcCount; i++) if (MCIsClass(mcNodes[i], classP)) return mcNodes[i];
    return (optr)0;
}
static optr _pascal MCEditableText(optr root)
{
    word i;
    GenAttrs attrs;
    byte textAttrs;
    mcCount = 0; MCWalk(root, 0);
    for (i = 0; i < mcCount; i++) {
        if (!MCIsClass(mcNodes[i], (ClassStruct *)&GenTextClass)) continue;
        attrs = @call mcNodes[i]::MSG_GEN_GET_ATTRIBUTES();
        textAttrs = @call mcNodes[i]::MSG_GEN_TEXT_GET_ATTRS();
        if (!(attrs & GA_READ_ONLY) && (textAttrs & GTA_SINGLE_LINE_TEXT)) return mcNodes[i];
    }
    return (optr)0;
}
static Boolean _pascal MCSaveName(optr dialog, const char *name)
{
    optr selector, text;
    selector = MCFindClass(dialog, (ClassStruct *)&GenFileSelectorClass);
    if (selector) @call selector::MSG_GEN_PATH_SET("", SP_DOCUMENT);
    text = MCEditableText(dialog);
    if (!text) return FALSE;
    @call text::MSG_VIS_TEXT_REPLACE_ALL_PTR(name, 0);
    @call text::MSG_GEN_TEXT_SET_MODIFIED_STATE(TRUE);
    @send, forceQueue text::MSG_GEN_TEXT_SEND_STATUS_MSG(TRUE);
    return TRUE;
}
static Boolean _pascal MCOpenName(optr dialog, const char *name)
{
    optr selector;
    selector = MCFindClass(dialog, (ClassStruct *)&GenFileSelectorClass);
    if (!selector) return FALSE;
    @call selector::MSG_GEN_PATH_SET("", SP_DOCUMENT);
    @call selector::MSG_GEN_FILE_SELECTOR_SET_SELECTION((char *)name);
    mcText[0] = 0;
    @call selector::MSG_GEN_FILE_SELECTOR_GET_SELECTION(mcText);
    return !strcmp(mcText, name);
}
static Boolean _pascal MCSameHistory(MenuEngineState *a, MenuEngineState *b)
{
    return a->nstates == b->nstates && a->statepos == b->statepos &&
        a->historyHash == b->historyHash && a->activeHash == b->activeHash;
}
static void _pascal MCRememberBefore(void)
{
    mcBefore = mcEngine; mcBeforeID = mcIDHash; mcBeforeParams = mcParamsHash;
}
static void _pascal MCRememberSaved(void)
{
    mcSaved = mcEngine; mcSavedIDHash = mcIDHash; mcSavedParams = mcParamsHash;
}
static Boolean _pascal MCSameBefore(void)
{
    return MCSameHistory(&mcEngine, &mcBefore) &&
        mcIDHash == mcBeforeID && mcParamsHash == mcBeforeParams;
}
static Boolean _pascal MCSameSaved(void)
{
    return MCSameHistory(&mcEngine, &mcSaved) &&
        mcIDHash == mcSavedIDHash && mcParamsHash == mcSavedParams;
}
static dword _pascal MCStringHash(const char *text)
{
    dword hash;
    hash = 5381UL;
    if (text) while (*text) hash = hash * 33UL + (unsigned char)*text++;
    return hash;
}
@include "customcandidate.inc"
static Boolean _pascal MCInputChanged(dword before)
{
    MenuEngineState state;
    MenuMidendQuery(fe.me, &state);
#if MC_DIAGNOSTIC
    if (state.activeHash != before) MCDiagInput("changed", &state);
#endif
    return state.activeHash != before;
}
static Boolean _pascal MCGesture(int x, int y, int tx, int ty, dword before)
{
    Key(x, y, LEFT_BUTTON);
    if (x != tx || y != ty) Key(tx, ty, LEFT_DRAG);
    Key(tx, ty, LEFT_RELEASE);
    return MCInputChanged(before);
}
static void _pascal MCCheckExitAndCoverage(void)
{
    word i, count, bytes;
    Message action;
    InteractionCommand command;
    optr object;
    mcCount = 0; MCWalk(@FileMenu, 0); count = 0;
    for (i = 0; i < mcCount; i++) {
        object = mcNodes[i];
        if (!MCIsClass(object, (ClassStruct *)&GenTriggerClass)) continue;
        action = @call object::MSG_GEN_TRIGGER_GET_ACTION_MSG();
        command = IC_NULL;
        bytes = @call object::MSG_META_GET_VAR_DATA(
            ATTR_GEN_TRIGGER_INTERACTION_COMMAND, sizeof(command), &command);
        if (action == MSG_META_QUIT || (bytes == sizeof(command) && command == IC_EXIT)) count++;
        else if (object != mcFileNew && object != mcFileOpen && object != mcFileClose &&
            object != mcFileSave && object != mcFileSaveAs && object != mcFileRevert &&
            object != @Restart && object != @GameID && object != @RandomSeed && object != @About) {
            sprintf(mcLine, "FAIL uncovered File menu action=%u object=%lu", action, object);
            MCReport(mcLine); mcFailures++;
        }
    }
    sprintf(mcLine, "FILE_EXIT_COUNT %u", count); MCReport(mcLine);
    MCCheck(count == 1, "exactly one Exit item after specific-UI menu generation");
}
static void _pascal MCCheckLanguage(void)
{
    optr file, edit, help;
    char *fileText, *editText, *helpText;
    if (!strcmp(MC_LANG, "de")) {
        fileText = "Datei"; editText = "Bearbeiten"; helpText = "Hilfe";
    } else {
        fileText = "File"; editText = "Edit"; helpText = "Help";
    }
    file = @call PuzzlePrimary::MSG_GEN_FIND_OBJECT_WITH_TEXT_MONIKER_C(fileText, GFTMF_EXACT_MATCH);
    edit = @call PuzzlePrimary::MSG_GEN_FIND_OBJECT_WITH_TEXT_MONIKER_C(editText, GFTMF_EXACT_MATCH);
    help = @call PuzzlePrimary::MSG_GEN_FIND_OBJECT_WITH_TEXT_MONIKER_C(helpText, GFTMF_EXACT_MATCH);
    MCCheck(file == @FileMenu && edit == @EditMenu && help == @HelpMenu,
        "native menu captions match requested language");
}
static void _pascal MCCheckHelpLanguage(dword length)
{
    TextReference reference;
    dword start;
    memset(&reference, 0, sizeof(reference));
    reference.TR_type = TRT_POINTER;
    reference.TR_ref.TRU_pointer.TRP_pointer = mcText;
    start = length > 1024 ? length - 1024 : 0;
    mcText[0] = 0;
    @call HelpText::MSG_VIS_TEXT_GET_TEXT_RANGE(0, reference, length, start);
    MCCheck(!strcmp(MC_LANG, "de") ?
        (strstr(mcText, "PC/GEOS-Bedienung") != (char *)0 ||
         strstr(mcText, "PC/GEOS: Bedienung") != (char *)0) :
        strstr(mcText, "PC/GEOS controls") != (char *)0,
        "Help text matches requested language");
}
static void _pascal MCCheckHelpStart(void)
{
    optr parent;
    word depth;
    PointDWord origin;
    MCCheck((@call HelpText::MSG_VIS_TEXT_GET_SELECTION_START()) == 0,
        "Help opens with selection at the start of instructions");
    parent = @call HelpText::MSG_VIS_FIND_PARENT();
    for (depth = 0; parent && depth < 12; depth++) {
        if (MCIsClass(parent, (ClassStruct *)&GenViewClass)) {
            @call parent::MSG_GEN_VIEW_GET_ORIGIN(&origin);
            MCCheck(origin.PD_x == 0 && origin.PD_y == 0,
                "Help scroll view opens at the top of instructions");
            return;
        }
        parent = @call parent::MSG_VIS_FIND_PARENT();
    }
    MCReport("HELP_TOP selection=0 generated scroll view is not a visual ancestor");
}
static void _pascal MCProcessDetach(void)
{
    if (!mcReportH) return;
    MCCheck(mcStep == 180, "Exit reached native application detach after document close");
#if MC_FLOAT_CHECK
    if (thegame.is_timed)
        MCReport(mcFailures ? "FAIL FLOAT CLOCK SUPPLEMENT COMPLETE" : "PASS FLOAT CLOCK SUPPLEMENT COMPLETE");
    else
#endif
        MCReport(mcFailures ? "FAIL MENU CHECK COMPLETE" : "PASS MENU CHECK COMPLETE");
    FileClose(mcReportH, FALSE); mcReportH = 0;
}
static void _pascal MCLaunchNext(void)
{
    GeodeLoadError error;
    GeodeHandle next;
    if (!MC_NEXT[0] || mcFailures) return;
    next = UserLoadApplication(0, 0, 0, MC_NEXT, SP_APPLICATION, &error);
    MCCheck(next != 0xffff, "next native menu checker launched");
}

#if defined(__GEOS__) && defined(__WATCOM__)
#pragma code_seg("MCHECKMETHODCODE")
#endif
@method PuzzleProcessClass, MSG_MCHECK_QUERY
{
    char *text;
    game_params *params;
    word i;
    word attrs;
    optr child;
    word childAttrs, childFile;
    static const char *invalidParams[] = {"0", "0x0", "w0h0m0M0", "0x0c0", "1x0", "-1"};
    MCReport("TRACE process query begin");
    mcReady = engineReady && currentDoc && currentFile && fe.window && fe.me;
    mcDocument = currentDoc;
    mcDocCount = @call PuzzleDocumentGroup::MSG_GEN_COUNT_CHILDREN();
    if (mcDocCount != 1 && mcStep == 660) {
        for (i = 0; i < mcDocCount && i < 8; i++) {
            child = @call PuzzleDocumentGroup::MSG_GEN_FIND_CHILD_AT_POSITION(i);
            childAttrs = @call child::MSG_GEN_DOCUMENT_GET_ATTRS();
            childFile = @call child::MSG_GEN_DOCUMENT_GET_FILE_HANDLE();
            sprintf(mcLine, "DOC_CLEANUP count=%u child=%lu current=%lu attrs=%u file=%u",
                mcDocCount, child, mcDocument, childAttrs, childFile); MCReport(mcLine);
        }
    }
    mcUndo = mcReady && midend_can_undo(fe.me);
    mcRedo = mcReady && midend_can_redo(fe.me);
    attrs = mcDocument ? (@call mcDocument::MSG_GEN_DOCUMENT_GET_ATTRS()) : 0;
    mcDirty = (attrs & GDA_DIRTY) != 0;
    mcUntitled = (attrs & GDA_UNTITLED) != 0;
    mcNewPending = newRequested || newOpening || newClosingDoc || newTimerH || pendingID || pendingParams;
    MenuMidendQuery(fe.me, &mcEngine);
    mcColours = fe.draw.ncolours; mcCachedColours = fe.draw.cachedColours;
    mcPalette = mcReady && mcCachedColours ==
        (mcColours < PUZZLE_CACHED_COLOURS ? mcColours : PUZZLE_CACHED_COLOURS);
    mcPreset = mcReady ? midend_which_preset(fe.me) : -1;
    mcFirstPreset = presetCount ? presetIDs[0] : -1;
    mcConfigIndex = configIndex; mcConfigCount = configCount;
    mcHasConfig = config != (config_item *)0;
    mcName[0] = 0;
    if (mcDocument) @call mcDocument::MSG_GEN_DOCUMENT_GET_FILE_NAME(mcName);
    mcIDHash = mcParamsHash = 0;
    if (mcReady) {
#if MC_FLOAT_CHECK
        if (thegame.is_timed) {
            if (mcStep == 23 && !mcClockFixture) {
                MenuMidendSetElapsed(fe.me, 123.375F);
                mcClockOrigin = TimerGetCount();
                if (fe.lastTick && fe.lastTick < mcClockOrigin)
                    mcClockOrigin = fe.lastTick;
                mcClockFixture = TRUE;
                MCReport("CLOCK_FIXTURE synthetic elapsed=123.375 tests native serialization, not timer accuracy");
            }
            mcElapsed = MenuMidendElapsed(fe.me);
            deactivate_timer(&fe);
        }
#endif
        text = midend_get_game_id(fe.me); mcIDHash = MCStringHash(text); sfree(text);
        params = midend_get_params(fe.me);
        text = GAMECALL_encode_params(&thegame, params, true);
        mcParamsHash = MCStringHash(text);
        sfree(text); GAMECALL_free_params(&thegame, params);
        if (!mcInvalidSeed[0]) {
            params = GAMECALL_default_params(&thegame);
            text = GAMECALL_encode_params(&thegame, params, true);
            if (strlen(text) + sizeof("#invalid-seed-test") <= sizeof(mcInvalidSeed)) {
                strcpy(mcInvalidSeed, text);
                for (i = 0; mcInvalidSeed[i]; i++)
                    if (mcInvalidSeed[i] >= '0' && mcInvalidSeed[i] <= '9') mcInvalidSeed[i] = '0';
                GAMECALL_decode_params(&thegame, params, mcInvalidSeed);
                if (GAMECALL_validate_params(&thegame, params, true))
                    strcat(mcInvalidSeed, "#invalid-seed-test");
                else mcInvalidSeed[0] = 0;
            }
            sfree(text); GAMECALL_free_params(&thegame, params);
            for (i = 0; i < sizeof(invalidParams)/sizeof(invalidParams[0]); i++) {
                if (mcInvalidSeed[0]) break;
                params = GAMECALL_default_params(&thegame);
                GAMECALL_decode_params(&thegame, params, invalidParams[i]);
                if (GAMECALL_validate_params(&thegame, params, true)) {
                    sprintf(mcInvalidSeed, "%s#invalid-seed-test", invalidParams[i]);
                }
                GAMECALL_free_params(&thegame, params);
                if (mcInvalidSeed[0]) break;
            }
        }
    }
    MCReport("TRACE process query end");
    @send MenuCheck::MSG_MCHECK_REPLY(request);
}
@method MenuCheckClass, MSG_MCHECK_REPLY
{
    sprintf(mcLine, "TRACE query reply=%u expected=%u step=%u", request, mcQueryID, mcStep); MCReport(mcLine);
    if (request == mcQueryID) mcGotQuery = TRUE;
}
#if defined(__GEOS__) && defined(__WATCOM__)
#pragma code_seg("MCHECKFILECODE")
#endif
@method MenuCheckClass, MSG_MCHECK_FILE_ACTIVATE
{
    optr trigger;
    Boolean enabled;
    word timerID;
    if (!mcPendingFile) return;
    MCDiscoverFile();
    trigger = mcPendingFile == 1 ? mcFileNew : mcPendingFile == 2 ? mcFileOpen :
        mcPendingFile == 3 ? mcFileClose : mcPendingFile == 4 ? mcFileSave :
        mcPendingFile == 5 ? mcFileSaveAs : mcFileRevert;
    enabled = trigger && (@call trigger::MSG_GEN_CHECK_IF_FULLY_ENABLED());
    if (!enabled && ++mcPendingFileRetries < 20) {
        TimerStart(TIMER_EVENT_ONE_SHOT, @MenuCheck, 3,
            MSG_MCHECK_FILE_ACTIVATE, 0, &timerID);
        return;
    }
    MCCheck(enabled, "native File command is enabled after presenting its popup");
    mcPendingFile = 0;
    if (enabled) {
#if MC_DIAGNOSTIC
        MCHeap("file-before");
#endif
        @send, forceQueue trigger::MSG_GEN_ACTIVATE();
#if MC_DIAGNOSTIC
        MCHeap("file-queued");
#endif
    }
}
#if defined(__GEOS__) && defined(__WATCOM__)
#pragma code_seg("MCHECKMETHODCODE")
#endif
@method PuzzleProcessClass, MSG_MCHECK_INPUT
{
    int i, j, k, l, x, y, tx, ty, n, rows, tile;
    MenuEngineState before;
    if (!engineReady || !fe.me) return;
    MenuMidendQuery(fe.me, &before);
    if (!strcmp(MC_GAME, "bridges")) {
        for (i = 0; i < 4; i++) {
            Key(0, 0, CURSOR_SELECT);
            if (MCInputChanged(before.activeHash)) return;
        }
    }
    if (!strcmp(MC_GAME, "guess")) {
        for (i = 0; i < 16; i++) Key(0, 0, CURSOR_LEFT);
        for (i = '1'; i <= '9'; i++) Key(0, 0, i);
        Key(0, 0, CURSOR_SELECT);
        if (MCInputChanged(before.activeHash)) return;
    }
    for (i = 0; i < 4; i++) {
        Key(0, 0, CURSOR_UP + i); Key(0, 0, CURSOR_SELECT);
        if (MCInputChanged(before.activeHash)) return;
    }
    for (i = '1'; i <= '9'; i++) {
        Key(0, 0, i); if (MCInputChanged(before.activeHash)) return;
    }
    for (i = 1; i <= 3; i++) {
        for (j = 1; j <= 3; j++) {
            x = fe.draw.ox + fe.draw.width * i / 4;
            y = fe.draw.oy + fe.draw.height * j / 4;
            if (MCGesture(x, y, x, y, before.activeHash)) return;
            for (k = '1'; k <= '9'; k++) {
                Key(0, 0, k); if (MCInputChanged(before.activeHash)) return;
            }
            Key(x, y, RIGHT_BUTTON); Key(x, y, RIGHT_RELEASE);
            if (MCInputChanged(before.activeHash)) return;
        }
    }
    if (!strcmp(MC_GAME, "solo") || !strcmp(MC_GAME, "keen") ||
        !strcmp(MC_GAME, "towers") || !strcmp(MC_GAME, "unequal") ||
        !strcmp(MC_GAME, "undead")) {
        for (i = 0; i < 16; i++) { Key(0, 0, CURSOR_LEFT); Key(0, 0, CURSOR_UP); }
        for (i = 0; i < 12; i++) {
            for (j = 0; j < 12; j++) {
                for (k = '1'; k <= '9'; k++) {
                    Key(0, 0, k); if (MCInputChanged(before.activeHash)) return;
                }
                Key(0, 0, CURSOR_RIGHT);
            }
            for (j = 0; j < 16; j++) Key(0, 0, CURSOR_LEFT);
            Key(0, 0, CURSOR_DOWN);
        }
    }
    if (!strcmp(MC_GAME, "samegame")) {
        for (i = 0; i < 24; i++) {
            for (k = 0; k < 24; k++) Key(0, 0, CURSOR_LEFT);
            for (j = 0; j < 24; j++) {
                Key(0, 0, CURSOR_SELECT); Key(0, 0, CURSOR_SELECT);
                if (MCInputChanged(before.activeHash)) return;
                Key(0, 0, CURSOR_RIGHT);
            }
            Key(0, 0, CURSOR_DOWN);
        }
    }
    if (!strcmp(MC_GAME, "pegs")) {
        tile = midend_tilesize(fe.me);
        n = (fe.draw.width - 2*(tile/2)) / tile;
        rows = (fe.draw.height - 2*(tile/2)) / tile;
        for (i = 0; i < n; i++) for (j = 0; j < rows; j++) {
            x = fe.draw.ox + tile/2 + i*tile + tile/2;
            y = fe.draw.oy + tile/2 + j*tile + tile/2;
            for (k = 0; k < 4; k++) {
                tx = i + (k == 0 ? -2 : k == 1 ? 2 : 0);
                ty = j + (k == 2 ? -2 : k == 3 ? 2 : 0);
                if (tx < 0 || ty < 0 || tx >= n || ty >= rows) continue;
                tx = fe.draw.ox + tile/2 + tx*tile + tile/2;
                ty = fe.draw.oy + tile/2 + ty*tile + tile/2;
                if (MCGesture(x, y, tx, ty, before.activeHash)) return;
            }
        }
    }
    if (!strcmp(MC_GAME, "signpost") || !strcmp(MC_GAME, "map")) {
        tile = midend_tilesize(fe.me);
        n = !strcmp(MC_GAME, "map") ? 8 : (fe.draw.width - 2*(tile/2)) / tile;
        rows = !strcmp(MC_GAME, "map") ? 8 : (fe.draw.height - 2*(tile/2)) / tile;
        for (i = 0; i < n; i++) for (j = 0; j < rows; j++) {
            x = fe.draw.ox + fe.draw.width * (2*i+1) / (2*n);
            y = fe.draw.oy + fe.draw.height * (2*j+1) / (2*rows);
            for (k = 0; k < n; k++) for (l = 0; l < rows; l++) {
                if (i == k && j == l) continue;
                tx = fe.draw.ox + fe.draw.width * (2*k+1) / (2*n);
                ty = fe.draw.oy + fe.draw.height * (2*l+1) / (2*rows);
                if (MCGesture(x, y, tx, ty, before.activeHash)) return;
            }
        }
    }
#if MC_DIAGNOSTIC
    MenuMidendQuery(fe.me, &before);
    MCDiagInput("no-change", &before);
#endif
}
@method PuzzleProcessClass, MSG_MCHECK_PREPARE_CUSTOM
{
#if MC_FLOAT_CHECK
    int field;
    char *original;
    dword hash;
#endif
    MCPrepareCustomCandidate();
#if MC_FLOAT_CHECK
    field = !strcmp(MC_GAME, "rect") ? 2 :
        (!strcmp(MC_GAME, "net") || !strcmp(MC_GAME, "netslide")) ? 3 : -1;
    if (field >= 0 && config && field < configCount &&
        config[field].type == C_STRING) {
        original = config[field].u.string.sval;
        config[field].u.string.sval = dupstr("0.25");
        if (MCCandidateParamsHash(&hash)) {
            mcCandidateField = field; mcCandidateType = C_STRING;
            strcpy(mcCandidateText, "0.25"); mcCandidateHash = hash;
            MCReport("FLOAT_CUSTOM validated 0.25 for actual native text editing and save/load");
        }
        sfree(config[field].u.string.sval);
        config[field].u.string.sval = original;
    }
#endif
}
@method PuzzleProcessClass, MSG_MCHECK_PREPARE_PRESET
{
    game_params *params;
    char *encoded;
    word i;
    dword hash;
    MCReport("TRACE process prepare Preset begin");
    mcPresetExpectedHash = 0; mcPresetDifferent = FALSE;
    if (selection >= presetCount || !pzPresets) return;
    for (i = 0; i < presetCount; i++) {
        params = preset_menu_lookup_by_id(pzPresets, presetIDs[i]);
        if (!params) continue;
        encoded = GAMECALL_encode_params(&thegame, params, true);
        hash = MCStringHash(encoded); sfree(encoded);
        if (i == selection || hash != mcPresetOriginalHash) {
            mcPresetSelection = i; mcExpectedPreset = presetIDs[i];
            mcPresetExpectedHash = hash;
        }
        if (hash != mcPresetOriginalHash) {
            mcPresetDifferent = TRUE; break;
        }
    }
    MCReport("TRACE process prepare Preset end");
}
#if MC_DIAGNOSTIC
#if defined(__GEOS__) && defined(__WATCOM__)
#pragma code_seg("MCHECKDIAGCODE")
#endif
static int mcDiagSolveBefore;
#if MC_FLOAT_CHECK
static void _pascal MCFloatChecks(void)
{
    static const double values[] = {0.0, 1.0, 0.25, 0.000001, 0.999999,
        1.23456, 123.375, -0.25, 1000000.0};
    static const char *expected[] = {"0", "1", "0.25", "0.000001", "0.999999",
        "1.23456", "123.375", "-0.25", "1000000"};
    char text[80];
    double error, tolerance;
    int i, length;
    sprintf(text, "%g", 0.25);
    MCReport("NATIVE_ANSI_G_CONTROL value=0.25"); MCReport(text);
    for (i = 0; i < sizeof(values)/sizeof(values[0]); i++) {
        length = puzzles_format_number(text, sizeof(text), values[i]);
        sprintf(mcLine, "FLOAT_CASE index=%d expected=%s actual=%s length=%d",
            i, expected[i], text, length); MCReport(mcLine);
        MCCheck(length == strlen(expected[i]) && !strcmp(text, expected[i]),
            "native numeric formatter emitted canonical decimal text");
        error = fabs(puzzles_atof(text) - values[i]);
        tolerance = fabs(values[i]) * 0.000006 + 0.000000000001;
        MCCheck(error <= tolerance, "native formatted number parsed within six significant digits");
    }
    strcpy(text, "guard");
    length = puzzles_format_number(text, 1, 123.375);
    MCCheck(length == -1 && !text[0] && !memcmp(text + 1, "uard", 5),
        "native numeric formatter rejected insufficient capacity safely");
}
static void _pascal MCClockCheck(const char *stage)
{
    char text[80], upperText[80];
    dword elapsedTicks;
    double upper, tolerance;
    if (!thegame.is_timed || !mcClockFixture) return;
    puzzles_format_number(text, sizeof(text), mcElapsed);
    elapsedTicks = TimerGetCount() - mcClockOrigin;
    upper = 123.375 + (double)elapsedTicks / 60.0 + 2.0 / 60.0;
    tolerance = upper * 0.000006 + 0.000001;
    puzzles_format_number(upperText, sizeof(upperText), upper);
    sprintf(mcLine, "CLOCK_ROUNDTRIP stage=%s elapsed=%s synthetic=123.375 wall_ticks=%lu upper=%s",
        stage, text, elapsedTicks, upperText);
    MCReport(mcLine);
    MCCheck(mcElapsed >= 123.375 - tolerance && mcElapsed <= upper + tolerance,
        "native file operation retained the synthetic elapsed clock within timer advancement");
}
#endif
static void _pascal MCDiagSolveStart(void)
{
    char *id, *encoded;
    game_params *params;
    mcDiagSolveBefore = midend_status(fe.me);
    sprintf(mcLine, "SOLVE_START status=%d last_move=%d", mcDiagSolveBefore,
        MenuMidendLastMove(fe.me)); MCReport(mcLine);
    id = midend_get_game_id(fe.me);
    MCReport("SOLVE_ID"); MCReport(id); sfree(id);
    params = midend_get_params(fe.me);
    encoded = GAMECALL_encode_params(&thegame, params, true);
    MCReport("SOLVE_PARAMS"); MCReport(encoded); sfree(encoded);
    GAMECALL_free_params(&thegame, params);
}
void _pascal MenuInertiaGraph(int n, int nedges, long maxPacked)
{
    char line[128];
    sprintf(line, "INERTIA_GRAPH vertices=%d edges=%d max_packed=%ld int_max=32767",
        n, nedges, maxPacked); MCReport(line);
}
static void _pascal MCDiagSolveResult(const char *error)
{
    char line[256];
    sprintf(line, "SOLVE_STATUS before=%d after=%d error=%s",
        mcDiagSolveBefore, midend_status(fe.me), error ? error : "(none)");
    MCReport(line);
}
static void _pascal MCDiagInput(const char *phase, MenuEngineState *stateP)
{
    char line[256];
    sprintf(line, "INPUT phase=%s step=%u status=%d states=%u position=%u active=%lu",
        phase, mcStep, midend_status(fe.me), stateP->nstates,
        stateP->statepos, stateP->activeHash); MCReport(line);
}
static void _pascal MCDiagRevert(optr modal)
{
    char line[256];
    word type, attrs;
    type = modal ? (@call modal::MSG_GEN_INTERACTION_GET_TYPE()) : 0xffff;
    attrs = modal ? (@call modal::MSG_VIS_GET_ATTRS()) : 0;
    sprintf(line, "REVERT step=%u modal=%lu type=%u attrs=%u ready=%u dirty=%u states=%u position=%u filename=%s",
        mcStep, modal, type, attrs, mcReady, mcDirty,
        mcEngine.nstates, mcEngine.statepos, mcName); MCReport(line);
}
static void _pascal MCHeap(const char *phase)
{
    dword largest, heapSize, totalHandles, freeHandles, geodes, processes;
    largest = SysGetInfo(SGIT_LARGEST_FREE_BLOCK);
    heapSize = SysGetInfo(SGIT_HEAP_SIZE);
    totalHandles = SysGetInfo(SGIT_TOTAL_HANDLES);
    freeHandles = SysGetInfo(SGIT_NUMBER_OF_FREE_HANDLES);
    geodes = SysGetInfo(SGIT_TOTAL_GEODES);
    processes = SysGetInfo(SGIT_NUMBER_OF_PROCESSES);
    sprintf(mcLine, "HEAP phase=%s step=%u heap_paragraphs=%lu largest_paragraphs=%lu total_handles=%lu free_handles=%lu geodes=%lu processes=%lu",
        phase, mcStep, heapSize, largest, totalHandles, freeHandles, geodes, processes); MCReport(mcLine);
}
static void _pascal MCLogWindow(const char *phase, const char *name, optr object)
{
    VisAttrs attrs;
    WindowHandle window;
    optr input;
    dword parent;
    Rectangle bounds;
    attrs = @call object::MSG_VIS_GET_ATTRS();
    window = @call object::MSG_VIS_QUERY_WINDOW();
    input = (optr)0; parent = 0; memset(&bounds, 0, sizeof(bounds));
    if (window) {
        WinGetInfo(window, WIT_INPUT_OBJ, &input);
        WinGetInfo(window, WIT_PARENT_WIN, &parent);
        WinGetWinScreenBounds(window, &bounds);
    }
    sprintf(mcLine, "WINDOW phase=%s name=%s object=%lu attrs=%u win=%u input=%lu parent=%lu bounds=%d,%d,%d,%d",
        phase, name, object, attrs, window, input, parent,
        bounds.R_left, bounds.R_top, bounds.R_right, bounds.R_bottom); MCReport(mcLine);
}
static void _pascal MCLogWindows(const char *phase)
{
    optr modal, hasNew, hasOpen;
    MCHeap(phase);
    MCLogWindow(phase, "primary", @PuzzlePrimary);
    MCLogWindow(phase, "holder", @HiddenDialogs);
    MCLogWindow(phase, "help", @HelpDialog);
    MCLogWindow(phase, "about", @AboutDialog);
    modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
    hasNew = modal ? MCFindAction(modal, MSG_GEN_DOCUMENT_CONTROL_INITIATE_NEW_DOC) : (optr)0;
    hasOpen = modal ? MCFindAction(modal, MSG_GEN_DOCUMENT_CONTROL_INITIATE_OPEN_DOC) : (optr)0;
    sprintf(mcLine, "MODAL phase=%s object=%lu native_new=%lu native_open=%lu",
        phase, modal, hasNew, hasOpen); MCReport(mcLine);
    if (modal) MCLogWindow(phase, "modal", modal);
}
#endif
#if defined(__GEOS__) && defined(__WATCOM__)
#pragma code_seg("MCHECKBUFFERCODE")
#endif
/* A pending process operation must not compete with the large assertion
 * driver for conventional memory. Poll its reply from this small resource. */
static Boolean _pascal MCCompactQueryWait(void)
{
    Boolean queryStep;
    word timerID;
    queryStep = FALSE;
    /* Native error notices can block the process awaiting a response. */
    if (mcStep == 69 && (@call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN()))
        return FALSE;
    switch (mcStep) {
    case 1: case 21: case 22: case 23: case 26: case 27: case 28:
    case 29: case 31: case 33: case 37: case 40: case 41: case 44:
    case 49: case 50: case 512: case 52: case 530: case 54:
    case 57: case 58: case 590: case 591: case 601: case 63:
    case 65: case 6511: case 654: case 656: case 660: case 661:
    case 67: case 68: case 72: case 75: case 753: case 755:
    case 772: case 78: case 79: case 81: case 902:
        queryStep = TRUE; break;
    }
    if (!queryStep && !mcQueryPending) return FALSE;
    if (mcPendingFile) {
        TimerStart(TIMER_EVENT_ONE_SHOT, @MenuCheck, 6,
            MSG_MCHECK_STEP, 0, &timerID);
        return TRUE;
    }
    if (!mcQueryPending) {
        mcQueryPending = TRUE; mcGotQuery = FALSE; mcQueryWait = 0;
        @send process::MSG_MCHECK_QUERY(++mcQueryID);
    }
    if (mcGotQuery || ++mcQueryWait > 600) return FALSE;
    TimerStart(TIMER_EVENT_ONE_SHOT, @MenuCheck, 6,
        MSG_MCHECK_STEP, 0, &timerID);
    return TRUE;
}
static void _pascal MCFreeBuffers(void)
{
    MemHandle handleH;
    handleH = mcTextH; mcTextH = 0;
    if (handleH) MemFree(handleH);
    handleH = mcSavedIDH; mcSavedIDH = 0;
    if (handleH) MemFree(handleH);
    mcText = mcSavedID = (char *)0;
}
static word _pascal MCBufferMask(word step)
{
    switch (step) {
    case 2: case 4: case 6: case 380: case 501:
    case 51: case 512: case 65: case 658:
        return 1;
    case 45: case 520:
        return 2;
    }
    return 0;
}
#if defined(__GEOS__) && defined(__WATCOM__)
#pragma code_seg("MCHECKMETHODCODE")
#endif
@method PuzzleProcessClass, MSG_GEN_PROCESS_OPEN_APPLICATION
{
    word deleteFirst, deleteCopy, deleteType;
    @callsuper();
    FilePushDir(); FileSetStandardPath(SP_DOCUMENT);
    deleteFirst = FileDelete(MC_FILENAME); deleteCopy = FileDelete(MC_COPYNAME);
    deleteType = FileDelete(MC_TYPENAME);
    mcReportH = FileCreate(MC_REPORT, FCF_NATIVE | FILE_CREATE_TRUNCATE |
        FILE_ACCESS_W | FILE_DENY_NONE, 0);
    FilePopDir();
    MCReport("START native menu check " MC_GAME " " MC_LANG);
#if MC_FLOAT_CHECK
    MCFloatChecks();
#endif
    mcTextH = MemAlloc(MC_TEXT_CAPACITY, HF_SWAPABLE | HF_SHARABLE, HAF_ZERO_INIT);
    mcSavedIDH = MemAlloc(MC_TEXT_CAPACITY, HF_SWAPABLE | HF_SHARABLE, HAF_ZERO_INIT);
    MCCheck(mcTextH && mcSavedIDH, "movable test text buffers retain full capacity");
    if (!mcTextH || !mcSavedIDH) MCFreeBuffers();
    MCCheck((!deleteFirst || deleteFirst == ERROR_FILE_NOT_FOUND) &&
        (!deleteCopy || deleteCopy == ERROR_FILE_NOT_FOUND) &&
        (!deleteType || deleteType == ERROR_FILE_NOT_FOUND),
        "private test documents are absent or safely removed before the run");
    if (mcFailures) mcStep = 99;
    @send MenuCheck::MSG_MCHECK_STEP();
}
#if defined(__GEOS__) && defined(__WATCOM__)
#pragma code_seg("MENUCHECKCODE")
#endif
static void _pascal MCStepBody(void)
{
    optr trigger, modal;
    dword size;
    word i, exits;
    byte textAttrs;
    Message action;

    sprintf(mcLine, "TRACE UI step=%u query_pending=%u query_got=%u", mcStep, mcQueryPending, mcGotQuery);
    MCReport(mcLine);

    if (mcStep == 0) {
        if (!mcPreviousChecked && MC_PREVIOUS[0]) {
            if (GeodeFind(MC_PREVIOUS, 8, GA_PROCESS, 0)) {
                if (++mcRetries < 300) { MCSchedule(); return; }
                MCCheck(FALSE, "previous native Exit released application");
            } else MCCheck(TRUE, "previous native Exit released application");
            mcPreviousChecked = TRUE;
        }
        @call PuzzleDocuments::MSG_GEN_CONTROL_GENERATE_UI();
        MCDumpFileMenu();
        trigger = MCFindAction(@FileMenu, MSG_GEN_DOCUMENT_CONTROL_DISPLAY_DIALOG);
        MCCheck(trigger != 0, "File New native trigger discovered");
        MCActivate(trigger);
        mcStep = 10; MCSchedule(); return;
    }
    if (mcStep == 10) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (!modal) {
            if (++mcRetries < 60) { MCSchedule(); return; }
            MCCheck(FALSE, "File New/Open chooser became visible"); mcStep = 99;
        } else {
            MCCheck(MCVisible(modal), "File New/Open chooser became visible");
            trigger = MCFindAction(modal, MSG_GEN_DOCUMENT_CONTROL_INITIATE_NEW_DOC);
            MCCheck(trigger != 0, "native New chooser command discovered");
            if (trigger) MCActivate(trigger);
            else @send, forceQueue modal::MSG_GEN_ACTIVATE_INTERACTION_DEFAULT();
            mcRetries = 0; mcStep = 1;
        }
        MCSchedule(); return;
    }
    if (mcStep == 1) {
        if (!MCQuery()) { MCSchedule(); return; }
        if (!mcReady) {
            if (++mcRetries < 600) { MCSchedule(); return; }
            MCCheck(FALSE, "New document ready before timeout"); mcStep = 99;
        } else {
            MCCheck(TRUE, "File New created a playable native document");
            MCCheckLanguage();
#if MC_DIAGNOSTIC
            MCLogWindows("startup");
#endif
            mcRetries = 0; MCActivate(@GameID); mcStep = 2;
        }
        MCSchedule(); return;
    }
    if (mcStep == 2) {
        if (!MCWait(MCVisible(@IDDialog), "Game ID dialog became visible before inspection")) return;
        MCCheck(MCVisible(@IDDialog), "Game ID trigger opened visible dialog");
        mcText[0] = 0;
        @call IDValue::MSG_VIS_TEXT_GET_ALL_PTR(mcText);
        MCCheck(strchr(mcText, ':') != 0, "Game ID dialog contains encoded parameters and ID");
        MCActivate(@IDCancel); mcStep = 3; MCSchedule(); return;
    }
    if (mcStep == 3) {
        if (!MCWait(!MCVisible(@IDDialog), "Game ID Cancel completed before opening Seed")) return;
        MCCheck(!MCVisible(@IDDialog), "Game ID Cancel closed dialog");
        MCActivate(@RandomSeed); mcStep = 4; MCSchedule(); return;
    }
    if (mcStep == 4) {
        if (!MCWait(MCVisible(@IDDialog), "Random Seed dialog became visible before inspection")) return;
        MCCheck(MCVisible(@IDDialog), "Random Seed trigger opened visible dialog");
        mcText[0] = 0;
        @call IDValue::MSG_VIS_TEXT_GET_ALL_PTR(mcText);
#if MC_DIAGNOSTIC
        MCReport("SEED_DIALOG_TEXT"); MCReport(mcText);
#endif
        MCCheck(strchr(mcText, '#') != 0, "Random Seed dialog contains encoded parameters and seed");
        MCActivate(@IDCancel); mcStep = 5; MCSchedule(); return;
    }
    if (mcStep == 5) {
        MCActivate(@Instructions); mcStep = 6; MCSchedule(); return;
    }
    if (mcStep == 6) {
        if (!MCWait(MCVisible(@HelpDialog), "Help dialog became visible before inspection")) return;
#if MC_DIAGNOSTIC
        MCLogWindows("help-open");
#endif
        MCCheck(MCVisible(@HelpDialog), "Help trigger opened visible instructions");
        MCCheckHelpStart();
        size = @call HelpText::MSG_VIS_TEXT_GET_TEXT_SIZE();
        MCCheck(size > 100, "Help contains substantial game instructions");
        MCCheckHelpLanguage(size);
        textAttrs = @call HelpText::MSG_GEN_TEXT_GET_ATTRS();
        MCCheck(!(textAttrs & (GTA_SINGLE_LINE_TEXT | GTA_NO_WORD_WRAPPING)),
            "Help uses multiline wrapping text");
        size = @call HelpText::MSG_VIS_TEXT_GET_LINE_FROM_OFFSET(size);
        if (!MCWait(size > 4, "Help instruction lines finished layout")) return;
        MCCheck(size > 4, "Help has multiple laid-out instruction lines");
        MCDismiss(@HelpDialog); mcStep = 7; MCSchedule(); return;
    }
    if (mcStep == 7) {
        if (!MCWait(!MCVisible(@HelpDialog), "Help dismiss completed before About")) return;
#if MC_DIAGNOSTIC
        MCLogWindows("help-dismiss");
#endif
        MCCheck(!MCVisible(@HelpDialog), "Help dismiss button closed dialog");
        MCActivate(@About); mcStep = 8; MCSchedule(); return;
    }
    if (mcStep == 8) {
        if (!MCWait(MCVisible(@AboutDialog), "About dialog became visible before inspection")) return;
        MCCheck(MCVisible(@AboutDialog), "About trigger opened visible dialog");
        size = @call AboutText::MSG_VIS_TEXT_GET_TEXT_SIZE();
        MCCheck(size > 50, "About contains version and licence information");
        MCDismiss(@AboutDialog);
        mcStep = 9; MCSchedule(); return;
    }
    if (mcStep == 9) {
#if MC_DIAGNOSTIC
        MCLogWindows("about-dismiss");
#endif
        @send, forceQueue FileMenu::MSG_GEN_INTERACTION_INITIATE();
        MCNext(11); return;
    }
    if (mcStep == 11) {
        MCCheck(MCVisible(@FileMenu), "native File popup has been presented");
        MCDiscoverFile(); MCCheckExitAndCoverage();
        MCDismiss(@FileMenu);
        mcStep = MC_PROBE ? 99 : 20;
#if MC_DIAGNOSTIC
        if (MC_PROBE && !strcmp(MC_GAME, "inertia")) {
            if (MC_REPLAY_ID[0]) {
                MCActivate(@GameID); mcStep = 901;
            } else mcStep = 66;
        }
#endif
        MCSchedule(); return;
    }
    if (mcStep == 901) {
        if (!MCWait(MCVisible(@IDDialog), "exact solver fixture Game ID dialog appeared")) return;
        @call IDValue::MSG_VIS_TEXT_REPLACE_ALL_PTR(MC_REPLAY_ID, 0);
        @call IDValue::MSG_GEN_TEXT_SET_MODIFIED_STATE(TRUE);
        @send, forceQueue IDValue::MSG_GEN_TEXT_SEND_STATUS_MSG(TRUE);
        MCActivate(@IDApply); MCNext(902); return;
    }
    if (mcStep == 902) {
        if (!MCQuery()) { MCSchedule(); return; }
        if (!MCWait(mcReady && !MCVisible(@IDDialog), "exact solver fixture Game ID Play completed")) return;
        MCCheck(mcIDHash == MCStringHash(MC_REPLAY_ID),
            "native Game ID Play loaded the exact failing solver fixture");
        MCNext(66); return;
    }
    if (mcStep == 20) {
        @send process::MSG_MCHECK_INPUT(0);
        MCNext(21); return;
    }
    if (mcStep == 21) {
        if (!MCQuery()) { MCSchedule(); return; }
        if (!MCWait(mcReady, "document ready for Undo")) return;
        sprintf(mcLine, "PALETTE colours=%u cached=%u uncached=%u",
            mcColours, mcCachedColours, mcColours - mcCachedColours); MCReport(mcLine);
        MCCheck(mcPalette, "drawing palette cache matches its bounded capacity");
        MCCheck(mcUndo && mcEngine.statepos > 1, "real input produced an undoable move");
        MCRememberBefore();
        MCActivate(@Undo); MCNext(22); return;
    }
    if (mcStep == 22) {
        if (!MCQuery()) { MCSchedule(); return; }
        MCCheck(mcRedo && mcEngine.statepos + 1 == mcBefore.statepos &&
            mcEngine.historyHash == mcBefore.historyHash &&
            mcEngine.activeHash != mcBefore.activeHash,
            "Edit Undo moved back one saved history state");
        MCActivate(@Redo); MCNext(23); return;
    }
    if (mcStep == 23) {
        if (!MCQuery()) { MCSchedule(); return; }
        MCCheck(MCSameBefore(), "Edit Redo restored exact puzzle and move history");
        MCActivate(mcFileSaveAs); MCNext(24); return;
    }
    if (mcStep == 24) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (!MCWait(modal && MCVisible(modal), "native Save As dialog appeared")) return;
        MCCheck(MCSaveName(modal, MC_FILENAME), "native Save As editable filename and Documents path");
        MCNext(25); return;
    }
    if (mcStep == 25) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        MCCheck(modal != 0, "Save As dialog remains available for Save button");
        if (modal) @send, forceQueue modal::MSG_GEN_ACTIVATE_INTERACTION_DEFAULT();
        MCNext(26); return;
    }
    if (mcStep == 26) {
        if (!MCQuery()) { MCSchedule(); return; }
        if (!MCWait(mcReady && !mcDirty && !strcmp(mcName, MC_FILENAME),
            "native Save As completed with named clean document")) return;
        MCCheck(MCSameBefore(), "Save As preserved exact puzzle and board move history");
#if MC_FLOAT_CHECK
        MCClockCheck("Save As");
#endif
        MCCheck(strchr(mcName, '.') == 0, "GEOS saved filename has no visible extension");
        MCRememberSaved();
        @send process::MSG_MCHECK_INPUT(1); MCNext(27); return;
    }
    if (mcStep == 27) {
        if (!MCQuery()) { MCSchedule(); return; }
        if (MCNativeHistoryFallback()) return;
        MCCheck(mcDirty && !MCSameHistory(&mcEngine, &mcSaved), "second user move dirtied saved document");
        MCRememberBefore();
        MCActivate(mcFileSave); MCNext(28); return;
    }
    if (mcStep == 28) {
        if (!MCQuery()) { MCSchedule(); return; }
        if (!MCWait(mcReady && !mcDirty, "native Save completed")) return;
#if MC_DIAGNOSTIC
        MCHeap("saved");
#endif
        MCCheck(MCSameBefore(), "File Save retained current puzzle, moves and history position");
#if MC_FLOAT_CHECK
        MCClockCheck("Save");
#endif
        MCRememberSaved();
        @send process::MSG_MCHECK_INPUT(1); MCNext(29); return;
    }
    if (mcStep == 29) {
        if (!MCQuery()) { MCSchedule(); return; }
        if (MCNativeHistoryFallback()) return;
        MCCheck(mcDirty && !MCSameHistory(&mcEngine, &mcSaved), "third user move differs from committed save");
        MCRememberBefore();
        if (mcFileRevert) { MCActivate(mcFileRevert); MCNext(30); }
        else { MCReport("N/A Revert is not generated"); MCNext(34); }
        return;
    }
    if (mcStep == 30) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
#if MC_DIAGNOSTIC
        MCDiagRevert(modal);
#endif
        if (!MCWait(modal && MCVisible(modal) &&
            (@call modal::MSG_GEN_INTERACTION_GET_TYPE()) == GIT_AFFIRMATION,
            "native Revert confirmation appeared")) return;
        @send, forceQueue modal::MSG_GEN_INTERACTION_ACTIVATE_COMMAND(IC_NO);
        MCNext(31); return;
    }
    if (mcStep == 31) {
        if (!MCQuery()) { MCSchedule(); return; }
        MCCheck(mcDirty && MCSameBefore(), "Revert No preserved exact unsaved puzzle and moves");
        MCActivate(mcFileRevert); MCNext(32); return;
    }
    if (mcStep == 32) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
#if MC_DIAGNOSTIC
        MCDiagRevert(modal);
#endif
        if (!MCWait(modal && MCVisible(modal) &&
            (@call modal::MSG_GEN_INTERACTION_GET_TYPE()) == GIT_AFFIRMATION,
            "second Revert confirmation appeared")) return;
        @send, forceQueue modal::MSG_GEN_INTERACTION_ACTIVATE_COMMAND(IC_YES);
        MCNext(33); return;
    }
    if (mcStep == 33) {
        if (!MCQuery()) { MCSchedule(); return; }
        if (!MCWait(mcReady && !mcDirty, "Revert restored saved document")) return;
#if MC_DIAGNOSTIC
        MCHeap("reverted");
#endif
        MCCheck(MCSameSaved(), "Revert Yes restored exact committed puzzle, board and history");
#if MC_FLOAT_CHECK
        MCClockCheck("Revert");
#endif
        MCNext(34); return;
    }
    if (mcStep == 34) {
        MCActivate(mcFileSaveAs); MCNext(35); return;
    }
    if (mcStep == 35) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (!MCWait(modal && MCVisible(modal), "second native Save As dialog appeared")) return;
        MCCheck(MCSaveName(modal, MC_COPYNAME), "Save As accepts a second GEOS filename");
        MCNext(36); return;
    }
    if (mcStep == 36) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (modal) @send, forceQueue modal::MSG_GEN_ACTIVATE_INTERACTION_DEFAULT();
        MCNext(37); return;
    }
    if (mcStep == 37) {
        if (!MCQuery()) { MCSchedule(); return; }
        if (!MCWait(mcReady && !mcDirty && !strcmp(mcName, MC_COPYNAME), "Save As changed native document name")) return;
        MCCheck(MCSameSaved(), "Save As copy retained committed puzzle and board state");
#if MC_FLOAT_CHECK
        MCClockCheck("Save As copy");
#endif
        MCActivate(mcFileNew); MCNext(38); return;
    }
    if (mcStep == 38) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (!MCWait(modal && MCVisible(modal), "combined New/Open chooser appeared")) return;
        trigger = MCFindAction(modal, MSG_GEN_DOCUMENT_CONTROL_INITIATE_OPEN_DOC);
        MCCheck(trigger != 0, "combined New/Open chooser exposes native Open command");
        MCActivate(trigger); MCNext(380); return;
    }
    if (mcStep == 380) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (!MCWait(modal && MCVisible(modal) &&
            MCFindClass(modal, (ClassStruct *)&GenFileSelectorClass), "native File Open dialog appeared")) return;
        MCCheck(MCOpenName(modal, MC_FILENAME), "Open selected saved GEOS long filename from Documents");
        MCNext(39); return;
    }
    if (mcStep == 39) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (modal) @send, forceQueue modal::MSG_GEN_ACTIVATE_INTERACTION_DEFAULT();
        MCNext(40); return;
    }
    if (mcStep == 40) {
        if (!MCQuery()) { MCSchedule(); return; }
        if (!MCWait(mcReady && !mcDirty && !strcmp(mcName, MC_FILENAME), "native Open completed")) return;
        MCCheck(MCSameSaved(), "Open restored exact puzzle, move list and history position");
#if MC_FLOAT_CHECK
        MCClockCheck("Open");
#endif
        MCActivate(mcFileClose); MCNext(41); return;
    }
    if (mcStep == 41) {
        if (!MCQuery()) { MCSchedule(); return; }
        if (!MCWait(!mcReady && !mcDocument, "native File Close released document")) return;
#if MC_DIAGNOSTIC
        MCHeap("closed");
#endif
        if (!MCWait(!(@call Restart::MSG_GEN_CHECK_IF_FULLY_ENABLED()) &&
            !(@call GameID::MSG_GEN_CHECK_IF_FULLY_ENABLED()) &&
            !(@call EditMenu::MSG_GEN_CHECK_IF_FULLY_ENABLED()),
            "native Close gameplay controls finished disabling")) return;
        MCCheck(!(@call Restart::MSG_GEN_CHECK_IF_FULLY_ENABLED()) &&
            !(@call GameID::MSG_GEN_CHECK_IF_FULLY_ENABLED()) &&
            !(@call EditMenu::MSG_GEN_CHECK_IF_FULLY_ENABLED()),
            "Close disabled gameplay menu actions");
        MCCheck(@call NewButton::MSG_GEN_CHECK_IF_FULLY_ENABLED(), "Close leaves New usable");
        @send, forceQueue PuzzleApp::MSG_GEN_APPLICATION_BRING_UP_HELP();
        MCNext(42); return;
    }
    if (mcStep == 42) {
        MCCheck(MCVisible(@HelpDialog), "application F1 help works without a game document");
        MCDismiss(@HelpDialog); MCNext(43); return;
    }
    if (mcStep == 43) {
#if MC_FLOAT_CHECK
        if (thegame.is_timed) {
            if (!MCWait(!MCVisible(@HelpDialog), "clock supplement Help dismissal completed before Exit")) return;
            MCReport("FLOAT_CLOCK_SCOPE native file and clock supplement; normal full menus qualified separately");
            mcStep = 180;
            MCFreeBuffers();
            MCActivate(@Exit); return;
        }
#endif
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        trigger = modal ? MCFindAction(modal, MSG_GEN_DOCUMENT_CONTROL_INITIATE_NEW_DOC) : (optr)0;
        MCActivate(trigger ? trigger : @NewButton); MCNext(44); return;
    }
    if (mcStep == 44) {
        if (!MCQuery()) { MCSchedule(); return; }
        if (!MCWait(mcReady, "New after Close created a playable document")) return;
        MCCheck(mcEngine.nstates == 1 && mcEngine.statepos == 1, "New reset board history");
        MCRememberBefore();
        MCActivate(@GameID); MCNext(45); return;
    }
    if (mcStep == 45) {
        if (!MCWait(MCVisible(@IDDialog), "Game ID dialog became visible after New")) return;
        MCCheck(MCVisible(@IDDialog), "Game ID dialog opens after native New");
        @call IDValue::MSG_VIS_TEXT_GET_ALL_PTR(mcSavedID);
        mcExpectedID = MCStringHash(mcSavedID);
        @send, forceQueue IDDialog::MSG_META_BRING_UP_HELP();
        MCNext(46); return;
    }
    if (mcStep == 46) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (!MCWait(MCVisible(@HelpDialog) && modal == @HelpDialog,
            "nested Help became active above Game ID")) return;
        MCCheck(MCVisible(@HelpDialog) && modal == @HelpDialog,
            "dialog question-mark help is modal and interactive above Game ID");
        MCDismiss(@HelpDialog); MCNext(47); return;
    }
    if (mcStep == 47) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (!MCWait(modal == @IDDialog && MCVisible(@IDDialog), "nested Help dismissal restored Game ID")) return;
        MCCheck(modal == @IDDialog && MCVisible(@IDDialog), "closing nested Help restores Game ID dialog");
        @call IDValue::MSG_VIS_TEXT_REPLACE_ALL_PTR("!invalid!", 0);
        MCActivate(@IDApply); MCNext(48); return;
    }
    if (mcStep == 48) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (!MCWait(modal && modal != @IDDialog && MCVisible(modal), "invalid Game ID error notification appeared")) return;
        @send, forceQueue modal::MSG_GEN_INTERACTION_ACTIVATE_COMMAND(IC_DISMISS);
        MCNext(49); return;
    }
    if (mcStep == 49) {
        if (!MCQuery()) { MCSchedule(); return; }
        MCCheck(MCSameBefore(), "invalid Game ID preserved original puzzle and board");
        MCActivate(@IDCancel); MCNext(490); return;
    }
    if (mcStep == 490) {
        if (!MCWait(!MCVisible(@IDDialog), "invalid Game ID Cancel completed before Seed")) return;
        MCCheck(!MCVisible(@IDDialog), "Game ID Cancel after invalid entry closed dialog");
        MCActivate(@RandomSeed); MCNext(51); return;
    }
    if (mcStep == 50) {
        if (!MCQuery()) { MCSchedule(); return; }
        if (!MCWait(mcReady && !MCVisible(@IDDialog), "valid Game ID Play created a new document")) return;
        MCCheck(mcIDHash == mcExpectedID, "Game ID Play reproduced exact puzzle identity");
        if (@call RandomSeed::MSG_GEN_CHECK_IF_FULLY_ENABLED()) {
            MCActivate(@RandomSeed); MCNext(501);
        } else {
            MCReport("PASS unavailable Random Seed is disabled after descriptive Game ID");
            MCActivate(@ChooseType); MCNext(53);
        }
        return;
    }
    if (mcStep == 501) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (MCVisible(@IDDialog)) {
            @call IDValue::MSG_VIS_TEXT_GET_ALL_PTR(mcText);
            MCCheck(mcText[0] != 0, "unavailable Random Seed is explained instead of an empty Play dialog");
            MCActivate(@IDCancel);
        } else if (modal && MCVisible(modal)) {
            MCReport("PASS unavailable Random Seed displays a native explanation");
            @send, forceQueue modal::MSG_GEN_INTERACTION_ACTIVATE_COMMAND(IC_DISMISS);
        } else {
            if (!MCWait(FALSE, "unavailable Random Seed explanation appeared")) return;
        }
        MCNext(502); return;
    }
    if (mcStep == 502) {
        MCActivate(@ChooseType); MCNext(53); return;
    }
    if (mcStep == 51) {
        if (!MCWait(MCVisible(@IDDialog), "Random Seed Play dialog became visible")) return;
        MCCheck(MCVisible(@IDDialog), "Random Seed dialog opens for Play");
        MCCheck(mcInvalidSeed[0] != 0, "Random Seed invalid-parameter fixture is backend rejected");
        @call IDValue::MSG_VIS_TEXT_GET_ALL_PTR(mcText);
        MCRememberBefore();
        @call IDValue::MSG_VIS_TEXT_REPLACE_ALL_PTR(mcInvalidSeed, 0);
        MCActivate(@IDApply); MCNext(511); return;
    }
    if (mcStep == 511) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (!MCWait(modal && modal != @IDDialog && MCVisible(modal),
            "invalid Random Seed error notification appeared")) return;
        @send, forceQueue modal::MSG_GEN_INTERACTION_ACTIVATE_COMMAND(IC_DISMISS);
        MCNext(512); return;
    }
    if (mcStep == 512) {
        if (!MCQuery()) { MCSchedule(); return; }
        MCCheck(MCSameBefore() && MCVisible(@IDDialog),
            "invalid Random Seed preserved puzzle and left its dialog usable");
        @call IDValue::MSG_VIS_TEXT_REPLACE_ALL_PTR(mcText, 0);
        mcExpectedID = mcIDHash;
        MCActivate(@IDApply); MCNext(52); return;
    }
    if (mcStep == 52) {
        if (!MCQuery()) { MCSchedule(); return; }
        if (!MCWait(mcReady && !MCVisible(@IDDialog), "valid Random Seed Play created a document")) return;
        MCCheck(mcIDHash == mcExpectedID, "Random Seed Play reproduced exact puzzle identity");
        MCActivate(@GameID); MCNext(520); return;
    }
    if (mcStep == 520) {
        if (!MCWait(MCVisible(@IDDialog), "Game ID Play dialog became visible")) return;
        MCCheck(MCVisible(@IDDialog), "Game ID reopened for valid Play");
        @call IDValue::MSG_VIS_TEXT_REPLACE_ALL_PTR(mcSavedID, 0);
        mcExpectedID = MCStringHash(mcSavedID);
        MCActivate(@IDApply); MCNext(50); return;
    }
    if (mcStep == 53) {
        if (!MCWait(MCVisible(@TypeDialog), "Presets dialog became visible")) return;
        MCCheck(MCVisible(@TypeDialog), "Presets menu opened native puzzle-type dialog");
        i = @call TypeList::MSG_GEN_DYNAMIC_LIST_GET_NUM_ITEMS();
        MCCheck(i > 0, "Presets contains selectable game types");
        if (!MCQuery()) { MCSchedule(); return; }
        mcPresetOriginalHash = mcParamsHash;
        mcPresetSelection = @call TypeList::MSG_GEN_ITEM_GROUP_GET_SELECTION();
        mcPresetSelection = i > 1 && mcPresetSelection == 0 ? 1 : 0;
        @send process::MSG_MCHECK_PREPARE_PRESET(mcPresetSelection);
        MCNext(530); return;
    }
    if (mcStep == 530) {
        if (!MCQuery()) { MCSchedule(); return; }
        MCCheck(mcPresetExpectedHash != 0,
            "Presets selected validated backend parameters");
        @call TypeList::MSG_GEN_ITEM_GROUP_SET_SINGLE_SELECTION(mcPresetSelection, FALSE);
        @call TypeList::MSG_GEN_ITEM_GROUP_SET_MODIFIED_STATE(TRUE);
        @send, forceQueue TypeList::MSG_GEN_ITEM_GROUP_SEND_STATUS_MSG(TRUE);
        @send, forceQueue TypeDialog::MSG_GEN_INTERACTION_ACTIVATE_COMMAND(IC_APPLY);
        MCNext(54); return;
    }
    if (mcStep == 54) {
        if (!MCQuery()) { MCSchedule(); return; }
        if (!MCWait(mcReady && !MCVisible(@TypeDialog), "Presets Apply created selected puzzle")) return;
        sprintf(mcLine, "PRESET expected_id=%d observed_lazy_id=%d expected_hash=%lu actual_hash=%lu",
            mcExpectedPreset, mcPreset, mcPresetExpectedHash, mcParamsHash); MCReport(mcLine);
        MCCheck(mcParamsHash == mcPresetExpectedHash &&
            (!mcPresetDifferent || mcParamsHash != mcPresetOriginalHash),
            "Presets Apply used the selected backend parameters");
        mcExpectedParams = mcParamsHash;
        if (thegame.can_configure) { MCActivate(@Custom); MCNext(55); }
        else {
            MCCheck(!(@call Custom::MSG_GEN_CHECK_IF_FULLY_ENABLED()), "unsupported Custom menu is disabled");
            MCNext(61);
        }
        return;
    }
    if (mcStep == 55) {
        if (!MCWait(MCVisible(@ConfigDialog), "Custom dialog became visible")) return;
        MCCheck(MCVisible(@ConfigDialog), "Custom opened native configuration dialog");
        if (!MCQuery()) { MCSchedule(); return; }
        MCCheck(mcHasConfig && mcConfigCount > 0, "Custom has editable configuration fields");
        mcFields = mcConfigCount; mcField = 0;
        sprintf(mcLine, "CONFIG_FIELDS expected=%u", mcFields); MCReport(mcLine);
        MCNext(56); return;
    }
    if (mcStep == 56) {
        if (mcField >= mcFields) { MCActivate(@ConfigCancel); MCNext(58); return; }
        @call ConfigList::MSG_GEN_ITEM_GROUP_SET_SINGLE_SELECTION(mcField, FALSE);
        @send, forceQueue ConfigList::MSG_GEN_ITEM_GROUP_SEND_STATUS_MSG(TRUE);
        MCNext(57); return;
    }
    if (mcStep == 57) {
        if (!MCQuery()) { MCSchedule(); return; }
        MCCheck(mcConfigIndex == mcField, "Custom field selection navigated immediately");
        sprintf(mcLine, "CONFIG_FIELD visited=%u", mcField); MCReport(mcLine);
        mcField++; MCNext(56); return;
    }
    if (mcStep == 58) {
        if (!MCQuery()) { MCSchedule(); return; }
        MCCheck(!MCVisible(@ConfigDialog) && !mcHasConfig && mcParamsHash == mcExpectedParams,
            "Custom Cancel closed dialog and preserved parameters");
        MCActivate(@Custom); MCNext(59); return;
    }
    if (mcStep == 59) {
        if (!MCWait(MCVisible(@ConfigDialog), "Custom Apply dialog became visible")) return;
        MCCheck(MCVisible(@ConfigDialog), "Custom reopened for Apply");
        @send, forceQueue ConfigDialog::MSG_META_BRING_UP_HELP();
        MCNext(60); return;
    }
    if (mcStep == 60) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (!MCWait(MCVisible(@HelpDialog) && modal == @HelpDialog,
            "Custom nested Help became active")) return;
        MCCheck(MCVisible(@HelpDialog) && modal == @HelpDialog, "Custom dialog question-mark help is interactive");
        MCDismiss(@HelpDialog); MCNext(600); return;
    }
    if (mcStep == 600) {
        @send process::MSG_MCHECK_PREPARE_CUSTOM(); MCNext(590); return;
    }
    if (mcStep == 590) {
        if (!MCQuery()) { MCSchedule(); return; }
        MCCheck(mcCandidateField >= 0, "Custom has a validated different field value for editing");
        if (mcCandidateField < 0) { MCActivate(@ConfigCancel); MCNext(61); return; }
        @call ConfigList::MSG_GEN_ITEM_GROUP_SET_SINGLE_SELECTION(mcCandidateField, FALSE);
        @send, forceQueue ConfigList::MSG_GEN_ITEM_GROUP_SEND_STATUS_MSG(TRUE);
        MCNext(591); return;
    }
    if (mcStep == 591) {
        if (!MCQuery()) { MCSchedule(); return; }
        MCCheck(mcConfigIndex == mcCandidateField, "Custom selected candidate field for real editing");
        if (mcCandidateType == C_STRING) {
            @call ConfigValue::MSG_VIS_TEXT_REPLACE_ALL_PTR(mcCandidateText, 0);
            @call ConfigValue::MSG_GEN_TEXT_SET_MODIFIED_STATE(TRUE);
        } else {
            @call ConfigChoices::MSG_GEN_ITEM_GROUP_SET_SINGLE_SELECTION(mcCandidateChoice, FALSE);
            @call ConfigChoices::MSG_GEN_ITEM_GROUP_SET_MODIFIED_STATE(TRUE);
        }
        mcExpectedParams = mcCandidateHash;
        MCActivate(@ConfigApply); MCNext(601); return;
    }
    if (mcStep == 601) {
        if (!MCQuery()) { MCSchedule(); return; }
        if (!MCWait(mcReady && !MCVisible(@ConfigDialog), "Custom Apply created configured puzzle")) return;
        MCCheck(mcParamsHash == mcExpectedParams && !mcHasConfig,
            "Custom Apply changed to validated edited parameters and released configuration");
        MCNext(61); return;
    }
    if (mcStep == 61) {
        MCActivate(@Preferences); MCNext(62); return;
    }
    if (mcStep == 62) {
        if (MCVisible(@ConfigDialog)) {
            MCCheck(TRUE, "Preferences opened native configuration dialog");
            MCActivate(@ConfigCancel); MCNext(63); return;
        }
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (!MCWait(modal && MCVisible(modal), "Preferences dialog or unavailable-options notice appeared")) return;
        MCCheck(FALSE, "all current games expose common keyboard preferences");
        @send, forceQueue modal::MSG_GEN_INTERACTION_ACTIVATE_COMMAND(IC_DISMISS);
        MCNext(66); return;
    }
    if (mcStep == 63) {
        if (!MCQuery()) { MCSchedule(); return; }
        MCCheck(!MCVisible(@ConfigDialog) && !mcHasConfig, "Preferences Cancel released configuration");
        MCActivate(@Preferences); MCNext(64); return;
    }
    if (mcStep == 64) {
        if (!MCWait(MCVisible(@ConfigDialog), "Preferences Apply dialog became visible")) return;
        MCCheck(MCVisible(@ConfigDialog), "Preferences reopened for Apply");
        i = @call ConfigChoices::MSG_GEN_ITEM_GROUP_GET_SELECTION();
        mcExpectedPref = i ? 0 : 1;
        InitFileDeleteEntry(PUZZLE_CATEGORY, "preferences"); InitFileCommit();
        @call ConfigChoices::MSG_GEN_ITEM_GROUP_SET_SINGLE_SELECTION(mcExpectedPref, FALSE);
        @call ConfigChoices::MSG_GEN_ITEM_GROUP_SET_MODIFIED_STATE(TRUE);
        MCActivate(@ConfigApply); MCNext(65); return;
    }
    if (mcStep == 65) {
        if (!MCQuery()) { MCSchedule(); return; }
        MCCheck(!MCVisible(@ConfigDialog) && !mcHasConfig, "Preferences Apply completed and released configuration");
        i = 0;
        MCCheck(!InitFileReadDataBuffer(PUZZLE_CATEGORY, "preferences", mcText, 4096, &i) && i > 0,
            "Preferences Apply stored native INI preference bytes");
        MCActivate(@Preferences); MCNext(650); return;
    }
    if (mcStep == 650) {
        if (!MCWait(MCVisible(@ConfigDialog), "Preferences verification dialog became visible")) return;
        MCCheck(MCVisible(@ConfigDialog), "Preferences reopened to verify edited value");
        i = @call ConfigChoices::MSG_GEN_ITEM_GROUP_GET_SELECTION();
        MCCheck(i == mcExpectedPref, "Preferences Apply changed and retained the selected boolean");
        MCActivate(@ConfigCancel); MCNext(651); return;
    }
    if (mcStep == 651) {
        @send process::MSG_MCHECK_INPUT(1); MCNext(6511); return;
    }
    if (mcStep == 6511) {
        if (!MCQuery()) { MCSchedule(); return; }
        MCCheck(mcDirty && mcUndo,
            "configured saved-game fixture contains a genuine user move");
        MCRememberSaved(); MCActivate(mcFileSaveAs); MCNext(652); return;
    }
    if (mcStep == 652) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (!MCWait(modal && MCVisible(modal), "configured game Save As appeared")) return;
        MCCheck(MCSaveName(modal, MC_TYPENAME), "configured game has a private native save filename");
        MCNext(653); return;
    }
    if (mcStep == 653) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (modal) @send, forceQueue modal::MSG_GEN_ACTIVATE_INTERACTION_DEFAULT();
        MCNext(654); return;
    }
    if (mcStep == 654) {
        if (!MCQuery()) { MCSchedule(); return; }
        if (!MCWait(mcReady && !mcDirty && !strcmp(mcName, MC_TYPENAME),
            "configured game native Save As completed")) return;
        MCCheck(MCSameSaved(), "configured game save retained exact puzzle and parameters");
        MCActivate(mcFileNew); MCNext(655); return;
    }
    if (mcStep == 655) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (!MCWait(modal && MCVisible(modal), "saved game New/Open chooser appeared")) return;
        trigger = MCFindAction(modal, MSG_GEN_DOCUMENT_CONTROL_INITIATE_NEW_DOC);
        MCCheck(trigger != 0, "generated File New from saved game has a native New trigger");
        MCActivate(trigger); MCNext(656); return;
    }
    if (mcStep == 656) {
        if (!MCQuery()) { MCSchedule(); return; }
        if (!MCWait(mcReady && mcUntitled && mcEngine.nstates == 1,
            "generated File New from saved game created a playable document")) return;
        MCCheck(mcDocCount == 1, "generated File New kept exactly one native document");
        MCCheck(mcParamsHash == mcSavedParams,
            "generated File New preserved the chosen custom puzzle parameters");
        MCActivate(mcFileNew); MCNext(657); return;
    }
    if (mcStep == 657) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (!MCWait(modal && MCVisible(modal), "configured save reopen chooser appeared")) return;
        trigger = MCFindAction(modal, MSG_GEN_DOCUMENT_CONTROL_INITIATE_OPEN_DOC);
        MCActivate(trigger); MCNext(658); return;
    }
    if (mcStep == 658) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (!MCWait(modal && MCVisible(modal) &&
            MCFindClass(modal, (ClassStruct *)&GenFileSelectorClass), "configured save native Open appeared")) return;
        MCCheck(MCOpenName(modal, MC_TYPENAME), "Open selected configured saved game");
        MCNext(659); return;
    }
    if (mcStep == 659) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (modal) @send, forceQueue modal::MSG_GEN_ACTIVATE_INTERACTION_DEFAULT();
        MCNext(660); return;
    }
    if (mcStep == 660) {
        if (!MCQuery()) { MCSchedule(); return; }
        if (!MCWait(mcReady && !mcDirty && !strcmp(mcName, MC_TYPENAME),
            "configured save reopened after generated File New")) return;
#if MC_DIAGNOSTIC
        MCHeap("reopened");
#endif
        if (mcDocCount != 1 && ++mcDocWaits < 60) { MCSchedule(); return; }
        MCCheck(mcDocCount == 1, "native Open kept exactly one document");
        MCCheck(MCSameSaved(), "generated File New and Open preserved the original saved puzzle and history");
        MCActivate(@NewButton); MCActivate(@NewButton); MCNext(661); return;
    }
    if (mcStep == 661) {
        if (!MCQuery()) { MCSchedule(); return; }
        if (!MCWait(mcReady && mcUntitled && mcEngine.nstates == 1,
            "New after configured save restored an untitled fixture")) return;
        MCCheck(mcDocCount == 1, "rapid double New created exactly one native document");
        MCNext(66); return;
    }
    if (mcStep == 66) {
        @send process::MSG_MCHECK_INPUT(1); MCNext(67); return;
    }
    if (mcStep == 67) {
        if (!MCQuery()) { MCSchedule(); return; }
        MCRememberBefore();
        MCActivate(@Restart); MCNext(68); return;
    }
    if (mcStep == 68) {
        if (!MCQuery()) { MCSchedule(); return; }
        MCCheck(mcDirty && mcEngine.statepos > mcBefore.statepos,
            "File Restart produced a native undoable restart state");
        if (thegame.can_solve) {
            MCCheck(@call Solve::MSG_GEN_CHECK_IF_FULLY_ENABLED(), "supported Solve menu is enabled");
            MCRememberBefore();
            MCActivate(@Solve); MCNext(69);
        } else {
            MCCheck(!(@call Solve::MSG_GEN_CHECK_IF_FULLY_ENABLED()), "unsupported Solve menu is disabled");
            MCReport("N/A backend does not offer Solve"); MCNext(71);
        }
        return;
    }
    if (mcStep == 69) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (modal && MCVisible(modal)) {
#if MC_DIAGNOSTIC
            MCLogWindows("solve-notice");
#endif
            MCCheck(FALSE, "supported Solve returned a native error notice");
            @send, forceQueue modal::MSG_GEN_INTERACTION_ACTIVATE_COMMAND(IC_DISMISS);
            MCNext(MC_PROBE ? 99 : 71); return;
        }
        if (!MCQuery()) { MCSchedule(); return; }
        MCCheck(mcDirty && mcEngine.statepos > mcBefore.statepos,
            "Solve completed through native menu and changed puzzle history");
        MCNext(MC_PROBE ? 99 : 71); return;
    }
    if (mcStep == 71) {
        MCCheckExitAndCoverage();
        MCActivate(@Restart); MCNext(72); return;
    }
    if (mcStep == 72) {
        if (!MCQuery()) { MCSchedule(); return; }
        MCCheck(mcDirty, "document is modified before native New confirmation");
        MCRememberBefore();
        @send, forceQueue FileMenu::MSG_GEN_INTERACTION_INITIATE();
        MCNext(720); return;
    }
    if (mcStep == 720) {
        MCDiscoverFile();
        MCCheck(!(@call mcFileNew::MSG_GEN_CHECK_IF_FULLY_ENABLED()),
            "native New/Open menu is disabled while the single document is modified");
        MCDismiss(@FileMenu);
        MCActivate(@NewButton); MCNext(73); return;
    }
    if (mcStep == 73 || mcStep == 76) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (!MCWait(modal && MCVisible(modal), "native New chooser or save-changes dialog appeared")) return;
        trigger = MCFindAction(modal, MSG_GEN_DOCUMENT_CONTROL_INITIATE_NEW_DOC);
        if (trigger) { MCActivate(trigger); MCNext(mcStep == 73 ? 74 : 77); }
        else MCNext(mcStep == 73 ? 74 : 77);
        return;
    }
    if (mcStep == 74 || mcStep == 77) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (!MCWait(modal && MCVisible(modal), "native save-changes confirmation before New")) return;
        MCCheck(MCFindAction(modal, MSG_GEN_DOCUMENT_CONTROL_INITIATE_NEW_DOC) == 0,
            "modified New requires a save-changes response");
        @send, forceQueue modal::MSG_GEN_INTERACTION_ACTIVATE_COMMAND(mcStep == 74 ? IC_DISMISS : IC_YES);
        MCNext(mcStep == 74 ? 75 : 771); return;
    }
    if (mcStep == 75) {
        if (!MCQuery()) { MCSchedule(); return; }
        MCCheck(mcDirty && MCSameBefore() && !mcNewPending,
            "New Cancel kept exact unsaved board and history");
        MCActivate(@GameID); MCNext(751); return;
    }
    if (mcStep == 751) {
        if (!MCWait(MCVisible(@IDDialog), "dirty Game ID Play dialog became visible")) return;
        MCCheck(MCVisible(@IDDialog), "dirty Game ID Play dialog is usable");
        MCActivate(@IDApply); MCNext(752); return;
    }
    if (mcStep == 752) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (!MCWait(modal && modal != @IDDialog && MCVisible(modal),
            "dirty Game ID Play requests native save-changes confirmation")) return;
        @send, forceQueue modal::MSG_GEN_INTERACTION_ACTIVATE_COMMAND(IC_DISMISS);
        MCNext(753); return;
    }
    if (mcStep == 753) {
        if (!MCQuery()) { MCSchedule(); return; }
        MCCheck(mcDirty && MCSameBefore() && !mcNewPending,
            "dirty Game ID Play Cancel preserved board and cleared replacement intent");
        @send process::MSG_META_KBD_CHAR('o', CF_FIRST_PRESS | (SS_LCTRL << 8), 0);
        MCNext(754); return;
    }
    if (mcStep == 754) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (!MCWait(modal && MCVisible(modal),
            "dirty Ctrl+O requests native save-changes confirmation")) return;
        @send, forceQueue modal::MSG_GEN_INTERACTION_ACTIVATE_COMMAND(IC_DISMISS);
        MCNext(755); return;
    }
    if (mcStep == 755) {
        if (!MCQuery()) { MCSchedule(); return; }
        MCCheck(mcDirty && MCSameBefore() && !mcNewPending,
            "dirty Ctrl+O Cancel preserved board and cleared replacement intent");
        MCCheck(mcUntitled, "New save-and-cancel fixture is an untitled document");
        MCActivate(@NewButton); MCNext(76); return;
    }
    if (mcStep == 771) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (!MCWait(modal && MCVisible(modal) && MCEditableText(modal),
            "New Save opens native Save As for the untitled game")) return;
        @send, forceQueue modal::MSG_GEN_INTERACTION_ACTIVATE_COMMAND(IC_DISMISS);
        MCNext(772); return;
    }
    if (mcStep == 772) {
        if (!MCQuery()) { MCSchedule(); return; }
        MCCheck(mcDirty && MCSameBefore() && !mcNewPending,
            "New Save As Cancel retained old board and cleared replacement intent");
        MCActivate(@NewButton); MCActivate(@NewButton); MCNext(773); return;
    }
    if (mcStep == 773) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (!MCWait(modal && MCVisible(modal), "New after Save As Cancel requests confirmation again")) return;
        @send, forceQueue modal::MSG_GEN_INTERACTION_ACTIVATE_COMMAND(IC_NO);
        MCNext(78); return;
    }
    if (mcStep == 78) {
        if (!MCQuery()) { MCSchedule(); return; }
        if (!MCWait(mcReady && mcEngine.nstates == 1 && mcEngine.statepos == 1,
            "New Discard created a fresh board")) return;
        MCCheck(TRUE, "native New Discard replaced unsaved game");
        MCCheck(mcDocCount == 1, "rapid dirty double New kept exactly one native document");
        @send process::MSG_MCHECK_INPUT(0); MCNext(79); return;
    }
    if (mcStep == 79) {
        if (!MCQuery()) { MCSchedule(); return; }
        MCCheck(mcDirty && mcUndo, "new document has an unsaved user move before Exit");
        MCRememberBefore();
        MCActivate(@Exit); MCNext(80); return;
    }
    if (mcStep == 80) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (!MCWait(modal && MCVisible(modal), "native Exit save-changes confirmation appeared")) return;
        @send, forceQueue modal::MSG_GEN_INTERACTION_ACTIVATE_COMMAND(IC_DISMISS);
        MCNext(81); return;
    }
    if (mcStep == 81) {
        if (!MCQuery()) { MCSchedule(); return; }
        MCCheck(mcReady && mcDirty && MCSameBefore(),
            "Exit Cancel preserved exact unsaved board and application");
        MCActivate(@Exit); MCNext(82); return;
    }
    if (mcStep == 82) {
        modal = @call PuzzleApp::MSG_GEN_APPLICATION_GET_MODAL_WIN();
        if (!MCWait(modal && MCVisible(modal), "second native Exit confirmation appeared")) return;
        MCLaunchNext();
        mcStep = 180;
        mcExitModal = modal;
        return;
    }
    if (mcStep == 99) {
        MCReport(mcFailures ? "FAIL MENU CHECK COMPLETE" : MC_PROBE ? "PASS PROBE COMPLETE" : "PASS MENU CHECK COMPLETE");
        if (mcReportH) FileClose(mcReportH, FALSE); mcReportH = 0;
        return;
    }
}
#if defined(__GEOS__) && defined(__WATCOM__)
#pragma code_seg("MCHECKBUFFERCODE")
#endif
@method MenuCheckClass, MSG_MCHECK_STEP
{
    word mask;
    optr exitModal;
    if (!mcReportH) return;
    if (MCCompactQueryWait()) return;
    mask = MCBufferMask(mcStep);
    if (mask & 1) mcText = (char *)MemLock(mcTextH);
    if (mask & 2) mcSavedID = (char *)MemLock(mcSavedIDH);
    MCStepBody();
    if (mask & 1) { mcText = (char *)0; MemUnlock(mcTextH); }
    if (mask & 2) { mcSavedID = (char *)0; MemUnlock(mcSavedIDH); }
    if (mcStep == 99) MCFreeBuffers();
    exitModal = mcExitModal; mcExitModal = (optr)0;
    if (exitModal) {
        MCFreeBuffers();
        @send, forceQueue exitModal::MSG_GEN_INTERACTION_ACTIVATE_COMMAND(IC_NO);
    }
}
