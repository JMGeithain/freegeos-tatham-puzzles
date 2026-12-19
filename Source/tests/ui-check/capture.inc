static void _pascal UICapture(const char *name)
{
    FileHandle pixelsH;
    GStateHandle gs;
    MemHandle bitmapH;
    Bitmap *bitmapP;
    XYSize copied;
    word header[6], record[5];
    word x, y, w, h, bytes, count;

    FileSetStandardPath(SP_DOCUMENT);
    pixelsH = FileCreate(name, FCF_NATIVE | FILE_CREATE_TRUNCATE |
        FILE_ACCESS_W | FILE_DENY_NONE, 0);
    if (!pixelsH) { UICheck(FALSE, "create native pixel stream"); return; }
    header[0] = fe.width; header[1] = fe.height;
    header[2] = 64; header[3] = 16;
    count = ((fe.width + 63) / 64) * ((fe.height + 15) / 16);
    header[4] = count; header[5] = 0;
    FileWrite(pixelsH, "PZPIX001", 8, FALSE);
    FileWrite(pixelsH, header, sizeof(header), FALSE);
    gs = GrCreateState(fe.window);
    for (y = 0; y < fe.height; y += 16) {
        for (x = 0; x < fe.width; x += 64) {
            w = fe.width - x; if (w > 64) w = 64;
            h = fe.height - y; if (h > 16) h = 16;
            bitmapH = GrGetBitmap(gs, x, y, w, h, &copied);
            if (!bitmapH) {
                GrDestroyState(gs); FileClose(pixelsH, FALSE);
                UICheck(FALSE, "capture real native game-view tile"); return;
            }
            bytes = MemGetInfo(bitmapH, MGIT_SIZE);
            bitmapP = MemLock(bitmapH);
            record[0] = x; record[1] = y; record[2] = w; record[3] = h; record[4] = bytes;
            FileWrite(pixelsH, record, sizeof(record), FALSE);
            FileWrite(pixelsH, bitmapP, bytes, FALSE);
            if (x == 0 && y == 0) {
                sprintf(uiLine, "PIXELS first tile width=%u height=%u compact=%u type=%u bytes=%u",
                    bitmapP->B_width, bitmapP->B_height, bitmapP->B_compact, bitmapP->B_type, bytes);
                UIReport(uiLine);
            }
            MemUnlock(bitmapH); MemFree(bitmapH);
        }
    }
    GrDestroyState(gs); FileCommit(pixelsH, FALSE); FileClose(pixelsH, FALSE);
    sprintf(uiLine, "PASS captured real native view=%u,%u tiles=%u in %s",
        fe.width, fe.height, count, name);
    UIReport(uiLine);
}
