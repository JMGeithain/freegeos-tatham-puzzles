/* Nonreturning engine failure without unwinding GEOS movable-code frames. */
/*
 * Lesehilfe: Fehlerweg der Engine. fatal() ist ihre
 * Notbremse bei Speichermangel und internen Fehlern; sie
 * kehrt nie zurueck. Weil ein Sprung aus den
 * beweglichen GEOS-Aufrufrahmen heraus den Kern
 * durcheinanderbraechte, wird hier stattdessen ordentlich
 * beendet: Meldung merken, Oberflaeche vorbereiten lassen
 * (PuzzleFatalPrepare in puzzle.goc), Benutzer
 * benachrichtigen und danach Nachrichten abarbeiten, bis
 * das System den Prozess beendet. Der gespeicherte
 * Spielstand bleibt dabei unveraendert.
 */
#include <geos.h>
#include <geode.h>
#include <object.h>
#include <thread.h>
#include <system.h>
#include "errors.h"

/* SysNotify permits at most 45 characters in either string. */
#define ERROR_TEXT_LENGTH 45

/* Einmal-Merker und Meldungstext; der zweite fatal-Aufruf
 * meldet nichts mehr, laeuft aber in dieselbe Warteschleife. */
static Boolean failed;
static char errorText[ERROR_TEXT_LENGTH + 1];

/* Ob der Fehlerweg schon laeuft; die Oberflaeche fragt
 * das vor jedem Engine-Zugriff, damit nach fatal nichts
 * mehr angefasst wird. */
Boolean _pascal PuzzleHasFailed(void)
{
    return failed;
}

/* Die gemerkte Meldung, leer vor dem ersten Fehler. In
 * diesem Stand hat die Funktion keinen Aufrufer in
 * Source/geos. */
const char *_pascal PuzzleFatalMessage(void)
{
    return errorText;
}

/* Ablauf beim ersten Aufruf: Merker setzen, Meldung auf
 * 45 Zeichen begrenzt kopieren (ohne Formatierung, siehe
 * unten), Oberflaeche stilllegen, Meldung zeigen. Danach
 * fuer immer Nachrichten aus der eigenen Warteschlange
 * abarbeiten: So laufen Abmelden, Dateischliessen und
 * Prozessende ueber die normalen GEOS-Wege, waehrend der
 * abgebrochene Engine-Aufruf auf dem Stapel liegen bleibt
 * und vom Kern mit dem Prozess entsorgt wird. */
void fatal(const char *formatP, ...)
{
    QueueHandle queueH;
    EventHandle eventH;
    word index;

    if (!failed) {
        failed = TRUE;
        if (!formatP) formatP = "The puzzle cannot continue.";
        for (index = 0; index < ERROR_TEXT_LENGTH && formatP[index]; index++) {
            errorText[index] = formatP[index];
        }
        errorText[index] = 0;
        /* ATTENTION: diagnostics retain the bounded format text rather than
         * expanding varargs. No formatter or allocation may run on OOM. */
        PuzzleFatalPrepare();
        SysNotify(SNF_CONTINUE, errorText,
                  "Unsaved moves lost; saved game is unchanged.");
    }

    /* Keep the original C and movable-resource call frames intact. A longjmp
     * would bypass the kernel's resource-unlock return frames. Native detach
     * messages dispose of the UI, close files and terminate the process; the
     * kernel then releases its remaining arenas and abandoned stack. */
    queueH = ThreadGetInfo((ThreadHandle)0, TGIT_QUEUE_HANDLE);
    for (;;) {
        eventH = QueueGetMessage(queueH);
        /* This is the exact call emitted by GOC's @dispatch eventH. */
        (void)CMessageDispatch(eventH, (MessageFlags)0, 0);
    }
}
