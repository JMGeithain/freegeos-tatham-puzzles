/* Compare the actual native helper with the host six-digit printf oracle. */
#include <assert.h>
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../geos/compat.h"

static unsigned long checked;

static void check(double value)
{
    char actual[400], expected[80], guarded[402];
    int length;
    size_t capacity;
    double result;

    length = puzzles_format_number(actual, sizeof(actual), value);
    assert(length > 0 && (size_t)length == strlen(actual));
    assert(!strchr(actual, 'e') && !strchr(actual, 'E'));
    sprintf(expected, "%.6g", value);
    result = strtod(actual, NULL);
    if (result != strtod(expected, NULL)) {
        fprintf(stderr, "Mismatch %.17g: actual=%s expected=%s\n",
                value, actual, expected);
        abort();
    }
    for (capacity = 0; capacity <= (size_t)length + 1; capacity++) {
        memset(guarded, 0x5a, sizeof(guarded));
        if (capacity <= (size_t)length) {
            assert(puzzles_format_number(guarded+1, capacity, value) == -1);
            if (capacity) assert(!guarded[1]);
        } else {
            assert(puzzles_format_number(guarded+1, capacity, value) == length);
            assert(!strcmp(guarded+1, actual));
        }
        assert(guarded[0] == 0x5a && guarded[capacity+1] == 0x5a);
    }
    checked++;
}

int main(void)
{
    static const float cases[] = {
        0, -0.0F, 1, -1, 0.25F, 0.000001F, 1.23456F,
        123456.5F, 123457.5F, 1.234375F, 1.265625F, 156.25F,
        9.99999523162841796875F, 0.999999523162841796875F,
        FLT_MIN, FLT_MAX
    };
    union { uint32_t bits; float value; } sample;
    uint32_t state;
    unsigned i;
    char buffer[80];

    for (i = 0; i < sizeof(cases)/sizeof(*cases); i++) check(cases[i]);
    sample.bits = 1; check(sample.value); check(-sample.value);
    check(DBL_MIN); check(DBL_MAX);
    assert(puzzles_format_number(buffer, sizeof(buffer), DBL_MIN) == -1);
    assert(!buffer[0]);
    assert(puzzles_format_number(buffer, sizeof(buffer), DBL_MAX) == -1);
    assert(!buffer[0]);
    assert(puzzles_format_number(buffer, sizeof(buffer), HUGE_VAL) == -1);
    assert(!buffer[0]);
    assert(puzzles_format_number(buffer, sizeof(buffer), -HUGE_VAL) == -1);
    assert(!buffer[0]);
    sample.bits = 0x7fc00000U;
    assert(puzzles_format_number(buffer, sizeof(buffer), sample.value) == -1);
    assert(!buffer[0]);

    state = 0x6ea8d4f1U;
    for (i = 0; i < 100000; i++) {
        state = state * 1664525U + 1013904223U;
        sample.bits = state;
        if ((state & 0x7f800000U) != 0x7f800000U) check(sample.value);
    }
    printf("PASS %lu finite values match six-significant-digit printf; "
           "all output capacities guarded; nonfinite rejected\n", checked);
    return 0;
}
