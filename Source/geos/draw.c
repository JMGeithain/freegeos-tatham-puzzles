/* Native PC/GEOS implementation of the portable puzzles drawing API. */
/*
 * Lesehilfe: Uebersetzung der Zeichen-API der Engine
 * (drawing_api, upstream) auf GEOS-Grafik. Die Engine ruft
 * die geos_*-Funktionen unten ueber die Tabelle geosDrawing
 * am Dateiende; jede bekommt als erstes Argument die
 * drawing-Struktur, deren handle auf unseren PuzzleDraw
 * zeigt (context). Gezeichnet wird direkt ins Fenster,
 * ohne Bildpuffer (0.10, siehe puzzle.goc): start_draw
 * setzt Ursprung, Ausschnitt und Zeichenwerte, end_draw
 * stellt den alten Zustand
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
 * wiederherstellen, ueber die Kernel-Funktion oben
 * (0.6, siehe geos_blitter_save unten, der Aufrufer).
 * Rueckgabe ist der alte Flag-Zustand, damit ein
 * aeusseres Verstecken nicht aufgehoben wird. */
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

/*
 * 0.9: Farbkanal float 0.0..1.0 als Byte, nur Bitrechnung
 * statt Gleitkomma (siehe game_mkhighlight in misc.c:
 * Johannes' KR-09 bei "Diag 5b1: vor Farben"). Das
 * IEEE-754-Bitbild wird ganzzahlig ausgewertet; Ergebnis
 * wie bisher gerundet auf 0..255.
 */
static word channel(float f)
{
    unsigned long bits = *(unsigned long *)&f;
    unsigned long mant;
    int exp, shift;
    if (bits & 0x80000000UL)
        return 0;
    exp = (int)((bits >> 23) & 0xFF) - 127;
    if (exp >= 0)
        return 255;
    if (exp < -9)
        return 0;
    mant = (bits & 0x7FFFFFUL) | 0x800000UL;
    shift = 23 - exp;
    return (word)((mant * 255UL + (1UL << (shift - 1))) >> shift);
}

/* Palette vorbereiten: Die ersten
 * PUZZLE_CACHED_COLOURS Farben werden einmal in Bytes
 * verwandelt, damit nicht jedes Zeichenelement neu
 * umrechnet; der Rest wird bei Bedarf umgerechnet
 * (colour, ganzzahlig seit 0.9).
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
 * Farben, geaenderter Ausschnitt) zuruecksetzen, weil der
 * neue GState nichts vom vorigen weiss. */
void _pascal PuzzleDrawReset(PuzzleDraw *drawP, GStateHandle gs)
{
    drawP->gs = gs;
    drawP->clipDepth = 0;
    drawP->drawing = false;
    drawP->dirtyValid = false;
    drawP->lastFontSize = 0;
    drawP->lastColour[0] = drawP->lastColour[1] = drawP->lastColour[2] = -1;
}

/* ------------------------------------------------------------------
 * Diagnose-Marken 5c bis 5f (nur Diagnose-Fassung, 0.8).
 *
 * Johannes' Diagnose-Fifteen (0.7) fror bei "Diag 5: erstes
 * Zeichnen" mit weisser Spielflaeche ein. Die Marken 5a/5b
 * setzt puzzle.goc rund um das Einpassen; 5c/5d (vor/nach dem
 * ersten Polygon bzw. Kreis), 5e (vor dem ersten Text) und 5f
 * (nach dem letzten Text, am Ende des Zeichenlaufs) muessen
 * hier in der Zeichenroutine entstehen, weil nur sie weiss,
 * wann das erste Polygon und der erste Text wirklich kommen.
 * Der Rueckruf zeigt die Marke sofort in der Statuszeile und
 * haelt kurz inne (DiagMark in puzzle.goc, VUM_NOW plus kurze
 * Pause), damit ein Screenshot nach einem Einfrieren die
 * letzte erreichte Marke zeigt. Aufgerufen wird ueber
 * dieselbe Bruecke wie alle Rueckrufe in beweglichen Code
 * (ProcCallFixedOrMovable, siehe geos/calls.h); ein roher
 * Funktionszeiger-Aufruf waere auf GEOS nicht sicher.
 * In der normalen Fassung ist diagHook immer 0 und
 * diagArmed immer falsch, dann passiert hier nichts.
 * ------------------------------------------------------------------ */
#define DIAG_MARK_5C 3
#define DIAG_MARK_5D 4
#define DIAG_MARK_5E 5
#define DIAG_MARK_5F 6

void _pascal PuzzleDrawDiagArm(PuzzleDraw *drawP, void *hook)
{
    drawP->diagHook = hook;
    drawP->diagArmed = 1;
    drawP->diagPolySeen = 0;
    drawP->diagTextSeen = 0;
}

void _pascal PuzzleDrawDiagDisarm(PuzzleDraw *drawP)
{
    drawP->diagArmed = 0;
    drawP->diagHook = (void *)0;
}

static void diag_mark(PuzzleDraw *drawP, int mark)
{
    if (drawP->diagArmed && drawP->diagHook)
        C_CALLBACK(void, drawP->diagHook, mark);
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
    /* Marke 5f: Der ganze Zeichenlauf ist durch, also auch
     * die letzte Kachel und der letzte Text. Danach kommen
     * nur noch Aufraeumen und Marke 6 in puzzle.goc. */
    if (drawP->diagArmed && drawP->diagTextSeen) {
        /* Erst Marke zeigen, dann abschalten: diag_mark
         * prueft diagArmed selbst, andersherum kaeme 5f
         * nie an (im Diagnose-Test aufgefallen). */
        diag_mark(drawP, DIAG_MARK_5F);
        drawP->diagArmed = 0;
    }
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
 * (fonttype) wird ignoriert, es gelten die Systemschriften
 * unten (Berkeley, gross University). Ausrichtung
 * links/mitte/rechts ueber die gemessene Textbreite,
 * senkrecht ueber die Grundlinie. Farbe ist Ziel 2 in
 * colour(). */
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
    /* Marke 5e steht vor dem ersten Text, also auch vor dem
     * Setzen der Schrift: Friert es hier ein, ist es der
     * Text-/Schriftpfad, nicht mehr Polygon oder Kreis. */
    if (drawP->diagArmed && !drawP->diagTextSeen) {
        drawP->diagTextSeen = 1;
        diag_mark(drawP, DIAG_MARK_5E);
    }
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

/* ------------------------------------------------------------------
 * Polygone und Kreise selbst rasterisieren (0.8).
 *
 * Warum: Johannes' Diagnose-Fifteen (0.7) fror bei ihm bei
 * "Diag 5: erstes Zeichnen" mit weisser Spielflaeche ein, ohne
 * Fehlercode. Das Audit danach zeigte eine perfekte Trennung:
 * Alle zehn bei ihm fehlerhaften Spiele (Fifteen, Bridges,
 * Cube, Galaxies, Mines, Loopy, Pearl, Black Box, Untangle,
 * Net) rufen beim allerersten Bild draw_polygon und/oder
 * draw_circle auf; alle vier laufenden (Dominosa, Filling,
 * Flip, Solo) zeichnen beim ersten Bild nur Rechtecke, Linien
 * und Text. Schrift und Kachelgroesse trennen nicht (beide
 * Gruppen nutzen University 24, fuenf fehlerhafte Spiele
 * zeichnen erstbildlich gar keinen Text). Verdacht ist also
 * der Polygon-/Ellipsen-Pfad des Grafiksystems auf seinem
 * GLOBALPC (Video-Treiber/ISUI), unter Verschiebung,
 * Clip-Rechteck, Dither-Farbabbildung und runden Linienenden
 * aus geos_start_draw. Bewiesen ist das nicht: In Basebox
 * liess sich das Einfrieren unter keiner Bedingung
 * nachstellen (1280x1024 ISUI 64K, 545x465, maximiert,
 * 1/2/4 MB, Motif, 256 Farben und TrueColor).
 *
 * Darum zeichnet 0.8 Polygone und Kreise nur noch mit den
 * beiden Primitiven, die auf seinem System nachweislich
 * laufen: gefuellte Rechtecke und Linien. Die Treiber-
 * Aufrufe fuer Polygon- und Ellipsen-Fuellung/-Umriss kommen
 * im Code nicht mehr vor. Verschiebung und Clip bleiben
 * unveraendert im GState (geos_start_draw/geos_clip), Farben
 * kommen weiter ueber colour(), Linienbreite und -stil
 * gelten fuer den Umriss wie bisher.
 *
 * Wie die Fuellung geht (Scanline, Zeile fuer Zeile):
 * Fuer jede Bildzeile y im Hoehenbereich des Polygons wird
 * gesammelt, wo die Polygonkanten diese Zeile schneiden.
 * Eine Kante von (x1,y1) nach (x2,y2) zaehlt fuer die Zeilen
 * ab ihrem oberen bis vor ihren unteren Endpunkt
 * (halb-offen: obere Zeile ja, untere nein). So zaehlt ein
 * gemeinsamer Eckpunkt zweier Kanten nie doppelt, und ein
 * Rechteck-Polygon fuellt genau seine Hoehe in Zeilen.
 * Die Schnitt-x-Werte werden der Groesse nach sortiert und
 * paarweise verbunden: 1. mit 2., 3. mit 4. und so weiter.
 * Das ist die Even-Odd-Regel (wie vorher ODD_EVEN):
 * Selbstueberschneidende Polygone bleiben an den Stellen
 * leer, die eine gerade Anzahl von Kanten kreuzen muss.
 * Jeder Streifen wird als ein gefuelltes Rechteck von einer
 * Zeile Hoehe gezeichnet, vom linken Schnitt bis vor den
 * rechten (rechte Kante gehoert dem Umriss bzw. der
 * Nachbarflaeche, so gibt es keine doppelt gemalten
 * Nahtpixel); eine einzelne Spitze (links gleich rechts)
 * bekommt ein Pixel, damit sie nicht verschwindet.
 * Schnittpunkte werden in 32-Bit (long) gerechnet und
 * gerundet; alle Koordinaten werden vorher auf einen
 * grosszuegigen Bereich geklemmt, damit kein Produkt in
 * 16 Bit ueberlaeuft. Alle Schleifen sind durch
 * Hoehenbereich, Punktzahl und eine feste Obergrenze fuer
 * Schnittpunkte begrenzt.
 * ------------------------------------------------------------------ */
#define RASTER_COORD_LIMIT 4096
#define RASTER_MAX_POINTS 512
#define RASTER_MAX_CUTS 128

static int raster_clamp(int v)
{
    if (v < -RASTER_COORD_LIMIT)
        return -RASTER_COORD_LIMIT;
    if (v > RASTER_COORD_LIMIT)
        return RASTER_COORD_LIMIT;
    return v;
}

/* Gefuelltes Polygon als Rechteck-Streifen (siehe oben).
 * Die Flaechenfarbe muss schon gesetzt sein. */
static void raster_fill_polygon(PuzzleDraw *drawP, const int *coordsP,
                                int npoints)
{
    /* Fester Puffer statt Speicheranforderung: kein fatal()
     * bei Speichermangel mitten im Zeichnen. Zeichnen laeuft
     * nie verschachtelt (Guard in puzzle.goc), der Puffer
     * wird also nie von zwei Laeufen gleichzeitig benutzt. */
    static int cuts[RASTER_MAX_CUTS];
    int i, j, y, ymin, ymax, ncuts, x1, y1, x2, y2, left, right;

    if (npoints < 3)
        return;
    if (npoints > RASTER_MAX_POINTS)
        npoints = RASTER_MAX_POINTS;
    ymin = RASTER_COORD_LIMIT;
    ymax = -RASTER_COORD_LIMIT;
    for (i = 0; i < npoints; ++i) {
        y = raster_clamp(coordsP[2 * i + 1]);
        if (y < ymin)
            ymin = y;
        if (y > ymax)
            ymax = y;
    }
    /* Zeile fuer Zeile von oben nach unten. Die unterste
     * Zeile (ymax) bleibt frei: Sie ist die untere Kante,
     * die der Umriss zieht (halb-offene Regel oben). */
    for (y = ymin; y < ymax; ++y) {
        ncuts = 0;
        for (i = 0; i < npoints; ++i) {
            j = (i + 1 == npoints) ? 0 : i + 1;
            x1 = raster_clamp(coordsP[2 * i]);
            y1 = raster_clamp(coordsP[2 * i + 1]);
            x2 = raster_clamp(coordsP[2 * j]);
            y2 = raster_clamp(coordsP[2 * j + 1]);
            if (y1 == y2)
                continue;   /* waagerechte Kante schneidet nie */
            /* Kante nur fuer Zeilen ab oberem, vor unterem Ende. */
            if (!((y1 <= y && y < y2) || (y2 <= y && y < y1)))
                continue;
            if (ncuts >= RASTER_MAX_CUTS)
                break;
            /* Schnitt-x auf dieser Zeile, in long gerechnet
             * (dx und dy sind je hoechstens 8192, das Produkt
             * bleibt weit unter der 32-Bit-Grenze) und auf
             * ganze Pixel gerundet, auch bei negativem dx:
             * Erst den Zaehler um den halben Nenner verschieben,
             * Vorzeichen von Zaehler und Nenner beachten. */
            {
                long num = (long)(x2 - x1) * (long)(y - y1);
                long den = (long)(y2 - y1);
                long off;
                if ((num < 0) == (den < 0))
                    off = (num + den / 2) / den;
                else
                    off = (num - den / 2) / den;
                cuts[ncuts++] = raster_clamp(x1 + (int)off);
            }
        }
        /* Schnittpunkte aufsteigend sortieren (Einfuege-
         * Sortierung; es sind je Zeile nur wenige). */
        for (i = 1; i < ncuts; ++i) {
            int v = cuts[i];
            for (j = i - 1; j >= 0 && cuts[j] > v; --j)
                cuts[j + 1] = cuts[j];
            cuts[j + 1] = v;
        }
        /* Paarweise verbinden (Even-Odd): Streifen vom linken
         * Schnitt bis vor den rechten; Spitze = ein Pixel. */
        for (i = 0; i + 1 < ncuts; i += 2) {
            left = cuts[i];
            right = cuts[i + 1];
            if (right > left)
                GrFillRect(drawP->gs, left, y, right, y + 1);
            else
                GrFillRect(drawP->gs, left, y, left + 1, y + 1);
        }
    }
}

/* Polygon: erst fuellen (gerade/ungerade Regel), dann
 * Umriss, jeweils nur wenn die Farbnummer nicht -1 ist.
 * Seit 0.8 selbst rasterisiert statt ueber den Treiber
 * (siehe den grossen Kommentar oben). */
static void geos_polygon(drawing *dr, const int *coordsP, int npoints,
                         int fillcolour, int outlinecolour)
{
    PuzzleDraw *drawP;
    int i, j;

    drawP = context(dr);
    if (!drawP->gs || npoints <= 0)
        return;
    /* Marken 5c/5d: vor und nach dem ersten Polygon (bzw.
     * Kreis, siehe geos_circle). Friert es dazwischen ein,
     * steht 5c im Screenshot und der Verdacht ist bewiesen;
     * kommt 5d, war das erste Polygon unschuldig. */
    if (drawP->diagArmed && !drawP->diagPolySeen) {
        drawP->diagPolySeen = 1;
        diag_mark(drawP, DIAG_MARK_5C);
        if (fillcolour >= 0 && npoints >= 3) {
            colour(drawP, fillcolour, 0);
            raster_fill_polygon(drawP, coordsP, npoints);
        }
        if (outlinecolour >= 0) {
            colour(drawP, outlinecolour, 1);
            for (i = 0; i < npoints; ++i) {
                j = (i + 1 == npoints) ? 0 : i + 1;
                GrDrawLine(drawP->gs,
                           raster_clamp(coordsP[2 * i]),
                           raster_clamp(coordsP[2 * i + 1]),
                           raster_clamp(coordsP[2 * j]),
                           raster_clamp(coordsP[2 * j + 1]));
            }
        }
        diag_mark(drawP, DIAG_MARK_5D);
        return;
    }
    if (fillcolour >= 0 && npoints >= 3) {
        colour(drawP, fillcolour, 0);
        raster_fill_polygon(drawP, coordsP, npoints);
    }
    /* Umriss als Linienzug Kante fuer Kante, geschlossen
     * vom letzten Punkt zurueck zum ersten. Linien laufen
     * auf Johannes' System nachweislich (alle laufenden
     * Spiele zeichnen welche), Polygon-Umriss des Treibers
     * wird nicht mehr benutzt. */
    if (outlinecolour >= 0) {
        colour(drawP, outlinecolour, 1);
        for (i = 0; i < npoints; ++i) {
            j = (i + 1 == npoints) ? 0 : i + 1;
            GrDrawLine(drawP->gs,
                       raster_clamp(coordsP[2 * i]),
                       raster_clamp(coordsP[2 * i + 1]),
                       raster_clamp(coordsP[2 * j]),
                       raster_clamp(coordsP[2 * j + 1]));
        }
    }
}

/* Wurzel aus einer nichtnegativen 32-Bit-Zahl, abgerundet.
 * Newton-Verfahren mit begrenzter Schrittzahl; der Startwert
 * ist der Radius selbst, also konvergiert es in wenigen
 * Schritten von oben gegen die Wurzel. */
static int raster_isqrt(long v)
{
    long r, next;
    int i;

    if (v <= 0)
        return 0;
    r = v;
    if (r > 8192L)
        r = 8192L;
    for (i = 0; i < 24; ++i) {
        next = (r + v / r) / 2;
        if (next >= r)
            break;
        r = next;
    }
    while ((r + 1) * (r + 1) <= v)
        ++r;
    while (r * r > v)
        --r;
    return (int)r;
}

/* Kreis: Fuellung zeilenweise, Umriss als Liniensegmente
 * (0.8, siehe oben); beides wie beim Polygon getrennt
 * abschaltbar. Radius 0 ergibt einen Punkt. */
static void geos_circle(drawing *dr, int cx, int cy, int radius,
                        int fillcolour, int outlinecolour)
{
    PuzzleDraw *drawP;
    int dy, half, prevX, prevY, firstX, firstY, x, y, steps, i;
    int diagFirst;

    drawP = context(dr);
    if (!drawP->gs || radius < 0)
        return;
    cx = raster_clamp(cx);
    cy = raster_clamp(cy);
    if (radius > RASTER_COORD_LIMIT)
        radius = RASTER_COORD_LIMIT;
    /* Marken 5c/5d wie beim Polygon: Ein Kreis kann das
     * erste verdächtige Primitiv sein (Bridges, Loopy,
     * Pearl, Untangle zeichnen zuerst Kreise). */
    diagFirst = 0;
    if (drawP->diagArmed && !drawP->diagPolySeen) {
        drawP->diagPolySeen = 1;
        diagFirst = 1;
        diag_mark(drawP, DIAG_MARK_5C);
    }
    if (radius == 0) {
        /* Punkt: ein Pixel in Fuell- bzw. Umrissfarbe. */
        if (fillcolour >= 0) {
            colour(drawP, fillcolour, 0);
            GrFillRect(drawP->gs, cx, cy, cx + 1, cy + 1);
        } else if (outlinecolour >= 0) {
            colour(drawP, outlinecolour, 1);
            GrDrawLine(drawP->gs, cx, cy, cx, cy);
        }
        if (diagFirst)
            diag_mark(drawP, DIAG_MARK_5D);
        return;
    }
    /* Fuellung zeilenweise wie beim Polygon: Fuer jede Zeile
     * im Abstand dy von der Mitte ist die halbe Breite die
     * Wurzel aus r*r - dy*dy (Kreisgleichung), gerechnet in
     * long (r ist hoechstens 4096, r*r passt in 32 Bit).
     * Der Streifen reicht von cx-half bis vor cx+half+1,
     * damit die Zeile symmetrisch um die Mitte liegt und
     * der Kreis insgesamt 2*r+1 Pixel breit und hoch wird,
     * wie die fruehere Ellipsen-Fuellung von cx-r bis cx+r. */
    if (fillcolour >= 0) {
        colour(drawP, fillcolour, 0);
        for (dy = -radius; dy <= radius; ++dy) {
            half = raster_isqrt((long)radius * radius -
                                (long)dy * dy);
            GrFillRect(drawP->gs, cx - half, cy + dy,
                       cx + half + 1, cy + dy + 1);
        }
    }
    /* Umriss als Liniensegmente rund um den Kreis: Die Zahl
     * der Segmente waechst mit dem Radius (etwa alle 6 Grad
     * bei grossen Kreisen, mindestens 12), begrenzt auf 72,
     * damit die Schleife auch bei Riesenradien endet. Die
     * Punkte kommen aus einer festen Sinus-Tabelle fuer den
     * ersten Quadranten (Werte mal 1000), die anderen drei
     * Quadranten entstehen durch Spiegeln; so braucht der
     * Umriss keine Gleitkomma-Rechnung. */
    if (outlinecolour >= 0) {
        static const short sinTab[19] = {
            0, 87, 174, 259, 342, 423, 500, 574, 643, 707,
            766, 819, 866, 906, 940, 966, 985, 996, 1000
        };
        colour(drawP, outlinecolour, 1);
        steps = radius / 2;
        if (steps < 12)
            steps = 12;
        if (steps > 72)
            steps = 72;
        /* steps durch 4 teilbar machen (Quadranten). */
        steps = (steps + 3) / 4 * 4;
        prevX = firstX = cx + radius;
        prevY = firstY = cy;
        for (i = 1; i <= steps; ++i) {
            int quad = (i * 4) / steps;      /* 0..3, am Ende 4 */
            int within = i - quad * (steps / 4);
            int idx = (within * 18) / (steps / 4);
            int s = sinTab[idx];
            int c = sinTab[18 - idx];
            int dx, ddy;
            if (quad == 0)      { dx = c;  ddy = s; }
            else if (quad == 1) { dx = -s; ddy = c; }
            else if (quad == 2) { dx = -c; ddy = -s; }
            else                { dx = s;  ddy = -c; }
            /* Gerundet auf ganze Pixel (Vorzeichen beachten). */
            /* long-Rechnung: Radius mal Tabellenwert (bis
             * 4096 mal 1000) wuerde 16 Bit sprengen. */
            x = cx + (int)(dx >= 0 ? ((long)radius * dx + 500) / 1000
                                   : -(((long)radius * -dx + 500) / 1000));
            y = cy + (int)(ddy >= 0 ? ((long)radius * ddy + 500) / 1000
                                    : -(((long)radius * -ddy + 500) / 1000));
            if (i == steps) {
                x = firstX;
                y = firstY;
            }
            GrDrawLine(drawP->gs, prevX, prevY, x, y);
            prevX = x;
            prevY = y;
        }
    }
    if (diagFirst)
        diag_mark(drawP, DIAG_MARK_5D);
}

/* Geaenderten Ausschnitt merken (0.10): Die Engines rufen
 * draw_update fuer jede geaenderte Kachel auf. Frueher war
 * das hier ein Leerlauf, weil direkt auf den Bildschirm
 * gezeichnet wurde - sichtbar als mehrfaches Aufbauen und
 * Flackern (Johannes, 20. Dezember 2026). Jetzt zeichnet
 * das Frontend in einen Bildpuffer und gibt danach nur die
 * hier gesammelte Vereinigung aller Ausschnitte eines
 * Zeichenlaufs in einem Stueck aus. */
static void geos_update(drawing *dr, int x, int y, int width, int height)
{
    PuzzleDraw *drawP;

    drawP = context(dr);
    if (width <= 0 || height <= 0)
        return;
    if (!drawP->dirtyValid) {
        drawP->dirtyX = x;
        drawP->dirtyY = y;
        drawP->dirtyR = x + width;
        drawP->dirtyB = y + height;
        drawP->dirtyValid = true;
        return;
    }
    if (x < drawP->dirtyX)
        drawP->dirtyX = x;
    if (y < drawP->dirtyY)
        drawP->dirtyY = y;
    if (x + width > drawP->dirtyR)
        drawP->dirtyR = x + width;
    if (y + height > drawP->dirtyB)
        drawP->dirtyB = y + height;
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
 * gemalt wird. Der Mauszeiger wird ueber die
 * Kernel-Funktion versteckt, damit er nicht im Bild
 * landet, und in jedem Weg wieder gezeigt. Jede Kachel
 * wird auf das Spielfeld beschnitten; was ganz ausserhalb
 * liegt, bleibt leer. Alte Bitmaps derselben Kachel werden
 * vorher freigegeben; kein Speicher fuer eine Kachel
 * laesst sie leer statt fatal zu enden (Haertung 0.5). */
static void geos_blitter_save(drawing *dr, blitter *blP, int x, int y)
{
    PuzzleDraw *drawP;
    BlitTile *tileP;
    int row, col, i, sx, sy, right, bottom;
    XYSize copied;
    byte previousFlags;

    drawP = context(dr);
    if (!drawP->gs)
        return;
    /* 0.6: Zeiger ueber die Kernelfunktion verstecken statt
     * direkt in die Video-Treiber-Strategie zu springen. Der
     * direkte Sprung (ES:BX, DI=Operation) haengt am genauen
     * Treiber; auf Johannes' GLOBALPC zeigten sich bei Cube
     * Grafikstreifen und Einfrieren. ImSetPtrFlags ist der
     * vorgesehene Weg und stellt den alten Zustand wieder her. */
    previousFlags = PuzzleDrawHidePointer();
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
                /* Haertung 0.5: Kein Speicher fuer die Zieh-
                 * Momentaufnahme ist kein Grund, das Programm
                 * zu beenden. Die Kachel bleibt leer, das
                 * Spielfeld zeichnet sich danach neu. */
                continue;
            }
        }
    }
    PuzzleDrawRestorePointer(previousFlags);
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
            continue;       /* Kachel nicht sperrbar: ueberspringen */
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
