/* Reuse the host engine checks, then exercise Signpost's character move path. */
#define main lowmem_engine_main
#include "engine-check.c"
#undef main

int main(int argc, char **argv)
{
    int result;
    game_params *params;
    game_state *linked, *unlinked;

    result = lowmem_engine_main(argc, argv);
    if (!result && !strcmp(argv[1], "signpost")) {
        params = signpost.default_params();
        signpost.decode_params(params, "2x2");
        assert(!signpost.validate_desc(params, "1c2e4a3g"));
        linked = signpost.new_game(NULL, params, "1c2e4a3g");
        assert(linked);
        assert(!signpost.execute_move(linked, ""));
        assert(!signpost.execute_move(linked, "C"));
        unlinked = signpost.execute_move(linked, "C0,0");
        assert(unlinked);
        signpost.free_game(unlinked);
        unlinked = signpost.execute_move(linked, "X0,0");
        assert(unlinked);
        signpost.free_game(unlinked);
        signpost.free_game(linked);
        signpost.free_params(params);
        assert(!blocks && !live_bytes);
        puts("PASS Signpost C0,0 and X0,0 backend, empty input and complete release");
    }
    return result;
}
