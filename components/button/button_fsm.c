#include "button_fsm.h"

static inline uint32_t elapsed_ms(uint32_t now, uint32_t before)
{
    return now - before;
}

void button_fsm_init(button_fsm_t *fsm, const button_fsm_config_t *cfg)
{
    fsm->is_pressed = false;
    fsm->single_pending = false;
    fsm->second_click_armed = false;
    fsm->long_active = false;
    fsm->press_time_ms = 0;
    fsm->release_time_ms = 0;
    fsm->last_repeat_time_ms = 0;
    fsm->cfg = *cfg;
}

button_fsm_event_t button_fsm_on_press(button_fsm_t *fsm, uint32_t now_ms)
{
    if (fsm->single_pending &&
        elapsed_ms(now_ms, fsm->release_time_ms) <= fsm->cfg.double_click_gap_ms) {
        fsm->second_click_armed = true;
    } else {
        fsm->second_click_armed = false;
    }

    fsm->is_pressed = true;
    fsm->press_time_ms = now_ms;

    return BUTTON_FSM_EVENT_NONE;
}

button_fsm_event_t button_fsm_on_release(button_fsm_t *fsm, uint32_t now_ms)
{
    fsm->is_pressed = false;

    if (fsm->long_active) {
        fsm->long_active = false;
        fsm->single_pending = false;
        fsm->second_click_armed = false;
        return BUTTON_FSM_EVENT_LONG_STOP;
    }

    if (fsm->second_click_armed) {
        fsm->single_pending = false;
        fsm->second_click_armed = false;
        return BUTTON_FSM_EVENT_DOUBLE;
    }

    fsm->single_pending = true;
    fsm->release_time_ms = now_ms;

    return BUTTON_FSM_EVENT_NONE;
}

button_fsm_event_t button_fsm_process_time(button_fsm_t *fsm, uint32_t now_ms)
{
    if (fsm->is_pressed) {
        if (!fsm->long_active &&
            elapsed_ms(now_ms, fsm->press_time_ms) >= fsm->cfg.long_press_ms) {
            fsm->long_active = true;
            fsm->single_pending = false;
            fsm->second_click_armed = false;
            fsm->last_repeat_time_ms = now_ms;
            return BUTTON_FSM_EVENT_LONG_START;
        }

        if (fsm->long_active &&
            elapsed_ms(now_ms, fsm->last_repeat_time_ms) >= fsm->cfg.long_repeat_ms) {
            fsm->last_repeat_time_ms = now_ms;
            return BUTTON_FSM_EVENT_LONG_REPEAT;
        }

        return BUTTON_FSM_EVENT_NONE;
    }

    if (fsm->single_pending &&
        elapsed_ms(now_ms, fsm->release_time_ms) > fsm->cfg.double_click_gap_ms) {
        fsm->single_pending = false;
        return BUTTON_FSM_EVENT_SINGLE;
    }

    return BUTTON_FSM_EVENT_NONE;
}