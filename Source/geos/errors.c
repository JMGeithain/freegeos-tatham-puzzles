/* Nonreturning engine failure without unwinding GEOS movable-code frames. */
#include <geos.h>
#include <geode.h>
#include <object.h>
#include <thread.h>
#include <system.h>
#include "errors.h"

/* SysNotify permits at most 45 characters in either string. */
#define ERROR_TEXT_LENGTH 45

static Boolean failed;
static char errorText[ERROR_TEXT_LENGTH + 1];

Boolean _pascal PuzzleHasFailed(void)
{
    return failed;
}

const char *_pascal PuzzleFatalMessage(void)
{
    return errorText;
}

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
