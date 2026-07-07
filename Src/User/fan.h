#ifndef _FAN_H_
#define _FAN_H_

#include "lq_include.h"

/* 负压风机：板载 P21.2 / ATOM0_CH0 接口，改用电调(ESC)+无刷电机驱动。
   标准电调 PWM：50Hz、1–2ms 脉宽油门（1ms=停转/0%，2ms=满油门/100%）。
   50Hz 下 ATOM PWM duty 满量程 10000 对应 20ms 周期，故 duty×2us=脉宽，
   即 500=1ms、1000=2ms。 */
#define FAN_PWM             IfxGtm_ATOM0_0_TOUT53_P21_2_OUT
#define FAN_FREQ            50
#define FAN_DUTY_MIN        500     /* 1.0ms：0% 油门，也是电调上电解锁所需最低油门 */
#define FAN_DUTY_MAX        1000    /* 2.0ms：100% 油门 */
#define FAN_DUTY_DEFAULT    FAN_DUTY_MIN   /* 上电输出最低油门，电调识别后解锁待命 */

void fan_init(void);
void fan_set_duty(sint8 duty);

#endif
