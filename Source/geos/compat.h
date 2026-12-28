#ifndef PUZZLES_GEOS_COMPAT_H
#define PUZZLES_GEOS_COMPAT_H
/* Ersatz-Schnittstelle fuer C-Library-Teile der Engine
 * (Umsetzung in compat.c, Speicher in alloc.c). Die Makros
 * unten biegen die Namen im Engine-Code auf die eigenen
 * Fassungen um, ohne upstream anzufassen. floor und fabs
 * sind eigene Fassungen ohne Library-Aufruf (0.10, siehe
 * compat.c), ceil und round werden daraus abgeleitet;
 * sqrtf geht ueber sqrt, labs/abs sind Makros statt
 * Funktionen. */
#include <math.h>

/* Die Funktionen im Einzelnen erklaert compat.c;
 * smalloc_array/srealloc_array pruefen die 32-KB-Grenze
 * vor dem Multiplizieren. */
char *puzzles_getenv(const char *nameP);
long puzzles_strtol(const char *textP, char **endP, int base);
double puzzles_floor(double value);
double puzzles_fabs(double value);
double puzzles_ceil(double value);
double puzzles_round(double value);
double puzzles_atof(const char *textP);
int _pascal puzzles_format_number(char *textP, size_t capacity, double value);
void puzzles_qsort(void *baseP, size_t count, size_t bytes,
                   int (*compareP)(const void *, const void *));
void *smalloc_array(unsigned long count, size_t bytes);
void *srealloc_array(void *arrayP, unsigned long count, size_t bytes);

#define getenv puzzles_getenv
#define strtol puzzles_strtol
#define qsort puzzles_qsort
#define atol(text) puzzles_strtol((text), (char **)0, 10)
#define atof puzzles_atof
#define floor puzzles_floor
#define fabs puzzles_fabs
#define ceil puzzles_ceil
#define round puzzles_round
#define sqrtf(value) ((float)sqrt(value))
#define labs(value) ((value) < 0 ? -(value) : (value))
#define abs(value) ((value) < 0 ? -(value) : (value))
#endif
