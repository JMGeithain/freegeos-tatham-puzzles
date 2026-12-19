/* Test only: actual always-show busy pointer versus production blitter.
 * Candidate driver calls are deliberately isolated from production code. */
#define BUSY_FIXTURE_ID "20x15n30dn:bbaaoaaaabbagahedaiacafbmeebaaaaeacccbbdcbfahdabbacabcaeeabaacaaadeabbcbabbacaabdaaacffaaaabaaaakaaaaafadaeahecaaacbdcaaeabbdabcbcaccacaccabaajaadbbcbaaababbdaaaabacbcaadgbaacbfaccjadedbaaaaeceacbdbfabbhbgbcakaaad,232320a002b3a32a0e2a10a20"
#define BUSY_CAPTURE_WIDTH 133
#define BUSY_CAPTURE_HEIGHT 32
/* Include/Internal/videoDr.def: VidFunction follows DriverExtendedFunction. */
#define BUSY_VID_HIDE_PTR 26
#define BUSY_VID_SHOW_PTR 28
static FileHandle busyReport;
static word busyStep, busyRetries, busyHideDepth;
static Boolean busyFailed, busyMarked;
static GStateHandle busyGS;
static void _far *busyStrategy;
static PuzzleDraw busyDraw;
static drawing *busyDrawing;
static blitter *busyOldBlitter, *busyCandidateBlitter;
static MemHandle busyBefore;
static float busyColours[9]={1,0,0,0,1,0,0,0,1};
static word busySavedX,busySavedY;
static char busyLine[160];

extern word _far BusyMouseX(WindowHandle window);
#pragma aux BusyMouseX "ImGetMousePos" parm [di] value [cx] modify [cx dx];
extern word _far BusyMouseY(WindowHandle window);
#pragma aux BusyMouseY "ImGetMousePos" parm [di] value [dx] modify [cx dx];
extern void _far BusyJump(int x,int y);
#pragma aux BusyJump "ImPtrJump" parm [cx] [dx] modify [];

/* ES:BX points to the stored far strategy address, not its first opcode.
 * Driver protocol permits AX/BX/CX/DX/SI/DI/BP/ES destruction; preserve all
 * registers explicitly, including BP and segment registers across the call.
 * The strategy itself takes videoSem around each HIDE/SHOW entry. */
extern void _far BusyVideoCall(void _far *strategySlot,word operation);
#pragma aux BusyVideoCall = \
    "push ax" "push bx" "push cx" "push dx" "push si" "push di" \
    "push bp" "push ds" "push es" "call dword ptr es:[bx]" \
    "pop es" "pop ds" "pop bp" "pop di" "pop si" "pop dx" \
    "pop cx" "pop bx" "pop ax" \
    parm [es bx] [di] modify [];

static void _pascal BusyLog(const char *text)
{
    if(busyReport) {
        FileWrite(busyReport,text,strlen(text),FALSE);
        FileWrite(busyReport,"\r\n",2,FALSE);
        FileCommit(busyReport,FALSE);
    }
}
static void _pascal BusyCheck(Boolean okay,const char *text)
{
    sprintf(busyLine,"%s %s",okay?"PASS":"FAIL",text);BusyLog(busyLine);
    if(!okay)busyFailed=TRUE;
}
static void _pascal BusySchedule(void)
{
    word id;
    TimerStart(TIMER_EVENT_ONE_SHOT,ConstructOptr(GeodeGetProcessHandle(),0),
        60,MSG_PZ_MAP_CHECK_STEP,0,&id);
}
static void _pascal BusyHide(void)
{
    BusyVideoCall(&busyStrategy,BUSY_VID_HIDE_PTR);++busyHideDepth;
}
static void _pascal BusyShow(void)
{
    if(busyHideDepth) {
        BusyVideoCall(&busyStrategy,BUSY_VID_SHOW_PTR);--busyHideDepth;
    }
}
static MemHandle _pascal BusyCapture(void)
{
    XYSize copied;
    return GrGetBitmap(busyGS,2,2,BUSY_CAPTURE_WIDTH,BUSY_CAPTURE_HEIGHT,&copied);
}
static Boolean _pascal BusyEqual(MemHandle first,MemHandle second)
{
    byte *a,*b;
    word bytes;
    Boolean equal;
    if(!first||!second)return FALSE;
    bytes=MemGetInfo(first,MGIT_SIZE);
    if(bytes!=MemGetInfo(second,MGIT_SIZE))return FALSE;
    a=MemLock(first);b=MemLock(second);equal=!memcmp(a,b,bytes);
    MemUnlock(first);MemUnlock(second);return equal;
}
static void _pascal BusySave(const char *name,MemHandle bitmap)
{
    FileHandle file;
    byte *bytes;
    word header[6],record[5],size;
    if(!bitmap)return;
    FileSetStandardPath(SP_DOCUMENT);
    file=FileCreate(name,FCF_NATIVE|FILE_CREATE_TRUNCATE|FILE_ACCESS_W|FILE_DENY_NONE,0);
    if(!file) {BusyCheck(FALSE,"open busy pointer evidence");return;}
    header[0]=header[2]=BUSY_CAPTURE_WIDTH;
    header[1]=header[3]=BUSY_CAPTURE_HEIGHT;header[4]=1;header[5]=0;
    size=MemGetInfo(bitmap,MGIT_SIZE);
    record[0]=record[1]=0;record[2]=BUSY_CAPTURE_WIDTH;
    record[3]=BUSY_CAPTURE_HEIGHT;record[4]=size;
    bytes=MemLock(bitmap);
    BusyCheck(FileWrite(file,"PZPIX001",8,FALSE)==8 &&
        FileWrite(file,header,12,FALSE)==12 && FileWrite(file,record,10,FALSE)==10 &&
        FileWrite(file,bytes,size,FALSE)==size,"write native busy pointer evidence");
    MemUnlock(bitmap);FileClose(file,FALSE);
}
static void _pascal BusyEmergency(void)
{
    while(busyHideDepth)BusyShow();
    if(busyMarked) {
        @call PuzzleApp::MSG_GEN_APPLICATION_MARK_NOT_BUSY();busyMarked=FALSE;
    }
    BusyJump(busySavedX,busySavedY);
}
static void _pascal BusyFinish(void)
{
    BusyEmergency();
    if(busyOldBlitter)blitter_free(busyDrawing,busyOldBlitter);
    if(busyCandidateBlitter)blitter_free(busyDrawing,busyCandidateBlitter);
    if(busyBefore)MemFree(busyBefore);
    if(busyDrawing) {end_draw(busyDrawing);drawing_free(busyDrawing);}
    if(busyGS)GrDestroyState(busyGS);
    busyOldBlitter=busyCandidateBlitter=(blitter *)0;
    busyBefore=0;busyDrawing=(drawing *)0;busyGS=0;
    Repaint(TRUE);
    BusyLog(busyFailed?"FAIL COMPLETE":"PASS COMPLETE production and candidate busy exclusion");
    if(busyReport)FileClose(busyReport,FALSE);busyReport=0;busyStep=9;
}
@method PuzzleProcessClass,MSG_GEN_PROCESS_OPEN_APPLICATION
{
    @callsuper();FileSetStandardPath(SP_DOCUMENT);
    busyReport=FileCreate("BUSYCHK.TXT",FCF_NATIVE|FILE_CREATE_TRUNCATE|
        FILE_ACCESS_W|FILE_DENY_NONE,0);
    BusyLog("START native busy-pointer production and nested candidate blitter check");
    busySavedX=BusyMouseX(0);busySavedY=BusyMouseY(0);BusyJump(0,0);BusySchedule();
}
@method PuzzleProcessClass,MSG_PZ_MAP_CHECK_STEP
{
    PointDWord point;
    MemHandle actual;
    byte flagsBefore,flagsAfter;

    if(busyStep==0) {
        if(pendingID)sfree(pendingID);pendingID=dupstr(BUSY_FIXTURE_ID);
        @send PuzzleDocuments::MSG_GEN_DOCUMENT_CONTROL_INITIATE_NEW_DOC();
        busyStep=1;BusySchedule();return;
    }
    if(!engineReady||!currentDoc||!fe.window) {
        if(++busyRetries<60) {BusySchedule();return;}
        BusyCheck(FALSE,"document ready before timeout");BusyFinish();return;
    }
    if(busyStep==1) {
        WinGetInfo(fe.window,WIT_STRATEGY,&busyStrategy);
        BusyCheck(busyStrategy!=(void _far *)0,"resolved actual view-window video strategy");
        if(busyFailed) {BusyFinish();return;}
        busyGS=GrCreateState(fe.window);memset(&busyDraw,0,sizeof(busyDraw));
        busyDraw.ox=7;busyDraw.oy=9;busyDraw.width=160;busyDraw.height=40;
        busyDraw.colours=busyColours;busyDraw.ncolours=3;
        PuzzleDrawPrepareColours(&busyDraw);PuzzleDrawReset(&busyDraw,busyGS);
        busyDrawing=drawing_new(&geosDrawing,(midend *)0,&busyDraw);start_draw(busyDrawing);
        draw_rect(busyDrawing,0,0,80,40,0);draw_rect(busyDrawing,80,0,80,40,1);
        busyBefore=BusyCapture();BusyCheck(busyBefore!=0,"saved cursor-free native baseline");
        BusySave("BUSBFR.BIN",busyBefore);
        busyOldBlitter=blitter_new(busyDrawing,BUSY_CAPTURE_WIDTH,BUSY_CAPTURE_HEIGHT);
        busyCandidateBlitter=blitter_new(busyDrawing,BUSY_CAPTURE_WIDTH,BUSY_CAPTURE_HEIGHT);
        @call PuzzleApp::MSG_GEN_APPLICATION_MARK_BUSY();busyMarked=TRUE;
        WinTransformDWord(fe.window,39,25,&point);
        BusyJump((int)point.PD_x,(int)point.PD_y);
        busyStep=2;BusySchedule();return;
    }
    if(busyStep==2) {
        actual=BusyCapture();BusySave("BUSVIS.BIN",actual);
        BusyCheck(actual!=0&&!BusyEqual(busyBefore,actual),"real always-show busy cursor is visible inside capture");
        if(actual)MemFree(actual);
        blitter_save(busyDrawing,busyOldBlitter,2,2);
        flagsBefore=PuzzleDrawHidePointer();PuzzleDrawRestorePointer(flagsBefore);
        BusyHide();BusyHide();actual=BusyCapture();
        BusyCheck(BusyEqual(busyBefore,actual),"candidate nested driver hides exclude busy cursor exactly");
        if(actual)MemFree(actual);
        BusyShow();actual=BusyCapture();
        BusyCheck(BusyEqual(busyBefore,actual),"inner show preserves enclosing driver hide");
        if(actual)MemFree(actual);
        blitter_save(busyDrawing,busyCandidateBlitter,2,2);
        BusyShow();actual=BusyCapture();
        BusyCheck(actual!=0&&!BusyEqual(busyBefore,actual),"outer show restores still-busy cursor visibility");
        if(actual)MemFree(actual);
        flagsAfter=PuzzleDrawHidePointer();PuzzleDrawRestorePointer(flagsAfter);
        BusyCheck(flagsAfter==flagsBefore,"candidate preserved all native IM pointer flags");
        @call PuzzleApp::MSG_GEN_APPLICATION_MARK_NOT_BUSY();busyMarked=FALSE;
        BusyJump(0,0);busyStep=3;BusySchedule();return;
    }
    if(busyStep==3) {
        draw_rect(busyDrawing,0,0,160,40,2);blitter_load(busyDrawing,busyOldBlitter,2,2);
        actual=BusyCapture();BusySave("BUSPROD.BIN",actual);
        BusyCheck(BusyEqual(busyBefore,actual),"production blitter restores exact clean bytes without busy ghost");
        if(actual)MemFree(actual);
        draw_rect(busyDrawing,0,0,160,40,2);blitter_load(busyDrawing,busyCandidateBlitter,2,2);
        actual=BusyCapture();BusySave("BUSGOOD.BIN",actual);
        BusyCheck(BusyEqual(busyBefore,actual),"candidate restores exact clean bytes without busy ghost");
        if(actual)MemFree(actual);BusyFinish();
    }
}
