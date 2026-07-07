#include "fan.h"

void fan_init(void)
{
    /* 只配 P21.2 这一路电调 PWM（不调 BLSmotorInit，避免把 P00.6/P00.7 也配成 PWM）。
       输出最低油门 1ms，让电调识别后解锁待命。 */
    ATOM_PWM_InitConfig(FAN_PWM, FAN_DUTY_DEFAULT, FAN_FREQ);
}

void fan_set_duty(sint8 duty)
{
    /* duty: 0..100 表示 0..100% 油门，线性映射到脉宽 1ms..2ms (ATOM duty 500..1000)。 */
    uint32 mapped;
    if (duty < 0) duty = 0;
    if (duty > 100) duty = 100;
    mapped = (uint32)FAN_DUTY_MIN + (uint32)duty * ((FAN_DUTY_MAX - FAN_DUTY_MIN) / 100u);
    ATOM_PWM_SetDuty(FAN_PWM, mapped, FAN_FREQ);
}
