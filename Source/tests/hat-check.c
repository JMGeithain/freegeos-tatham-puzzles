/* Compare complete deterministic tiling output with the upstream baseline. */
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include "puzzles.h"
#include "hat.h"

typedef struct Check {
    uint32_t hash;
    unsigned count;
} Check;

void fatal(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    exit(1);
}

static void tile(void *context, size_t vertices, int *coords)
{
    Check *check = context;
    size_t index;
    unsigned byte;
    uint32_t value;

    assert(vertices == 14);
    check->count++;
    for (index = 0; index < vertices * 2; index++) {
        value = (uint32_t)coords[index];
        for (byte = 0; byte < 4; byte++) {
            check->hash ^= (value >> (byte * 8)) & 255;
            check->hash *= UINT32_C(16777619);
        }
    }
}

int main(void)
{
    static const int dimensions[][2] = {{3,3},{8,12},{20,20}};
    struct HatPatchParams params;
    random_state *random;
    Check check;
    char seed[32];
    unsigned sample;
    unsigned size;
    int width;
    int height;

    for (sample = 0; sample < 20; sample++) {
        sprintf(seed, "PCGEOS-hat-check-%u", sample);
        for (size = 0; size < 3; size++) {
            width = dimensions[size][0];
            height = dimensions[size][1];
            memset(&params, 0, sizeof(params));
            random = random_new(seed, strlen(seed));
            hat_tiling_randomise(&params, width, height, random);
            assert(!hat_tiling_params_invalid(&params));
            check.hash = UINT32_C(2166136261);
            check.count = 0;
            hat_tiling_generate(&params, width, height, tile, &check);
            printf("%u %dx%d %u %08lx\n", sample, width, height,
                   check.count, (unsigned long)check.hash);
            sfree(params.coords);
            random_free(random);
        }
    }
    return 0;
}
