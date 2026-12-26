/* Native PC/GEOS implementation of the portable puzzles drawing API. */
/*
 * Lesehilfe: Uebersetzung der Zeichen-API der Engine
 * (drawing_api, upstream) auf GEOS-Grafik. Die Engine ruft
 * die geos_*-Funktionen unten ueber die Tabelle geosDrawing
 * am Dateiende; jede bekommt als erstes Argument die
 * drawing-Struktur, deren handle auf unseren PuzzleDraw
 * zeigt (context). Gezeichnet wird direkt ins Fenster,
 * ohne Bildpuffer: start_draw setzt Ursprung, Ausschnitt
 * und Zeichenwerte, end_draw stellt den alten Zustand
 * wieder her. Farben kommen als Nummern in eine Palette,
 * die puzzle.goc von der Engine holt; hier werden sie in
 * RGB-Werte verwandelt und nur bei Wechsel gesetzt.
 * Einzige Ausnahme vom Direktzeichnen ist der Blitter:
 * Beim Ziehen sichert die Engine den Hintergrund als
 * Bitmap-Kacheln und legt ihn spaeter wieder hin.
 */
#include "draw.h"
#include <heap.h>
#include <string.h>
#include <win.h>

/* Kachelgroesse des Blitters: 128 mal 16 Pixel sind selbst
 * bei 24 Bit Farbtiefe nur gut 6 KB je Bitmap, also weit
 * unter der Segmentgrenze. Warum gerade diese Masse, ist
 * nicht dokumentiert. */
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

/* Mauszeiger verstecken beziehungsweise alten Zustand
 * wiederherstellen, ueber die Kernel-Funktion oben. In
 * diesem Stand hat das Paar keinen Aufrufer in Source/geos;
 * der Blitter unten versteckt den Zeiger ueber den
 * Videotreiber. Rueckgabe ist der alte Flag-Zustand, damit
 * ein aeusseres Verstecken nicht aufgehoben wird. */
byte _pascal PuzzleDrawHidePointer(void)
{
    return PuzzleImSetPtrFlags(HIDE_POINTER_FLAG);
}

void _pascal PuzzleDrawRestorePointer(byte previousFlags)
{
    PuzzleImSetPtrFlags(previousFlags & HIDE_POINTER_FLAG ?
        HIDE_POINTER_FLAG : (word)HIDE_POINTER_FLAG << 8);
}

/* Eine gesicherte Hintergrund-Kachel: Bitmap-Handle und
 * ihre Lage relativ zur linken oberen Ecke des gesicherten
 * Bereichs. Der Blitter selbst kennt Gesamtgroesse und
 * Kachelraster; die Kacheln liegen zeilenweise dahinter. */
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

/* Unseren Zeichenzustand aus der Engine-Struktur holen;
 * gesetzt wurde handle beim Erzeugen der Engine
 * (midend_new in puzzle.goc). */
static PuzzleDraw *context(drawing *dr)
{
    return (PuzzleDraw *)dr->handle;
}

/* Farbkanal der Engine (0.0 bis 1.0) als Byte 0 bis 255,
 * gerundet; Werte ausserhalb werden geklemmt. */
static word channel(float f)
{
    if (f <= 0.0F)
        return 0;
    if (f >= 1.0F)
        return 255;
    return (word)(f * 255.0F + 0.5F);
}

/* Palette vorbereiten: Die ersten
 * PUZZLE_CACHED_COLOURS Farben werden einmal in Bytes
 * verwandelt, damit nicht jedes Zeichenelement Gleitkomma
 * rechnet; der Rest wird bei Bedarf umgerechnet (colour).
 * Die Farb-Merker werden zurueckgesetzt, weil eine neue
 * Palette alte Nummern bedeutungslos macht. */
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

/* Farbe Nummer index fuer Flaeche (0), Linie (1) oder
 * Text (2) setzen, aber nur bei Wechsel: lastColour merkt
 * sich je Ziel die zuletzt gesetzte Nummer, -1 heisst
 * unbekannt. Ungueltige Nummern werden ignoriert, statt
 * die Grafik mit Zufallswerten zu fuettern. */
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

/* Vor jedem Zeichenlauf: frischen Grafikzustand
 * uebernehmen und alle Merker (Ausschnitt-Tiefe, Schrift,
 * Farben) zuruecksetzen, weil der neue GState nichts vom
 * vorigen weiss. */
void _pascal PuzzleDrawReset(PuzzleDraw *drawP, GStateHandle gs)
{
    drawP->gs = gs;
    drawP->clipDepth = 0;
    drawP->drawing = false;
    drawP->lastFontSize = 0;
    drawP->lastColour[0] = drawP->lastColour[1] = drawP->lastColour[2] = -1;
}

/* Zeichenlauf beginnen: Zustand sichern, Ursprung auf
 * die zentrierte Spielfeldbecke schieben und den
 * Ausschnitt auf das Spielfeld begrenzen, damit nichts in
 * die Raender malt. Linien sind einen Pixel breit mit
 * stumpfen Enden und runden Ecken; Flaechen werden
 * gerastert (Dither), Text auf die naechste Farbe gerundet
 * und an der Grundlinie ausgerichtet. Ohne GState (zum
 * Beispiel beim Pruefen einer Spiel-ID) wird nichts
 * gezeichnet. */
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

/* Zeichenlauf beenden: offene Ausschnitte und danach
 * den gesicherten Anfangszustand wiederherstellen, auch
 * wenn die Engine ein unclip vergessen hat. */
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

/* Text auf dem Spielfeld: Schriftart der Engine
 * (fonttype) wird ignoriert, es gilt die Systemschrift
 * oben. Ausrichtung links/mitte/rechts ueber die gemessene
 * Textbreite, senkrecht ueber die feste Grundlinie.
 * Farbe ist Ziel 2 in colour(). */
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

/* Gefuelltes Rechteck in Flaechenfarbe; leere Masse
 * werden uebergangen. */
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

/* Gerade Linie in Linienfarbe, einen Pixel breit,
 * solange geos_line_width nichts anderes gesetzt hat. */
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

/* Polygon: erst fuellen (gerade/ungerade Regel), dann
 * Umriss, jeweils nur wenn die Farbnummer nicht -1 ist.
 * Die Koordinatenpaare der Engine passen direkt auf das
 * GEOS-Point-Format (siehe Layout-Pruefung oben). */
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

/* Kreis als Ellipse mit gleichem Breiten- und
 * Hoehenradius; Fuellung und Umriss wie beim Polygon
 * getrennt abschaltbar. Radius 0 ergibt einen Punkt. */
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

/* Die Engine meldet hier einen geaenderten Ausschnitt.
 * Weil direkt ins Fenster gezeichnet wird, ist schon
 * alles sichtbar; es gibt nichts nachzutragen. */
static void geos_update(drawing *dr, int x, int y, int width, int height)
{
    /* GEOS primitives draw synchronously; no backing surface needs flushing. */
    IGNOREARG(dr);
    IGNOREARG(x);
    IGNOREARG(y);
    IGNOREARG(width);
    IGNOREARG(height);
}

/* Ausschnitt enger setzen: Zustand sichern und mit dem
 * Rechteck schneiden; clipDepth zaehlt die Schachtelung,
 * damit unclip und end_draw alles wieder oeffnen. Ein
 * leeres Rechteck sperrt das Zeichnen ganz (PCT_NULL). */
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

/* Letzten Ausschnitt zuruecknehmen. Schrift- und
 * Farbmerker werden vergessen, weil der wiederhergestellte
 * Zustand andere Werte haben kann als die Merker sagen. */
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

/* Statustext der Engine merken (abgeschnitten auf den
 * Puffer in draw.h); puzzle.goc uebernimmt ihn in die
 * Statuszeile, sobald er sich aendert. */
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

/* Blitter anlegen: Raster aus Kacheln berechnen und die
 * Kachelliste leer anfordern. Masse ausserhalb von
 * 1 bis 4096 und ein Raster, dessen Liste nicht in ein
 * halbes Segment passt (8192 Byte), sind fatal, weil die
 * Engine mit einem Fehlschlag hier nicht rechnet. Die
 * Bitmaps selbst entstehen erst beim Sichern. */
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

/* Blitter freigeben: erst alle Kachel-Bitmaps, dann
 * Liste und Struktur. NULL ist erlaubt. */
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

/* Hintergrund sichern, bevor ein gezogenes Teil darueber
 * gemalt wird. Der Mauszeiger wird ueber den Videotreiber
 * versteckt, damit er nicht im Bild landet, und in jedem
 * Weg wieder gezeigt. Jede Kachel wird auf das Spielfeld
 * beschnitten; was ganz ausserhalb liegt, bleibt leer.
 * Alte Bitmaps derselben Kachel werden vorher freigegeben.
 * Kein Speicher fuer eine Kachel ist fatal. */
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

/* Gesicherten Hintergrund wieder hinlegen: jede
 * vorhandene Kachel an ihrer relativen Lage zeichnen,
 * dafuer kurz sperren (MemLock) und wieder freigeben.
 * Leere Kacheln (ausserhalb des Feldes) werden
 * uebergangen. */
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

/* Linienbreite setzen: GEOS will sie als Festkommawert
 * mit 16 Bit Nachkomma, darum mal 65536. */
static void geos_line_width(drawing *dr, float width)
{
    PuzzleDraw *drawP;

    drawP = context(dr);
    if (drawP->gs)
        GrSetLineWidth(drawP->gs, (dword)(width * 65536.0F));
}

/* Gepunktete oder durchgezogene Linie, zum Beispiel fuer
 * Hilfslinien mancher Spiele. */
static void geos_line_dotted(drawing *dr, bool dotted)
{
    PuzzleDraw *drawP;

    drawP = context(dr);
    if (drawP->gs)
        GrSetLineStyle(drawP->gs, dotted ? LS_DOTTED : LS_SOLID,
                       0, (void *)0, 0);
}

/* Ausweichtext waehlen: Der erste Vorschlag, der ganz aus
 * ASCII besteht, gewinnt; sonst ein Fragezeichen. Der
 * Text wird kopiert, er gehoert danach der Engine. */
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

/* Dicke Linie mit Gleitkomma-Endpunkten: Breite wie oben
 * als Festkomma, Endpunkte gerundet, danach die Breite
 * wieder auf einen Pixel zurueckgesetzt, damit folgende
 * normale Linien nicht dick bleiben. */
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
/* Die Tabelle, die puzzle.goc der Engine gibt:
 * Versionsnummer 1, dann die Funktionen in der Reihenfolge
 * der upstream-Struktur. Die sechs NULL-Eintraege sind die
 * Druckfunktionen, die es hier nicht gibt. */
const drawing_api geosDrawing = {
    1,
    geos_text, geos_rect, geos_line, geos_polygon, geos_circle,
    geos_update, geos_clip, geos_unclip, geos_start_draw, geos_end_draw,
    geos_status,
    geos_blitter_new, geos_blitter_free, geos_blitter_save, geos_blitter_load,
    (void *)0, (void *)0, (void *)0, (void *)0, (void *)0, (void *)0,
    geos_line_width, geos_line_dotted, geos_text_fallback, geos_thick_line
};
