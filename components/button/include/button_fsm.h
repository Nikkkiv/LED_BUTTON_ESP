#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    BUTTON_FSM_EVENT_NONE = 0,
    BUTTON_FSM_EVENT_SINGLE,
    BUTTON_FSM_EVENT_DOUBLE,
    BUTTON_FSM_EVENT_LONG_START,
    BUTTON_FSM_EVENT_LONG_REPEAT,
    BUTTON_FSM_EVENT_LONG_STOP,
} button_fsm_event_t;

typedef struct {
    uint32_t double_click_gap_ms;
    uint32_t long_press_ms;
    uint32_t long_repeat_ms;
} button_fsm_config_t;

typedef struct {
    bool is_pressed;
    bool single_pending;
    bool second_click_armed;
    bool long_active;

    uint32_t press_time_ms;
    uint32_t release_time_ms;
    uint32_t last_repeat_time_ms;

    button_fsm_config_t cfg;
} button_fsm_t;

void button_fsm_init(button_fsm_t *fsm, const button_fsm_config_t *cfg);

button_fsm_event_t button_fsm_on_press(button_fsm_t *fsm, uint32_t now_ms);
button_fsm_event_t button_fsm_on_release(button_fsm_t *fsm, uint32_t now_ms);
button_fsm_event_t button_fsm_process_time(button_fsm_t *fsm, uint32_t now_ms);