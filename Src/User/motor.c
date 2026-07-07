#include "motor.h"
#include "control.h"
#include <stdlib.h>

static sint16 motor_pwm_l = 0;
static sint16 motor_pwm_r = 0;

sint16 current_speed_l = 0;
sint16 current_speed_r = 0;

static sint16 clamp_pwm(sint32 pwm)
{
    if (pwm > MAX_PWM) return MAX_PWM;
    if (pwm < -MAX_PWM) return -MAX_PWM;
    return (sint16)pwm;
}

void Motor_SetPWM(sint16 pwm_l, sint16 pwm_r)
{
#if (MOTOR_OUTPUT_ENABLE == 0)
    (void)pwm_l;
    (void)pwm_r;
    MotorCtrL(WHEEL_MOTOR_L, 0);
    MotorCtrL(WHEEL_MOTOR_R, 0);
    motor_pwm_l = 0;
    motor_pwm_r = 0;
#else
    pwm_l = clamp_pwm(pwm_l);
    pwm_r = clamp_pwm(pwm_r);
    MotorCtrL(WHEEL_MOTOR_L, (sint32)pwm_l);
    MotorCtrL(WHEEL_MOTOR_R, (sint32)pwm_r);
    motor_pwm_l = pwm_l;
    motor_pwm_r = pwm_r;
#endif
}

void Motor_Stop(void)
{
    Motor_SetPWM(0, 0);
}

void Motor_ReadEncoder10ms(sint16 *speed_l, sint16 *speed_r)
{
    current_speed_l = (sint16)(ENCODER_L_SIGN * ENC_GetCounter(ENCODER_L_INPUT));
    current_speed_r = (sint16)(ENCODER_R_SIGN * ENC_GetCounter(ENCODER_R_INPUT));
    if (speed_l != NULL) *speed_l = current_speed_l;
    if (speed_r != NULL) *speed_r = current_speed_r;
}

sint16 Motor_GetPwmL(void)   { return motor_pwm_l; }
sint16 Motor_GetPwmR(void)   { return motor_pwm_r; }
sint16 Motor_GetSpeedL(void) { return current_speed_l; }
sint16 Motor_GetSpeedR(void) { return current_speed_r; }

void Motor_Init(void)
{
    MotorInit();
    ENC_InitConfig(ENCODER_L_INPUT, ENCODER_L_DIR);
    ENC_InitConfig(ENCODER_R_INPUT, ENCODER_R_DIR);
    (void)ENC_GetCounter(ENCODER_L_INPUT);
    (void)ENC_GetCounter(ENCODER_R_INPUT);
    Motor_Stop();
}

void motor_init(void)
{
    Motor_Init();
    Control_Init();
    Control_SetEnabled(0);
}

void motor_display_status_task(void)
{
    Control_DisplayStatusTask();
}

void motor_encoder_test_task(void) { Motor_Stop(); }
void motor_openloop_pwm_test_task(void) { Motor_Stop(); }
