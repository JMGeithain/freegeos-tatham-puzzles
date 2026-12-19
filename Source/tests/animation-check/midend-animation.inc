/* Test-only observation and explicit flash-renderer trigger. No game state flags
 * or renderer callbacks are changed. Normal gameplay never calls this helper. */
extern float _pascal AnimGameFlashProfile(game_state *state, game_ui *ui, int variant);
void _pascal AnimMidendQuery(midend *me, MenuEngineState *state)
{
    state->animTime = me->anim_time; state->animPosition = me->anim_pos;
    state->flashTime = me->flash_time; state->flashPosition = me->flash_pos;
}
float _pascal AnimMidendFlashAt(midend *me, int variant, float position)
{
    float duration;
    midend_stop_anim(me);
    /* An ordinary timed game may still have a pending epoch from comparison
     * IO. This is an explicit test trigger, so establish a fresh native epoch. */
    deactivate_timer(me->frontend);
    me->flash_time = me->flash_pos = 0.0F;
    duration = AnimGameFlashProfile(me->states[me->statepos-1].state, me->ui, variant);
    if (duration <= 0.0F) return 0.0F;
    me->flash_time = duration;
    if (position > 0.0F && position < duration) me->flash_pos = position;
    midend_redraw(me);
    midend_set_timer(me);
    return duration;
}
float _pascal AnimMidendFlash(midend *me, int variant)
{
    return AnimMidendFlashAt(me, variant, 0.0F);
}
