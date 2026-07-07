#ifndef _MOTOR_H_
#define _MOTOR_H_

#include "lq_include.h"

/* TC3X7 miniVC V3.0 schematic: the two onboard DRV8701 H bridges. */
#define WHEEL_MOTOR_L       Motor4  /* PWM1=P21.4, GPIO1=P21.3 */
#define WHEEL_MOTOR_R       Motor3  /* PWM2=P20.8, GPIO2=P21.5 */

/* Encoder sockets printed Encoder1 and Encoder4 on the mainboard. */
#define ENCODER_L_INPUT     ENC1_InPut_P33_7
#define ENCODER_L_DIR       ENC1_Dir_P33_6
#define ENCODER_R_INPUT     ENC4_InPut_P20_3
#define ENCODER_R_DIR       ENC4_Dir_P20_0

#define MOTOR_TEST_MODE     0
#define MOTOR_OUTPUT_ENABLE 1
#define ENCODER_L_SIGN      (-1)
#define ENCODER_R_SIGN      (1)

#define SPEED_KP_DEFAULT    2.3f
#define SPEED_KI_DEFAULT    0.888f
#define MAX_PWM             6666
#define PWM_STEP_LIMIT      200
#define STALL_PWM_LIMIT     5200
#define STALL_TICKS         30
#define STALL_COOLDOWN_TICKS 100
#define SPEED_OVERSHOOT_MARGIN 120
#define OVERSPEED_PWM_DECAY 500
#define ENCODER_SPEED_STOP_LIMIT 2000
#define CONTROL_PERIOD_US   10000u

extern sint16 current_speed_l;
extern sint16 current_speed_r;

void Motor_Init(void);
void Motor_SetPWM(sint16 pwm_l, sint16 pwm_r);
void Motor_Stop(void);
void Motor_ReadEncoder10ms(sint16 *speed_l, sint16 *speed_r);
sint16 Motor_GetPwmL(void);
sint16 Motor_GetPwmR(void);
sint16 Motor_GetSpeedL(void);
sint16 Motor_GetSpeedR(void);

void motor_init(void);
void motor_encoder_test_task(void);
void motor_openloop_pwm_test_task(void);
void motor_display_status_task(void);

#endif
