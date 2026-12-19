/* Native PC/GEOS implementation of the portable puzzles drawing API. */
#include "draw.h"
#include <heap.h>
#include <string.h>
#include <win.h>

#define BLIT_WIDTH 128
#define BLIT_HEIGHT 16

/* Include/Internal/videoDr.def: balanced driver hides exclude all pointer
 * images, including always-show busy images. The strategy serializes each
 * call with videoSem; its cursor nesting count preserves enclosing hides.
 * ES:BX addresses the stored far strategy, DI selects the driver operation. */
#define VID_HIDE_POINTER 26
#define VID_SHOW_POINTER 28
extern void _far PuzzleVideoPointerCall(void _far *strategySlot, word operation);
#pragma aux PuzzleVideoPointerCall = \
    "push ax" "push bx" "push cx" "push dx" "push si" "push di" \
    "push bp" "push ds" "push es" "call dword ptr es:[bx]" \
    "pop es" "pop ds" "pop bp" "pop di" "pop si" "pop dx" \
    "pop cx" "pop bx" "pop ax" \
    parm [es bx] [di] modify [];

/* Kernel register ABI from Include/Internal/im.def and IM/imPtr.asm.
 * AL sets flags, AH clears flags; AL returns the previous flags.
 * Preserve the user's other pointer flags and any enclosing hide request. */
#define HIDE_POINTER_FLAG 0x40
extern byte _far PuzzleImSetPtrFlags(word changes);
#pragma aux PuzzleImSetPtrFlags "ImSetPtrFlags" parm [ax] value [al] modify [ax];

byte _pascal PuzzleDrawHidePointer(void)
{
    return PuzzleImSetPtrFlags(HIDE_POINTER_FLAG);
}

void _pascal PuzzleDrawRestorePointer(byte previousFlags)
{
    PuzzleImSetPtrFlags(previousFlags & HIDE_POINTER_FLAG ?
        HIDE_POINTER_FLAG : (word)HIDE_POINTER_FLAG << 8);
}

typedef struct {
    MemHandle bitmapH;
    int x, y;
} BlitTile;

struct blitter {
    int width, height, columns, rows;
    BlitTile *tilesP;
};

/* Point is two packed signed 16-bit coordinates, just like the engine API. */
typedef char PointLayoutCheck[
    (sizeof(int) == sizeof(sword) && sizeof(Point) == 2 * sizeof(int)) ? 1 : -1];

static PuzzleDraw *context(drawing *dr)
{
    return (PuzzleDraw *)dr->handle;
}

static word channel(float f)
{
    if (f <= 0.0F)
        return 0;
    if (f >= 1.0F)
        return 255;
    return (word)(f * 255.0F + 0.5F);
}

void _pascal PuzzleDrawPrepareColours(PuzzleDraw *drawP)
{
    int i, c;

    drawP->cachedColours = 0;
    drawP->lastColour[0] = drawP->lastColour[1] = drawP->lastColour[2] = -1;
    if (!drawP->colours || drawP->ncolours <= 0)
        return;
    drawP->cachedColours = min(drawP->ncolours, PUZZLE_CACHED_COLOURS);
    for (i = 0; i < drawP->cachedColours; ++i)
        for (c = 0; c < 3; ++c)
            drawP->rgb[i][c] = (byte)channel(drawP->colours[3 * i + c]);
}

static void colour(PuzzleDraw *drawP, int index, int target)
{
    word r, g, b;
    float *rgbP;

    if (index < 0 || index >= drawP->ncolours)
        return;
    if (drawP->lastColour[target] == index)
        return;
    if (index < drawP->cachedColours) {
        r = drawP->rgb[index][0];
        g = drawP->rgb[index][1];
        b = drawP->rgb[index][2];
    } else {
        rgbP = drawP->colours + 3 * index;
        r = channel(rgbP[0]);
        g = channel(rgbP[1]);
        b = channel(rgbP[2]);
    }
    if (target == 0)
        GrSetAreaColor(drawP->gs, CF_RGB, r, g, b);
    else if (target == 1)
        GrSetLineColor(drawP->gs, CF_RGB, r, g, b);
    else
        GrSetTextColor(drawP->gs, CF_RGB, r, g, b);
    drawP->lastColour[target] = index;
}

void _pascal PuzzleDrawReset(PuzzleDraw *drawP, GStateHandle gs)
{
    drawP->gs = gs;
    drawP->clipDepth = 0;
    drawP->drawing = false;
    drawP->lastFontSize = 0;
    drawP->lastColour[0] = drawP->lastColour[1] = drawP->lastColour[2] = -1;
}

static void geos_start_draw(drawing *dr)
{
    PuzzleDraw *drawP;

    drawP = context(dr);
    if (!drawP->gs)
        return;
    GrSaveState(drawP->gs);
    GrApplyTranslationDWord(drawP->gs, drawP->ox, drawP->oy);
    /* The original front ends draw into a board-sized surface. Drag
     * snapshots cover that surface, not the view's centering margins. */
    GrSetClipRect(drawP->gs, PCT_INTERSECTION,
                  0, 0, drawP->width, drawP->height);
    GrSetLineWidth(drawP->gs, 0x10000UL);
    GrSetLineEnd(drawP->gs, LE_BUTTCAP);
    GrSetLineJoin(drawP->gs, LJ_ROUND);
    GrSetLineStyle(drawP->gs, LS_SOLID, 0, (void *)0, 0);
    GrSetAreaColorMap(drawP->gs, CMT_DITHER);
    GrSetTextColorMap(drawP->gs, CMT_CLOSEST);
    GrSetTextMode(drawP->gs, TM_DRAW_BASE,
                  TM_DRAW_BOTTOM | TM_DRAW_ACCENT);
    drawP->clipDepth = 0;
    drawP->drawing = true;
    drawP->lastFontSize = 0;
    drawP->lastColour[0] = drawP->lastColour[1] = drawP->lastColour[2] = -1;
}

static void geos_end_draw(drawing *dr)
{
    PuzzleDraw *drawP;

    drawP = context(dr);
    if (!drawP->gs || !drawP->drawing)
        return;
    while (drawP->clipDepth) {
        GrRestoreState(drawP->gs);
        --drawP->clipDepth;
    }
    GrRestoreState(drawP->gs);
    drawP->drawing = false;
    drawP->lastColour[0] = drawP->lastColour[1] = drawP->lastColour[2] = -1;
}

/* Spielfeld-Text in Systemschrift (0.4): Berkeley statt der
 * URW-Umrissschriften. Berkeley liegt als Bitmap in den
 * Groessen 9, 10, 12, 14 und 18 vor; kleinere Wunschgroessen
 * werden auf die naechstliegende vorhandene Groesse gerundet,
 * damit die Schrift scharf bleibt und nicht bei jedem
 * Fensterziehen neue Schriftgroessen erzeugt werden. Groessere
 * Wunschgroessen (maximiertes Fenster) gibt GEOS skaliert aus.
 * Ausserdem wird hier nichts mehr mit GrFontMetrics vermessen:
 * Das Erzeugen vieler Schriftgroessen ueber den Font-Treiber
 * hat auf Johannes' System schon den Gleitkomma-Zustand
 * gestoert (Ti84); die Grundlinie wird darum fest aus der
 * Schriftgroesse abgeleitet. */
static int geos_snap_font_size(int fontsize)
{
    static const byte sizes[] = {9, 10, 12, 14, 18};
    int i, best, bestDiff;
    if (fontsize > 18)
        return fontsize;
    best = sizes[0];
    bestDiff = 1000;
    for (i = 0; i < (int)sizeof(sizes); i++) {
        int diff = (int)sizes[i] - fontsize;
        if (diff < 0)
            diff = -diff;
        if (diff < bestDiff) {
            bestDiff = diff;
            best = sizes[i];
        }
    }
    return best;
}

static void geos_text(drawing *dr, int x, int y, int fonttype,
                      int fontsize, int align, int colourIndex,
                      const char *textP)
{
    PuzzleDraw *drawP;
    word textWidth;
    int size;

    IGNOREARG(fonttype);
    drawP = context(dr);
    if (!drawP->gs || fontsize <= 0)
        return;
    size = geos_snap_font_size(fontsize);
    /* Ueber 18 Punkt gibt es Berkeley nicht mehr als Bitmap;
     * dann traegt University in 24 Punkt die grossen Zahlen
     * im maximierten Fenster, ebenfalls scharf als Bitmap.
     * Der Merker speichert dafuer Groesse plus 100. */
    if (size > 18) {
        if (drawP->lastFontSize != 124) {
            GrSetFont(drawP->gs, FID_UNIVERSITY, (dword)24 << 16);
            drawP->lastFontSize = 124;
        }
        size = 24;
    } else if (drawP->lastFontSize != size) {
        GrSetFont(drawP->gs, FID_BERKELEY, (dword)(word)size << 16);
        drawP->lastFontSize = size;
    }
    textWidth = GrTextWidth(drawP->gs, textP, 0);
    if ((align & 3) == ALIGN_HCENTRE)
        x -= textWidth / 2;
    else if ((align & 3) == ALIGN_HRIGHT)
        x -= textWidth;
    if (align & ALIGN_VCENTRE) {
        /* Grundlinie ohne Vermessung: Berkeley sitzt bei etwa
         * drei Achteln der Schriftgroesse unter der Mitte. */
        y += size * 3 / 8;
    }
    colour(drawP, colourIndex, 2);
    GrDrawText(drawP->gs, x, y, textP, 0);
}

static void geos_rect(drawing *dr, int x, int y, int width, int height,
                      int colourIndex)
{
    PuzzleDraw *drawP;

    drawP = context(dr);
    if (!drawP->gs || width <= 0 || height <= 0)
        return;
    colour(drawP, colourIndex, 0);
    /* GEOS area bounds describe edges; its rasterizer excludes right/bottom. */
    GrFillRect(drawP->gs, x, y, x + width, y + height);
}

static void geos_line(drawing *dr, int x1, int y1, int x2, int y2,
                      int colourIndex)
{
    PuzzleDraw *drawP;

    drawP = context(dr);
    if (!drawP->gs)
        return;
    colour(drawP, colourIndex, 1);
    GrDrawLine(drawP->gs, x1, y1, x2, y2);
}

static void geos_polygon(drawing *dr, const int *coordsP, int npoints,
                         int fillcolour, int outlinecolour)
{
    PuzzleDraw *drawP;

    drawP = context(dr);
    if (!drawP->gs || npoints <= 0)
        return;
    if (fillcolour >= 0) {
        colour(drawP, fillcolour, 0);
        GrFillPolygon(drawP->gs, ODD_EVEN, (const Point *)coordsP, npoints);
    }
    if (outlinecolour >= 0) {
        colour(drawP, outlinecolour, 1);
        GrDrawPolygon(drawP->gs, (const Point *)coordsP, npoints);
    }
}

static void geos_circle(drawing *dr, int cx, int cy, int radius,
                        int fillcolour, int outlinecolour)
{
    PuzzleDraw *drawP;

    drawP = context(dr);
    if (!drawP->gs || radius < 0)
        return;
    if (fillcolour >= 0) {
        colour(drawP, fillcolour, 0);
        GrFillEllipse(drawP->gs, cx - radius, cy - radius,
                      cx + radius, cy + radius);
    }
    if (outlinecolour >= 0) {
        colour(drawP, outlinecolour, 1);
        GrDrawEllipse(drawP->gs, cx - radius, cy - radius,
                      cx + radius, cy + radius);
    }
}

static void geos_update(drawing *dr, int x, int y, int width, int height)
{
    /* GEOS primitives draw synchronously; no backing surface needs flushing. */
    IGNOREARG(dr);
    IGNOREARG(x);
    IGNOREARG(y);
    IGNOREARG(width);
    IGNOREARG(height);
}

static void geos_clip(drawing *dr, int x, int y, int width, int height)
{
    PuzzleDraw *drawP;

    drawP = context(dr);
    if (!drawP->gs)
        return;
    GrSaveState(drawP->gs);
    ++drawP->clipDepth;
    if (width <= 0 || height <= 0)
        GrSetClipRect(drawP->gs, PCT_NULL, 0, 0, 0, 0);
    else
        GrSetClipRect(drawP->gs, PCT_INTERSECTION,
                      x, y, x + width, y + height);
}

static void geos_unclip(drawing *dr)
{
    PuzzleDraw *drawP;

    drawP = context(dr);
    if (!drawP->gs || !drawP->clipDepth)
        return;
    GrRestoreState(drawP->gs);
    --drawP->clipDepth;
    drawP->lastFontSize = 0;
    drawP->lastColour[0] = drawP->lastColour[1] = drawP->lastColour[2] = -1;
}

static void geos_status(drawing *dr, const char *textP)
{
    PuzzleDraw *drawP;
    unsigned int i;

    drawP = context(dr);
    i = 0;
    while (textP[i] && i < sizeof(drawP->status) - 1) {
        drawP->status[i] = textP[i];
        ++i;
    }
    drawP->status[i] = 0;
}

static blitter *geos_blitter_new(drawing *dr, int width, int height)
{
    blitter *blP;
    unsigned long count;

    IGNOREARG(dr);
    if (width <= 0 || height <= 0 || width > 4096 || height > 4096)
        fatal("Invalid bitmap dimensions");
    blP = snew(blitter);
    blP->width = width;
    blP->height = height;
    blP->columns = (width + BLIT_WIDTH - 1) / BLIT_WIDTH;
    blP->rows = (height + BLIT_HEIGHT - 1) / BLIT_HEIGHT;
    count = (unsigned long)blP->columns * blP->rows;
    if (count > 8192UL / sizeof(BlitTile))
        fatal("Bitmap is too large for this display");
    blP->tilesP = snewn((unsigned int)count, BlitTile);
    memset(blP->tilesP, 0, (unsigned int)count * sizeof(BlitTile));
    return blP;
}

static void geos_blitter_free(drawing *dr, blitter *blP)
{
    int i, count;

    IGNOREARG(dr);
    if (!blP)
        return;
    count = blP->columns * blP->rows;
    for (i = 0; i < count; ++i) {
        if (blP->tilesP[i].bitmapH)
            MemFree(blP->tilesP[i].bitmapH);
    }
    sfree(blP->tilesP);
    sfree(blP);
}

static void geos_blitter_save(drawing *dr, blitter *blP, int x, int y)
{
    PuzzleDraw *drawP;
    BlitTile *tileP;
    int row, col, i, sx, sy, right, bottom;
    XYSize copied;
    void _far *videoStrategy;

    drawP = context(dr);
    if (!drawP->gs)
        return;
    videoStrategy = (void _far *)0;
    WinGetInfo(GrGetWinHandle(drawP->gs), WIT_STRATEGY, &videoStrategy);
    if (!videoStrategy)
        fatal("Could not find the drawing display driver");
    PuzzleVideoPointerCall(&videoStrategy, VID_HIDE_POINTER);
    i = 0;
    for (row = 0; row < blP->rows; ++row) {
        for (col = 0; col < blP->columns; ++col) {
            tileP = &blP->tilesP[i++];
            if (tileP->bitmapH) {
                MemFree(tileP->bitmapH);
                tileP->bitmapH = 0;
            }
            sx = x + col * BLIT_WIDTH;
            sy = y + row * BLIT_HEIGHT;
            right = min(x + blP->width, sx + BLIT_WIDTH);
            bottom = min(y + blP->height, sy + BLIT_HEIGHT);
            sx = max(sx, 0);
            sy = max(sy, 0);
            right = min(right, drawP->width);
            bottom = min(bottom, drawP->height);
            if (right <= sx || bottom <= sy)
                continue;
            tileP->x = sx - x;
            tileP->y = sy - y;
            /* Each snapshot is at most 6 KB, even on a 24-bit display. */
            tileP->bitmapH = GrGetBitmap(drawP->gs, sx, sy,
                                         right - sx, bottom - sy, &copied);
            if (!tileP->bitmapH) {
                PuzzleVideoPointerCall(&videoStrategy, VID_SHOW_POINTER);
                fatal("Not enough memory for a drag bitmap");
            }
        }
    }
    PuzzleVideoPointerCall(&videoStrategy, VID_SHOW_POINTER);
}

static void geos_blitter_load(drawing *dr, blitter *blP, int x, int y)
{
    PuzzleDraw *drawP;
    BlitTile *tileP;
    Bitmap *bitmapP;
    int i, count;

    drawP = context(dr);
    if (!drawP->gs)
        return;
    count = blP->columns * blP->rows;
    for (i = 0; i < count; ++i) {
        tileP = &blP->tilesP[i];
        if (!tileP->bitmapH)
            continue;
        bitmapP = MemLock(tileP->bitmapH);
        if (!bitmapP)
            fatal("Could not lock a drag bitmap");
        GrDrawBitmap(drawP->gs, x + tileP->x, y + tileP->y,
                      bitmapP, (void *)0);
        MemUnlock(tileP->bitmapH);
    }
}

static void geos_line_width(drawing *dr, float width)
{
    PuzzleDraw *drawP;

    drawP = context(dr);
    if (drawP->gs)
        GrSetLineWidth(drawP->gs, (dword)(width * 65536.0F));
}

static void geos_line_dotted(drawing *dr, bool dotted)
{
    PuzzleDraw *drawP;

    drawP = context(dr);
    if (drawP->gs)
        GrSetLineStyle(drawP->gs, dotted ? LS_DOTTED : LS_SOLID,
                       0, (void *)0, 0);
}

static char *geos_text_fallback(drawing *dr, const char *const *stringsP,
                               int nstrings)
{
    const unsigned char *p;
    int i;

    IGNOREARG(dr);
    /* GEOS uses its own single-byte character set, not UTF-8. */
    for (i = 0; i < nstrings; ++i) {
        p = (const unsigned char *)stringsP[i];
        while (*p && *p < 128)
            ++p;
        if (!*p)
            return dupstr(stringsP[i]);
    }
    return dupstr("?");
}

static void geos_thick_line(drawing *dr, float thickness,
                            float x1, float y1, float x2, float y2,
                            int colourIndex)
{
    PuzzleDraw *drawP;

    drawP = context(dr);
    if (!drawP->gs)
        return;
    colour(drawP, colourIndex, 1);
    GrSetLineWidth(drawP->gs, (dword)(thickness * 65536.0F));
    GrDrawLine(drawP->gs, (int)(x1 + 0.5F), (int)(y1 + 0.5F),
                (int)(x2 + 0.5F), (int)(y2 + 0.5F));
    GrSetLineWidth(drawP->gs, 0x10000UL);
}

/* Printing is absent from the PC/GEOS front end; its callbacks are NULL. */
const drawing_api geosDrawing = {
    1,
    geos_text, geos_rect, geos_line, geos_polygon, geos_circle,
    geos_update, geos_clip, geos_unclip, geos_start_draw, geos_end_draw,
    geos_status,
    geos_blitter_new, geos_blitter_free, geos_blitter_save, geos_blitter_load,
    (void *)0, (void *)0, (void *)0, (void *)0, (void *)0, (void *)0,
    geos_line_width, geos_line_dotted, geos_text_fallback, geos_thick_line
};
