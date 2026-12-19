#ifndef PUZZLES_GEOS_COMPAT_H
#define PUZZLES_GEOS_COMPAT_H
#include <math.h>

char *puzzles_getenv(const char *nameP);
long puzzles_strtol(const char *textP, char **endP, int base);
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
#define ceil puzzles_ceil
#define round puzzles_round
#define sqrtf(value) ((float)sqrt(value))
#define labs(value) ((value) < 0 ? -(value) : (value))
#define abs(value) ((value) < 0 ? -(value) : (value))
#endif
