/* Host-side integration checks; this is not a native GEOS emulator test. */
#include <assert.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "puzzles.h"

struct frontend {
    int colours, width, height, clip_depth, drawing;
    unsigned long primitives, updates;
    bool timer;
};
struct blitter { int width, height; bool saved; };
static size_t live_bytes, peak_bytes, max_block, blocks, peak_blocks;
typedef struct allocation { size_t size; } allocation;

/* Measure the engine's actual allocation pressure on the host. The GEOS
 * target uses its separate native allocator, never these libc calls. */
void *smalloc(size_t n)
{
    allocation *p;
    if (!n) return NULL;
    assert(n < (size_t)-1 - sizeof(*p));
    p = malloc(sizeof(*p) + n);
    if (!p) fatal("host allocation failed");
    p->size = n;
    live_bytes += n;
    if (live_bytes > peak_bytes) peak_bytes = live_bytes;
    if (n > max_block) max_block = n;
    if (++blocks > peak_blocks) peak_blocks = blocks;
    return p + 1;
}
void sfree(void *v)
{
    allocation *p;
    if (!v) return;
    p = (allocation *)v - 1;
    assert(live_bytes >= p->size && blocks);
    live_bytes -= p->size;
    --blocks;
    free(p);
}
void *srealloc(void *p, size_t n)
{
    allocation *old;
    void *q;
    if (!n) { sfree(p); return NULL; }
    q = smalloc(n);
    if (p) {
        old = (allocation *)p - 1;
        memcpy(q, p, old->size < n ? old->size : n);
        sfree(p);
    }
    return q;
}
char *dupstr(const char *s)
{
    char *p = smalloc(strlen(s) + 1);
    strcpy(p, s);
    return p;
}
void fatal(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    exit(2);
}
void frontend_default_colour(frontend *fe, float *out)
{
    (void)fe;
    out[0] = out[1] = out[2] = 0.8F;
}
void get_random_seed(void **seed, int *size)
{
    *seed = dupstr("PCGEOS deterministic engine test");
    *size = (int)strlen(*seed);
}
void activate_timer(frontend *fe) { fe->timer = true; }
void deactivate_timer(frontend *fe) { fe->timer = false; }
static frontend *context(drawing *dr) { return dr->handle; }
static void colour(drawing *dr, int c)
{
    frontend *fe = context(dr);
    assert(c >= 0 && c < fe->colours);
    ++fe->primitives;
}
static void coordinate(int x, int y)
{
    /* Native graphics use signed 16-bit coordinates. Some legitimate
     * offscreen pieces extend outside the board and are then clipped. */
    assert(x >= -32768 && x <= 32767);
    assert(y >= -32768 && y <= 32767);
}
static void text(drawing *dr, int x, int y, int font, int size,
                 int align, int c, const char *s)
{
    (void)font; (void)align;
    colour(dr, c); coordinate(x, y);
    assert(size > 0 && size < 32768 && s);
}
static void check_rect(drawing *dr, int x, int y, int w, int h, int c)
{
    colour(dr, c); coordinate(x, y);
    assert(w >= 0 && h >= 0);
    coordinate(x + w, y + h);
}
static void line(drawing *dr, int x1, int y1, int x2, int y2, int c)
{
    colour(dr, c); coordinate(x1, y1); coordinate(x2, y2);
}
static void polygon(drawing *dr, const int *xy, int n, int fill, int outline)
{
    int i;
    if (fill >= 0) colour(dr, fill);
    if (outline >= 0) colour(dr, outline);
    assert(n > 0 && xy);
    for (i = 0; i < n; ++i) coordinate(xy[2*i], xy[2*i+1]);
}
static void circle(drawing *dr, int x, int y, int r, int fill, int outline)
{
    if (fill >= 0) colour(dr, fill);
    if (outline >= 0) colour(dr, outline);
    coordinate(x-r, y-r); coordinate(x+r, y+r);
    assert(r >= 0);
}
static void thick(drawing *dr, float width, float x1, float y1,
                  float x2, float y2, int c)
{
    colour(dr, c);
    assert(isfinite(width) && width >= 0);
    assert(isfinite(x1) && isfinite(y1) && isfinite(x2) && isfinite(y2));
    coordinate((int)x1, (int)y1); coordinate((int)x2, (int)y2);
}
static void update(drawing *dr, int x, int y, int w, int h)
{
    frontend *fe = context(dr);
    coordinate(x, y); assert(w >= 0 && h >= 0);
    ++fe->updates;
}
static void set_clip(drawing *dr, int x, int y, int w, int h)
{
    frontend *fe = context(dr);
    coordinate(x, y); assert(w >= 0 && h >= 0);
    assert(fe->clip_depth == 0);
    ++fe->clip_depth;
}
static void clear_clip(drawing *dr)
{
    frontend *fe = context(dr);
    assert(fe->clip_depth == 1);
    --fe->clip_depth;
}
static void start(drawing *dr)
{
    frontend *fe = context(dr);
    assert(!fe->drawing && !fe->clip_depth);
    fe->drawing = 1;
}
static void end(drawing *dr)
{
    frontend *fe = context(dr);
    assert(fe->drawing && !fe->clip_depth);
    fe->drawing = 0;
}
static void status(drawing *dr, const char *s)
{
    (void)dr; assert(s);
}
static blitter *new_blitter(drawing *dr, int w, int h)
{
    blitter *b = snew(blitter);
    (void)dr;
    assert(w > 0 && h > 0);
    b->width = w; b->height = h; b->saved = false;
    return b;
}
static void free_blitter(drawing *dr, blitter *b) { (void)dr; sfree(b); }
static void save_blitter(drawing *dr, blitter *b, int x, int y)
{
    (void)dr; coordinate(x, y); b->saved = true;
}
static void load_blitter(drawing *dr, blitter *b, int x, int y)
{
    (void)dr; coordinate(x, y); assert(b->saved);
}
static const drawing_api api = {
    1, text, check_rect, line, polygon, circle, update, set_clip, clear_clip,
    start, end, status, new_blitter, free_blitter, save_blitter, load_blitter,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, thick
};

#define GAME(x) &x,
static const game *const games[] = {
#include "generated-games.h"
};
#undef GAME

struct buffer { char *data; size_t used, pos; };
static void write_buffer(void *v, const void *data, int n)
{
    struct buffer *b = v;
    assert(n >= 0);
    b->data = realloc(b->data, b->used + (size_t)n);
    assert(b->data || !n);
    memcpy(b->data + b->used, data, (size_t)n);
    b->used += (size_t)n;
}
static bool read_buffer(void *v, void *data, int n)
{
    struct buffer *b = v;
    if (n < 0 || (size_t)n > b->used - b->pos) return false;
    memcpy(data, b->data + b->pos, (size_t)n);
    b->pos += (size_t)n;
    return true;
}
static bool read_file(void *v, void *data, int n)
{
    return n >= 0 && fread(data, 1, (size_t)n, v) == (size_t)n;
}
static void roundtrip(midend *me, frontend *fe, const game *g)
{
    midend *copy;
    struct buffer a = { NULL, 0, 0 }, b = { NULL, 0, 0 };
    const char *err;
    midend_serialise(me, write_buffer, &a);
    copy = midend_new(fe, g, &api, fe);
    err = midend_deserialise(copy, read_buffer, &a);
    if (err) fatal("deserialise: %s", err);
    midend_serialise(copy, write_buffer, &b);
    assert(a.used == b.used && !memcmp(a.data, b.data, a.used));
    midend_free(copy);
    free(a.data); free(b.data);
}
static void resize(midend *me, frontend *fe, int width, int height,
                   int *actual_w, int *actual_h)
{
    int w = width, h = height;
    midend_size(me, &w, &h, true, 1.0);
    assert(w > 0 && h > 0 && w <= width && h <= height);
    fe->width = w; fe->height = h;
    midend_force_redraw(me);
    assert(fe->primitives && fe->updates);
    *actual_w = w; *actual_h = h;
}
static int preset_leaves, preset_duplicates, preset_depth;
static const char **leaf_names;
static void inspect_presets(struct preset_menu *menu, int depth)
{
    int i, j;
    if (depth > preset_depth) preset_depth = depth;
    for (i = 0; i < menu->n_entries; ++i) {
        if (menu->entries[i].submenu) {
            inspect_presets(menu->entries[i].submenu, depth + 1);
        } else {
            for (j = 0; j < preset_leaves; ++j) {
                if (!strcmp(leaf_names[j], menu->entries[i].title)) {
                    ++preset_duplicates;
                    break;
                }
            }
            leaf_names = realloc(leaf_names, (preset_leaves + 1) * sizeof(*leaf_names));
            assert(leaf_names);
            leaf_names[preset_leaves++] = menu->entries[i].title;
        }
    }
}
int main(int argc, char **argv)
{
    const game *g = NULL;
    const char *err;
    const char *keys = "1234567890abcdef ";
    char filename[256];
    frontend fe;
    midend *me;
    FILE *fp;
    float *colours;
    int i, j, sw, sh, lw, lh, w, h, undos = 0, redos = 0, id_limit;
    unsigned long original_primitives;
    bool generate;
    game_params *invalid_params;
    size_t retained_bytes, retained_blocks;
    struct corner_layout { void *next; int dx, dy; float dist2; };
    if (argc < 3 || argc > 4) fatal("usage: engine-check NAME UPSTREAM [generate|presets]");
    generate = argc == 4;
    for (i = 0; i < (int)lenof(games); ++i) {
        if (!strcmp(games[i]->htmlhelp_topic, argv[1])) g = games[i];
    }
    if (!g) fatal("unknown game: %s", argv[1]);
    if (!strcmp(argv[1], "solo")) {
        invalid_params = g->default_params();
        g->decode_params(invalid_params, "3x0");
        assert(g->validate_params(invalid_params, true));
        g->decode_params(invalid_params, "255x255");
        assert(g->validate_params(invalid_params, true));
        g->free_params(invalid_params);
    }
    assert(strlen(argv[2]) + strlen(argv[1]) + 14 < sizeof(filename));
    sprintf(filename, "%s/icons/%s.sav", argv[2], argv[1]);
    memset(&fe, 0, sizeof(fe));
    me = midend_new(&fe, g, &api, &fe);
    if (argc == 4 && !strcmp(argv[3], "presets")) {
        inspect_presets(midend_get_presets(me, &id_limit), 0);
        printf("%s\t%d\t%d\t%d\t%d\n", argv[1], preset_leaves, id_limit, preset_duplicates, preset_depth);
        free(leaf_names);
        midend_free(me);
        return 0;
    }
    if (generate) {
        midend_new_game(me);
    } else {
        fp = fopen(filename, "rb");
        if (!fp) fatal("missing fixture: %s", filename);
        err = midend_deserialise(me, read_file, fp);
        fclose(fp);
        if (err) fatal("fixture %s: %s", filename, err);
    }
    colours = midend_colours(me, &fe.colours);
    assert(fe.colours > 0 && colours);
    for (i = 0; i < fe.colours * 3; ++i) assert(isfinite(colours[i]));
    sfree(colours);
    roundtrip(me, &fe, g);
    resize(me, &fe, 320, 200, &sw, &sh);
    resize(me, &fe, 1280, 800, &lw, &lh);
    assert(lw > sw && lh > sh);
    resize(me, &fe, 240, 180, &w, &h);
    assert(w <= sw && h <= sh);
    resize(me, &fe, 640, 400, &w, &h);
    original_primitives = fe.primitives;
    for (i = 0; i < 4; ++i) {
        midend_process_key(me, 0, 0, CURSOR_UP + i);
        midend_process_key(me, 0, 0, CURSOR_SELECT);
    }
    for (i = 0; keys[i]; ++i) midend_process_key(me, 0, 0, keys[i]);
    for (i = 1; i <= 4; ++i) {
        for (j = 1; j <= 4; ++j) {
            midend_process_key(me, w*i/5, h*j/5, LEFT_BUTTON);
            midend_process_key(me, w*i/5+3, h*j/5+3, LEFT_DRAG);
            midend_process_key(me, w*i/5+3, h*j/5+3, LEFT_RELEASE);
            midend_process_key(me, w*i/5, h*j/5, RIGHT_BUTTON);
            midend_process_key(me, w*i/5, h*j/5, RIGHT_RELEASE);
            midend_timer(me, 0.1F);
        }
    }
    roundtrip(me, &fe, g);
    midend_stop_anim(me);
    while (midend_can_undo(me)) {
        midend_process_key(me, 0, 0, UI_UNDO);
        midend_stop_anim(me);
        assert(++undos < 10000);
    }
    while (midend_can_redo(me)) {
        midend_process_key(me, 0, 0, UI_REDO);
        midend_stop_anim(me);
        assert(++redos < 10000);
    }
    assert(redos >= undos);
    midend_restart_game(me);
    midend_stop_anim(me);
    midend_force_redraw(me);
    roundtrip(me, &fe, g);
    assert(fe.primitives > original_primitives);
    midend_free(me);
    retained_blocks = !strcmp(argv[1], "mines") ? 144 : 0;
    retained_bytes = retained_blocks * sizeof(struct corner_layout);
    if (blocks != retained_blocks || live_bytes != retained_bytes)
        fatal("%s retained %zu engine blocks (%zu bytes), expected %zu (%zu)",
              argv[1], blocks, live_bytes, retained_blocks, retained_bytes);
    if (retained_blocks) {
        me = midend_new(&fe, g, &api, &fe);
        fp = fopen(filename, "rb");
        if (!fp) {
            sprintf(filename, "%s/icons/%s.sav", argv[2], argv[1]);
            fp = fopen(filename, "rb");
        }
        assert(fp);
        err = midend_deserialise(me, read_file, fp);
        fclose(fp);
        assert(!err);
        resize(me, &fe, 320, 200, &w, &h);
        midend_free(me);
        assert(blocks == retained_blocks && live_bytes == retained_bytes);
    }
    printf("PASS %-10s mode=%s resize=%dx%d->%dx%d primitives=%lu undo=%d peak_bytes=%zu max_block=%zu peak_blocks=%zu retained_cache=%zu\n",
           argv[1], generate ? "generate" : "fixture", sw, sh, lw, lh,
           fe.primitives, undos, peak_bytes, max_block, peak_blocks, retained_bytes);
    return 0;
}
