#include "pwm_logic.h"
#include "config.h"

static int clamp_pwm(int value)
{
    if (value < APP_PWM_MIN_PERCENT) {
        return APP_PWM_MIN_PERCENT;
    }
    if (value > APP_PWM_MAX_PERCENT) {
        return APP_PWM_MAX_PERCENT;
    }
    return value;
}

int pwm_logic_apply_single(int current_percent)
{
    return clamp_pwm(current_percent + APP_PWM_STEP_PERCENT);
}

int pwm_logic_apply_double(int current_percent)
{
    return clamp_pwm(current_percent - APP_PWM_STEP_PERCENT);
}

int pwm_logic_apply_set(int value_percent)
{
    return clamp_pwm(value_percent);
}

int pwm_logic_apply_long_step(int current_percent, pwm_logic_direction_t *dir)
{
    int next = current_percent;

    if (*dir == PWM_LOGIC_DIR_UP) {
        next += APP_PWM_STEP_PERCENT;
        if (next >= APP_PWM_MAX_PERCENT) {
            next = APP_PWM_MAX_PERCENT;
            *dir = PWM_LOGIC_DIR_DOWN;
        }
    } else {
        next -= APP_PWM_STEP_PERCENT;
        if (next <= APP_PWM_MIN_PERCENT) {
            next = APP_PWM_MIN_PERCENT;
            *dir = PWM_LOGIC_DIR_UP;
        }
    }

    return clamp_pwm(next);
}