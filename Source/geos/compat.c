#include <geos.h>
#include <string.h>
#include <float.h>
#include <math.h>
#include "../upstream/puzzles.h"

char *puzzles_getenv(const char *nameP)
{
    (void)nameP;
    return (char *)0;
}

double puzzles_ceil(double value)
{
    return -floor(-value);
}

double puzzles_round(double value)
{
    return value < 0 ? -floor(-value + 0.5) : floor(value + 0.5);
}

double puzzles_atof(const char *textP)
{
    double value;
    double fraction;
    int negative;
    int exponent;
    int exponentNegative;

    while (*textP == ' ' || *textP == '\t') textP++;
    negative = *textP == '-';
    if (*textP == '-' || *textP == '+') textP++;
    value = 0;
    while (*textP >= '0' && *textP <= '9')
        value = value * 10 + *textP++ - '0';
    if (*textP == '.') {
        textP++;
        fraction = 0.1;
        while (*textP >= '0' && *textP <= '9') {
            value += (*textP++ - '0') * fraction;
            fraction *= 0.1;
        }
    }
    if (*textP == 'e' || *textP == 'E') {
        textP++;
        exponentNegative = *textP == '-';
        if (*textP == '-' || *textP == '+') textP++;
        exponent = 0;
        while (*textP >= '0' && *textP <= '9') {
            if (exponent < 308) exponent = exponent * 10 + *textP - '0';
            textP++;
        }
        if (exponent > 308) exponent = 308;
        while (exponent--) value = exponentNegative ? value / 10 : value * 10;
    }
    return negative ? -value : value;
}

long puzzles_strtol(const char *textP, char **endP, int base)
{
    const char *startP;
    unsigned long value;
    unsigned digit;
    int negative;

    while (*textP == ' ' || *textP == '\t') textP++;
    negative = *textP == '-';
    if (*textP == '-' || *textP == '+') textP++;
    if (!base) {
        base = 10;
        if (*textP == '0') {
            base = 8;
            if (textP[1] == 'x' || textP[1] == 'X') {
                base = 16;
                textP += 2;
            }
        }
    }
    startP = textP;
    value = 0;
    for (;;) {
        if (*textP >= '0' && *textP <= '9') digit = *textP - '0';
        else if (*textP >= 'a' && *textP <= 'z') digit = *textP - 'a' + 10;
        else if (*textP >= 'A' && *textP <= 'Z') digit = *textP - 'A' + 10;
        else break;
        if (digit >= (unsigned)base) break;
        if (value > (0x7fffffffUL - digit) / base)
            value = 0x7fffffffUL;
        else value = value * base + digit;
        textP++;
    }
    if (endP) *endP = (char *)(textP == startP ? startP : textP);
    return negative ? -(long)value : (long)value;
}

void puzzles_qsort(void *baseP, size_t count, size_t bytes,
                   int (*compareP)(const void *, const void *))
{
    char *arrayP;
    char *tempP;
    size_t gap;
    size_t i;
    size_t j;

    if (count < 2 || !bytes) return;
    arrayP = baseP;
    tempP = smalloc(bytes);
    for (gap = count / 2; gap; gap /= 2) {
        for (i = gap; i < count; i++) {
            memcpy(tempP, arrayP + i * bytes, bytes);
            j = i;
            while (j >= gap && C_CALLBACK(int, compareP, arrayP + (j - gap) * bytes, tempP) > 0) {
                memcpy(arrayP + j * bytes, arrayP + (j - gap) * bytes, bytes);
                j -= gap;
            }
            memcpy(arrayP + j * bytes, tempP, bytes);
        }
    }
    sfree(tempP);
}

void *smalloc_array(unsigned long count, size_t bytes)
{
    if (bytes && count > 32752UL / bytes)
        fatal("Puzzle array exceeds 32 KB");
    return smalloc((size_t)(count * bytes));
}

void *srealloc_array(void *arrayP, unsigned long count, size_t bytes)
{
    if (bytes && count > 32752UL / bytes)
        fatal("Puzzle array exceeds 32 KB");
    return srealloc(arrayP, (size_t)(count * bytes));
}

/* GEOS ANSI printf has no floating conversions. Keep the original six
 * significant digits, but omit exponents: parameter decoders consume only
 * digits and a decimal point. Every finite engine float fits in 80 bytes.
 * Return -1 and an empty string if a double needs more room or is not finite. */
int _pascal puzzles_format_number(char *textP, size_t capacity, double value)
{
    double normalized, power, scaled, fraction;
    unsigned long rounded;
    char digits[6];
    char *outP;
    int exponent, shift, places, significant, negative, i, length;

    if (!capacity) return -1;
    textP[0] = '\0';
    if (value != value || value > DBL_MAX || value < -DBL_MAX) return -1;
    negative = value < 0;
    if (negative) value = -value;
    if (!value) {
        if (capacity < 2) return -1;
        strcpy(textP, "0");
        return 1;
    }
    normalized = value;
    exponent = 0;
    while (normalized >= 10.0) { normalized /= 10.0; exponent++; }
    while (normalized < 1.0) { normalized *= 10.0; exponent--; }

    /* Scale the original value, not the normalized copy. This preserves
     * exact binary halfway cases such as 123456.5 when rounding to even. */
    shift = 5 - exponent;
    power = 1.0;
    if (shift >= -308 && shift <= 308) {
        for (i = 0; i < (shift < 0 ? -shift : shift); i++) power *= 10.0;
        scaled = shift < 0 ? value / power : value * power;
    } else {
        scaled = normalized * 100000.0;
    }
    rounded = (unsigned long)scaled;
    fraction = scaled - rounded;
    if (fraction > 0.5 || (fraction == 0.5 && (rounded & 1UL))) rounded++;
    if (rounded >= 1000000UL) { rounded = 100000UL; exponent++; }
    for (i = 5; i >= 0; i--) {
        digits[i] = (char)('0' + rounded % 10UL);
        rounded /= 10UL;
    }
    significant = 6;
    while (significant > 1 && digits[significant-1] == '0') significant--;
    places = exponent + 1;
    if (places <= 0) length = negative + 2 - places + significant;
    else if (places >= significant) length = negative + places;
    else length = negative + significant + 1;
    if ((size_t)length >= capacity) return -1;

    outP = textP;
    if (negative) *outP++ = '-';
    if (places <= 0) {
        *outP++ = '0'; *outP++ = '.';
        for (i = 0; i < -places; i++) *outP++ = '0';
        for (i = 0; i < significant; i++) *outP++ = digits[i];
    } else {
        for (i = 0; i < places || i < significant; i++) {
            if (i == places) *outP++ = '.';
            *outP++ = i < significant ? digits[i] : '0';
        }
    }
    *outP = '\0';
    return length;
}
