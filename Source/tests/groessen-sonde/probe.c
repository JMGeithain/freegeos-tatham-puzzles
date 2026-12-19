#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>
#include "puzzles.h"
struct frontend { int dummy; };
static size_t live_bytes, peak_bytes, max_block, blocks;
typedef struct allocation { size_t size; } allocation;
void *smalloc(size_t n){ allocation *p; if(!n) return NULL; p=malloc(sizeof(*p)+n); if(!p){fprintf(stderr,"OOM\n");exit(2);} p->size=n; live_bytes+=n; if(live_bytes>peak_bytes)peak_bytes=live_bytes; if(n>max_block)max_block=n; blocks++; return p+1; }
void sfree(void *v){ allocation *p; if(!v)return; p=(allocation*)v-1; live_bytes-=p->size; blocks--; free(p); }
void *srealloc(void *p,size_t n){ void *q; allocation *old; if(!n){sfree(p);return NULL;} q=smalloc(n); if(p){old=(allocation*)p-1; memcpy(q,p,old->size<n?old->size:n); sfree(p);} return q; }
char *dupstr(const char *s){ char *p=smalloc(strlen(s)+1); strcpy(p,s); return p; }
void fatal(const char *fmt,...){ va_list ap; va_start(ap,fmt); vfprintf(stderr,fmt,ap); va_end(ap); fputc('\n',stderr); exit(2); }
void frontend_default_colour(frontend *fe,float *out){(void)fe;out[0]=out[1]=out[2]=0.8F;}
void get_random_seed(void **seed,int *size){ *seed=dupstr("probe-seed-0123456789"); *size=(int)strlen(*seed); }
void activate_timer(frontend *fe){(void)fe;}
void deactivate_timer(frontend *fe){(void)fe;}
#define GAME(x) extern const game x;
#include "generated-games.h"
#undef GAME
#define GAME(x) &x,
static const game *const games[] = {
#include "generated-games.h"
};
static frontend fe;
static void run_one(const game *g, game_params *params, const char *label, int do_solve){
    const char *err = g->validate_params(params, true);
    char *enc = g->encode_params(params, true);
    midend *me;
    struct timespec t0,t1;
    double dt;
    if (err) { printf("%s\t%s\t%s\tINVALID %s\n", g->name, label, enc, err); sfree(enc); return; }
    live_bytes=peak_bytes=max_block=blocks=0;
    clock_gettime(CLOCK_MONOTONIC,&t0);
    me = midend_new(&fe, g, NULL, NULL);
    midend_set_params(me, params);
    midend_new_game(me);
    if (do_solve && g->can_solve) { const char *e = midend_solve(me); (void)e; }
    clock_gettime(CLOCK_MONOTONIC,&t1);
    dt=(t1.tv_sec-t0.tv_sec)+(t1.tv_nsec-t0.tv_nsec)/1e9;
    printf("%s\t%s\t%s\tpeak=%zu maxblock=%zu blocks=%zu time=%.2f\n", g->name, label, enc, peak_bytes, max_block, blocks, dt);
    fflush(stdout);
    midend_free(me);
    sfree(enc);
}
static void walk(const game *g, struct preset_menu *menu, int do_solve){
    int i;
    for(i=0;i<menu->n_entries;i++){
        if(menu->entries[i].submenu) walk(g, menu->entries[i].submenu, do_solve);
        else {
            game_params *p = preset_menu_lookup_by_id(menu, menu->entries[i].id);
            /* params owned by menu; dup for safety */
            game_params *d = g->dup_params(p);
            run_one(g, d, menu->entries[i].title, do_solve);
            g->free_params(d);
        }
    }
}
int main(int argc,char**argv){
    size_t i;
    const char *want = argc>1?argv[1]:NULL;
    const char *mode = argc>2?argv[2]:"presets";
    for(i=0;i<sizeof(games)/sizeof(*games);i++){
        const game *g=games[i];
        midend *me;
        struct preset_menu *menu;
        if(want && strcmp(want,g->name) && strcmp(want,"all")) continue;
        if(!strcmp(mode,"presets")||!strcmp(mode,"solve")){
            me=midend_new(&fe,g,NULL,NULL);
            menu=midend_get_presets(me,NULL);
            walk(g,menu,!strcmp(mode,"solve"));
            midend_free(me);
        } else if(!strcmp(mode,"custom") && argc>3){
            game_params *p=g->default_params();
            g->decode_params(p, argv[3]);
            run_one(g,p,"custom", argc>4);
            g->free_params(p);
        }
    }
    return 0;
}
