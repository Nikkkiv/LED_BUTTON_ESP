#pragma once

typedef enum {
    PWM_LOGIC_DIR_UP = 1,
    PWM_LOGIC_DIR_DOWN = -1,
} pwm_logic_direction_t;

int pwm_logic_apply_single(int current_percent);
int pwm_logic_apply_double(int current_percent);
int pwm_logic_apply_set(int value_percent);
int pwm_logic_apply_long_step(int current_percent, pwm_logic_direction_t *dir);