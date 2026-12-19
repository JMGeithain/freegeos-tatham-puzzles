/* Native raster and Map drag regression checks, using production handlers. */
/* Public game ID from the retained CPUmax run. Reuse its description so
 * timing profiles draw the same map without random-generation latency. */
#define MAP_FIXTURE_ID "20x15n30dn:bbaaoaaaabbagahedaiacafbmeebaaaaeacccbbdcbfahdabbacabcaeeabaacaaadeabbcbabbacaabdaaacffaaaabaaaakaaaaafadaeahecaaacbdcaaeabbdabcbcaccacaccabaajaadbbcbaaababbdaaaabacbcaadgbaacbfaccjadedbaaaaeceacbdbfabbhbgbcakaaad,232320a002b3a32a0e2a10a20"
static FileHandle mapReportH;
static word mapStep, mapRetries, mapBaseWidth, mapBaseHeight;
static Boolean mapFailed;
static char mapLine[256];
static byte mapCompare[2048];
static int mapSourceX[4], mapSourceY[4], mapTargetX, mapTargetY;
static PuzzleDraw mapProbeDraw;
static float mapProbeColours[9] = {1,0,0, 0,1,0, 0,0,1};
static FileHandle mapHistoryH;
static Boolean mapHistoryCompare, mapHistoryOkay;
static dword mapSavedPointer;

/* Native IM register ABIs from IM/imPtr.asm. Keep the real pointer outside
 * the captured view: the normal hide flag preserves always-show busy images. */
extern word _far MapGetMouseX(WindowHandle window);
#pragma aux MapGetMouseX "ImGetMousePos" parm [di] value [cx] modify [cx dx];
extern word _far MapGetMouseY(WindowHandle window);
#pragma aux MapGetMouseY "ImGetMousePos" parm [di] value [dx] modify [cx dx];
extern void _far MapJumpPointer(int x, int y);
#pragma aux MapJumpPointer "ImPtrJump" parm [cx] [dx] modify [];

static dword _pascal MapGetMousePosition(WindowHandle window)
{
    word x,y;

    x=MapGetMouseX(window);y=MapGetMouseY(window);
    return (dword)x|((dword)y<<16);
}

static void _pascal MapReport(const char *text)
{
    if (mapReportH) {
        FileWrite(mapReportH, text, strlen(text), FALSE);
        FileWrite(mapReportH, "\r\n", 2, FALSE);
        FileCommit(mapReportH, FALSE);
    }
}
static void _pascal MapCheck(Boolean okay, const char *text)
{
    sprintf(mapLine, "%s %s", okay ? "PASS" : "FAIL", text);
    MapReport(mapLine);
    if (!okay) mapFailed = TRUE;
}
static void _pascal MapSchedule(void)
{
    word timerID;
    TimerStart(TIMER_EVENT_ONE_SHOT, ConstructOptr(GeodeGetProcessHandle(), 0),
        60, MSG_PZ_MAP_CHECK_STEP, 0, &timerID);
}
static dword _pascal MapPixel(GStateHandle gs, int x, int y)
{
    MemHandle bitmapH;
    Bitmap *bitmapP;
    byte *pixelP;
    XYSize copied;
    dword pixel;

    /* The tested kernel's C GrGetPoint wrapper returns a wrong high word.
     * GetBitmap supplies the actual RGB24 pixel independently of that ABI. */
    pixel=0xffffffffUL;
    bitmapH=GrGetBitmap(gs,x,y,1,1,&copied);
    if(!bitmapH) return pixel;
    bitmapP=MemLock(bitmapH);
    if((bitmapP->B_type&7)==BMF_24BIT && !bitmapP->B_compact) {
        pixelP=(byte *)(bitmapP+1);
        pixel=(dword)pixelP[0]|((dword)pixelP[1]<<8)|((dword)pixelP[2]<<16);
    }
    MemUnlock(bitmapH);MemFree(bitmapH);
    return pixel;
}
static void _pascal MapRasterProbe(void)
{
    drawing *dr;
    blitter *bl;
    GStateHandle gs;
    MemHandle beforeH, afterH;
    byte *beforeP, *afterP;
    word beforeBytes, afterBytes;
    byte f1, f2, f3, pointerFlags;
    XYSize copied;
    dword red, green, blue;
    Boolean restored;

    memset(&mapProbeDraw, 0, sizeof(mapProbeDraw));
    gs = GrCreateState(fe.window);
    mapProbeDraw.ox = 7; mapProbeDraw.oy = 9;
    mapProbeDraw.width = 160; mapProbeDraw.height = 40;
    mapProbeDraw.colours = mapProbeColours; mapProbeDraw.ncolours = 3;
    PuzzleDrawPrepareColours(&mapProbeDraw);
    PuzzleDrawReset(&mapProbeDraw, gs);
    dr = drawing_new(&geosDrawing, (midend *)0, &mapProbeDraw);
    start_draw(dr);
    GrSetAreaColor(gs, CF_RGB, 0, 0, 0);
    GrFillRect(gs, 0, 0, 160, 40);
    draw_rect(dr, 0, 0, 10, 8, 0);
    draw_rect(dr, 10, 0, 10, 8, 1);
    sprintf(mapLine,"PIXEL rect red=%08lx green=%08lx right=%08lx bottom=%08lx point_C=%08lx",
        MapPixel(gs,9,7),MapPixel(gs,10,7),MapPixel(gs,20,7),MapPixel(gs,5,8),
        GrGetPoint(gs,9,7));
    MapReport(mapLine);
    /* Compare native readbacks: RGB565 displays return 248/252 rather
     * than 255 when expanded to RGB24. The boundary checks stay exact. */
    red=MapPixel(gs,5,3); green=MapPixel(gs,15,3);
    MapCheck(RGB_RED(red)>0 && RGB_GREEN(red)==0 && RGB_BLUE(red)==0 &&
        RGB_GREEN(green)>0 && RGB_RED(green)==0 && RGB_BLUE(green)==0 &&
        MapPixel(gs,9,7)==red && MapPixel(gs,10,7)==green &&
        MapPixel(gs,19,7)==green && MapPixel(gs,20,7)==0 &&
        MapPixel(gs,5,8)==0, "adjacent filled rectangles have exact width/height and no seams");
    clip(dr,0,0,10,8); draw_rect(dr,0,0,20,12,2); unclip(dr);
    blue=MapPixel(gs,5,3);
    MapCheck(RGB_BLUE(blue)>0 && RGB_RED(blue)==0 && RGB_GREEN(blue)==0 &&
        MapPixel(gs,9,7)==blue && MapPixel(gs,10,7)==green && MapPixel(gs,5,8)==0,
        "clip includes its last interior pixel and excludes right/bottom neighbours");
    draw_rect(dr,0,0,80,35,0); draw_rect(dr,80,0,80,35,1);
    pointerFlags=PuzzleDrawHidePointer();
    beforeH=GrGetBitmap(gs,2,2,133,19,&copied);
    PuzzleDrawRestorePointer(pointerFlags);
    bl = blitter_new(dr,133,19);
    blitter_save(dr,bl,2,2);
    draw_rect(dr,0,0,160,40,2);
    blue=MapPixel(gs,5,3);
    blitter_load(dr,bl,2,2);
    pointerFlags=PuzzleDrawHidePointer();
    afterH=GrGetBitmap(gs,2,2,133,19,&copied);
    PuzzleDrawRestorePointer(pointerFlags);
    restored=FALSE;
    if(beforeH && afterH) {
        beforeBytes=MemGetInfo(beforeH,MGIT_SIZE);
        afterBytes=MemGetInfo(afterH,MGIT_SIZE);
        beforeP=MemLock(beforeH);afterP=MemLock(afterH);
        restored=beforeBytes==afterBytes && !memcmp(beforeP,afterP,beforeBytes);
        MemUnlock(beforeH);MemUnlock(afterH);
    }
    MapCheck(restored && MapPixel(gs,135,20)==blue && MapPixel(gs,2,21)==blue &&
        MapPixel(gs,1,2)==blue && MapPixel(gs,2,1)==blue,
        "translated multi-tile drag bitmap restores every native byte and exact bounds");
    if(beforeH)MemFree(beforeH);if(afterH)MemFree(afterH);
    blitter_free(dr,bl);
    f1=PuzzleDrawHidePointer(); f2=PuzzleDrawHidePointer();
    MapCheck((f2&0x40)!=0, "native pointer hide request is active and nestable");
    PuzzleDrawRestorePointer(f2); PuzzleDrawRestorePointer(f1);
    f3=PuzzleDrawHidePointer();
    MapCheck(f3==f1, "native pointer flags restored after snapshot");
    PuzzleDrawRestorePointer(f3);
    end_draw(dr); drawing_free(dr); GrDestroyState(gs);
    Repaint(TRUE);
}

static int _pascal MapDistance(dword pixel, int colour)
{
    return abs((int)RGB_RED(pixel)-fe.draw.rgb[colour][0]) +
        abs((int)RGB_GREEN(pixel)-fe.draw.rgb[colour][1]) +
        abs((int)RGB_BLUE(pixel)-fe.draw.rgb[colour][2]);
}
static Boolean _pascal MapFindPoints(void)
{
    char *id;
    GStateHandle gs;
    int w,h,t,x,y,c,best,bestDistance,distance,px,py,k;
    dword pixel;

    id=midend_get_game_id(fe.me); w=h=0;
    sscanf(id,"%dx%d",&w,&h); sfree(id);
    if (w<=0 || h<=0 || w>64 || h>64) return FALSE;
    t=midend_tilesize(fe.me);
    for(c=0;c<4;c++) mapSourceX[c]=mapSourceY[c]=-1;
    mapTargetX=mapTargetY=-1;
    gs=GrCreateState(fe.window);
    for(y=0;y<h;y++) for(x=0;x<w;x++) for(k=0;k<3;k++) {
        px=fe.draw.ox+(x+1)*t+(k==1?2*t/3:k==2?t/2:t/3);
        py=fe.draw.oy+(y+1)*t+(k==1?t/3:k==2?2*t/3:t/2);
        pixel=MapPixel(gs,px,py);
        best=-1; bestDistance=0x7fff;
        for(c=0;c<4;c++) {
            distance=MapDistance(pixel,c+2);
            if(distance<bestDistance) {best=c;bestDistance=distance;}
        }
        if(bestDistance<32 && mapSourceX[best]<0) {
            mapSourceX[best]=px; mapSourceY[best]=py;
        }
        if(MapDistance(pixel,0)<24 && mapTargetX<0) {
            mapTargetX=px; mapTargetY=py;
        }
    }
    GrDestroyState(gs);
    for(c=0;c<4;c++) if(mapSourceX[c]<0) return FALSE;
    return mapTargetX>=0;
}
static void _pascal MapDrag(Boolean cancel)
{
    MouseReturnParams result;
    int c,i,x,y,tx,ty;
    dword began, motionBegan, motionTicks, motionMax, motionTotal;

    began=TimerGetCount();motionMax=motionTotal=0;
    for(c=0;c<8;c++) {
        tx=cancel ? fe.draw.ox+1 : mapTargetX;
        ty=cancel ? fe.draw.oy+1 : mapTargetY;
        @call process::MSG_META_START_SELECT(&result,mapSourceX[c%4],mapSourceY[c%4],0);
        MapCheck((result.flags&MRF_PROCESSED)!=0,"production mouse press consumed");
        for(i=1;i<=12;i++) {
            x=mapSourceX[c%4]+(tx-mapSourceX[c%4])*i/12;
            y=mapSourceY[c%4]+(ty-mapSourceY[c%4])*i/12;
            motionBegan=TimerGetCount();
            @call process::MSG_META_PTR(&result,x,y,(word)UIFA_SELECT<<8);
            motionTicks=TimerGetCount()-motionBegan;
            motionTotal+=motionTicks;
            if(motionTicks>motionMax)motionMax=motionTicks;
        }
        @call process::MSG_META_END_SELECT(&result,tx,ty,0);
        MapCheck(!dragButton,"production mouse release cleared drag state");
    }
    sprintf(mapLine,"DRAG eight %s drags,96 motion events,elapsed_ticks=%lu",
        cancel?"cancelled":"colour",TimerGetCount()-began);
    MapReport(mapLine);
    sprintf(mapLine,"MOTION mode=%s view=%u,%u count=96 total_ticks=%lu max_ticks=%lu excludes_report_and_snapshot_IO",
        cancel?"cancel":"colour",fe.width,fe.height,motionTotal,motionMax);
    MapReport(mapLine);
}

/* Same bounded native capture format as tools/decode-ui-capture.pl.
 * compare=TRUE compares every returned byte to the saved incremental frame. */
static void _pascal MapSnapshot(const char *name, Boolean compare)
{
    FileHandle fileH, actualH;
    GStateHandle gs;
    MemHandle bitmapH;
    byte *pixels;
    XYSize copied;
    word header[6], record[5], x,y,w,h,bytes,offset,n;
    byte pointerFlags;
    dword pointerPosition;
    Boolean okay;
    char actualName[16], *extension;

    FileSetStandardPath(SP_DOCUMENT);
    fileH=compare?FileOpen(name,FILE_ACCESS_R|FILE_DENY_NONE):
        FileCreate(name,FCF_NATIVE|FILE_CREATE_TRUNCATE|FILE_ACCESS_W|FILE_DENY_NONE,0);
    if(!fileH) {MapCheck(FALSE,"open native Map pixel stream");return;}
    actualH=0;
    header[0]=fe.width;header[1]=fe.height;header[2]=64;header[3]=16;
    header[4]=((fe.width+63)/64)*((fe.height+15)/16);header[5]=0;
    if(compare) {
        okay=FileRead(fileH,mapCompare,20,FALSE)==20;
        if(memcmp(mapCompare,"PZPIX001",8)||memcmp(mapCompare+8,header,12))okay=FALSE;
        strcpy(actualName,name);extension=strrchr(actualName,'.');
        if(extension)strcpy(extension,".REF");
        actualH=FileCreate(actualName,FCF_NATIVE|FILE_CREATE_TRUNCATE|FILE_ACCESS_W|FILE_DENY_NONE,0);
        if(!actualH || FileWrite(actualH,"PZPIX001",8,FALSE)!=8 ||
            FileWrite(actualH,header,12,FALSE)!=12)okay=FALSE;
    } else {
        okay=FileWrite(fileH,"PZPIX001",8,FALSE)==8;
        if(FileWrite(fileH,header,12,FALSE)!=12)okay=FALSE;
    }
    pointerPosition=MapGetMousePosition(0);
    gs=GrCreateState(fe.window);pointerFlags=PuzzleDrawHidePointer();
    sprintf(mapLine,"POINTER snapshot=%s screen=%d,%d saved_flags=%02x",
        name,(int)pointerPosition,(int)(pointerPosition>>16),pointerFlags);
    MapReport(mapLine);
    for(y=0;y<fe.height;y+=16) for(x=0;x<fe.width;x+=64) {
        w=min(fe.width-x,64);h=min(fe.height-y,16);
        bitmapH=GrGetBitmap(gs,x,y,w,h,&copied);
        if(!bitmapH) {okay=FALSE;continue;}
        bytes=MemGetInfo(bitmapH,MGIT_SIZE);pixels=MemLock(bitmapH);
        record[0]=x;record[1]=y;record[2]=w;record[3]=h;record[4]=bytes;
        if(compare) {
            if(actualH && (FileWrite(actualH,record,10,FALSE)!=10 ||
                FileWrite(actualH,pixels,bytes,FALSE)!=bytes))okay=FALSE;
            if(FileRead(fileH,mapCompare,10,FALSE)!=10)okay=FALSE;
            if(memcmp(mapCompare,record,10))okay=FALSE;
            for(offset=0;offset<bytes;offset+=n) {
                n=min(bytes-offset,sizeof(mapCompare));
                if(FileRead(fileH,mapCompare,n,FALSE)!=n)okay=FALSE;
                if(memcmp(mapCompare,pixels+offset,n))okay=FALSE;
            }
        } else {
            if(FileWrite(fileH,record,10,FALSE)!=10 ||
                FileWrite(fileH,pixels,bytes,FALSE)!=bytes)okay=FALSE;
        }
        MemUnlock(bitmapH);MemFree(bitmapH);
    }
    PuzzleDrawRestorePointer(pointerFlags);GrDestroyState(gs);
    FileClose(fileH,FALSE);
    if(actualH)FileClose(actualH,FALSE);
    sprintf(mapLine,"%s %s %s view=%u,%u",okay?"PASS":"FAIL",name,
        compare?"incremental pixels equal complete redraw":"native snapshot saved",fe.width,fe.height);
    MapReport(mapLine);if(!okay)mapFailed=TRUE;
}

static void _cdecl MapHistoryWrite(void *ctx, const void *data, int length)
{
    const byte *bytesP;
    word n;

    (void)ctx;bytesP=data;
    if(!mapHistoryH) {mapHistoryOkay=FALSE;return;}
    while(length>0) {
        n=min(length,sizeof(mapCompare));
        if(mapHistoryCompare) {
            if(FileRead(mapHistoryH,mapCompare,n,FALSE)!=n ||
                memcmp(mapCompare,bytesP,n))mapHistoryOkay=FALSE;
        } else if(FileWrite(mapHistoryH,bytesP,n,FALSE)!=n)mapHistoryOkay=FALSE;
        bytesP+=n;length-=n;
    }
}
static void _pascal MapHistory(Boolean compare)
{
    mapHistoryCompare=compare;mapHistoryOkay=TRUE;
    FileSetStandardPath(SP_DOCUMENT);
    mapHistoryH=compare?FileOpen("MAPHIST.BIN",FILE_ACCESS_R|FILE_DENY_NONE):
        FileCreate("MAPHIST.BIN",FCF_NATIVE|FILE_CREATE_TRUNCATE|FILE_ACCESS_W|FILE_DENY_NONE,0);
    if(!mapHistoryH) {MapCheck(FALSE,"open native Map history reference");return;}
    midend_serialise(fe.me,MapHistoryWrite,(void *)0);
    if(compare && FileRead(mapHistoryH,mapCompare,1,FALSE)!=0)mapHistoryOkay=FALSE;
    FileClose(mapHistoryH,FALSE);mapHistoryH=0;
    MapCheck(mapHistoryOkay,compare?"forced capture loss preserved complete game state and history":
        "saved complete prepress game state and history");
}
static void _pascal MapLossBegin(const char *reference)
{
    MouseReturnParams result;
    int x,y;

    MapSnapshot(reference,FALSE);MapHistory(FALSE);
    @call process::MSG_META_START_SELECT(&result,mapSourceX[0],mapSourceY[0],0);
    x=(mapSourceX[0]+mapTargetX)/2;y=(mapSourceY[0]+mapTargetY)/2;
    @call process::MSG_META_PTR(&result,x,y,(word)UIFA_SELECT<<8);
    MapCheck(dragButton==LEFT_BUTTON,"forced-loss fixture started through production press and motion");
    @call process::MSG_META_CONTENT_VIEW_LOST_GADGET_EXCL(fe.window);
    MapCheck(!dragButton,"view capture-loss message cleared frontend drag state");
    MapReport("STEP wait for production queued redraw after forced capture loss");
}
static void _pascal MapLossCheck(const char *reference)
{
    MouseReturnParams result;

    MapCheck(!dragButton,"frontend drag state remains clear after queued capture-loss redraw");
    /* Do not call Repaint: this checks the production handler's queued draw. */
    MapSnapshot(reference,TRUE);MapHistory(TRUE);
    @call process::MSG_META_PTR(&result,mapTargetX,mapTargetY,0);
    @call process::MSG_META_END_SELECT(&result,mapTargetX,mapTargetY,0);
    MapHistory(TRUE);MapSnapshot(reference,TRUE);
    MapCheck(!dragButton,"late pointer/release after capture loss left no active drag");
}
static void _pascal MapFinish(void)
{
    MapReport(mapFailed?"FAIL COMPLETE":"PASS COMPLETE");FileClose(mapReportH,FALSE);
    mapReportH=0;mapStep=5;
    MapJumpPointer((int)mapSavedPointer,(int)(mapSavedPointer>>16));
}
@method PuzzleProcessClass, MSG_GEN_PROCESS_OPEN_APPLICATION
{
    @callsuper();FileSetStandardPath(SP_DOCUMENT);
    mapReportH=FileCreate("MAPCHK.TXT",FCF_NATIVE|FILE_CREATE_TRUNCATE|
        FILE_ACCESS_W|FILE_DENY_NONE,0);
    MapReport("START native production Map raster/drag check");
    mapSavedPointer=MapGetMousePosition(0);
    MapJumpPointer(0,0);
    MapReport("POINTER saved native position; moved outside view to screen 0,0 until completion");
    MapSchedule();
}
@method PuzzleProcessClass, MSG_PZ_MAP_CHECK_STEP
{
    if(mapStep==0) {
        if(pendingID)sfree(pendingID);
        pendingID=dupstr(MAP_FIXTURE_ID);
        MapReport("FIXTURE game ID: " MAP_FIXTURE_ID);
        @send PuzzleDocuments::MSG_GEN_DOCUMENT_CONTROL_INITIATE_NEW_DOC();
        mapStep=1;MapSchedule();return;
    }
    if(!engineReady||!currentDoc||!fe.window) {
        if(++mapRetries<60) {MapSchedule();return;}
        MapCheck(FALSE,"native Map document ready before timeout");MapFinish();return;
    }
    if(mapStep==1) {
        MapRasterProbe();mapBaseWidth=fe.width;mapBaseHeight=fe.height;
        MapCheck(MapFindPoints(),"normal view has four colour sources and an uncoloured target");
        if(!mapFailed) {MapDrag(FALSE);MapSnapshot("MAPNORM.BIN",FALSE);Repaint(TRUE);
            MapSnapshot("MAPNORM.BIN",TRUE);MapDrag(TRUE);
            MapSnapshot("MAPCANC.BIN",FALSE);Repaint(TRUE);MapSnapshot("MAPCANC.BIN",TRUE);}
        if(!mapFailed) {MapLossBegin("MAPLOSS.BIN");mapStep=2;MapSchedule();return;}
        @call PuzzlePrimary::MSG_GEN_DISPLAY_SET_MAXIMIZED();
        mapStep=3;MapSchedule();return;
    }
    if(mapStep==2) {
        MapLossCheck("MAPLOSS.BIN");
        @call PuzzlePrimary::MSG_GEN_DISPLAY_SET_MAXIMIZED();
        mapStep=3;MapSchedule();return;
    }
    if(mapStep==3) {
        MapCheck(fe.width>mapBaseWidth&&fe.height>mapBaseHeight,"Map maximized view grew");
        MapCheck(MapFindPoints(),"maximized view has four colour sources and an uncoloured target");
        if(!mapFailed) {MapDrag(FALSE);MapSnapshot("MAPMAX.BIN",FALSE);Repaint(TRUE);
            MapSnapshot("MAPMAX.BIN",TRUE);MapDrag(TRUE);
            MapSnapshot("MAPMAXC.BIN",FALSE);Repaint(TRUE);MapSnapshot("MAPMAXC.BIN",TRUE);}
        if(!mapFailed) {MapLossBegin("MAPMLSS.BIN");mapStep=4;MapSchedule();return;}
        MapFinish();return;
    }
    if(mapStep==4) {MapLossCheck("MAPMLSS.BIN");MapFinish();}
}
