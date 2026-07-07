/*******************************************************************************
 *  @file                 本文件是LQ_TC387_Software_Library 软件开源库文件的一部分
 *  @author               chiusir
 *  @email                chiusir@163.com
 *  @version              V2.0.0
 *  @update               2026年3月24日
 *  @copyright            版权所有 (C) 2025-2026 北京龙邱科技有限公司
 *  @website              http://www.lqist.cn
 *  @taobao               http://longqiu.taobao.com
 *
 *  @brief                龙邱科技 LQ_TC387核心板驱动库声明
 *
 * 本软件遵循GPL-3.0开源协议发布，旨在为TC387芯片嵌入式系统设计者提供快速上手、开发基于TC387应用程序的参考
 * 商业用途（包括单位使用）需提前联系 http://www.lqist.cn 获得授权
 *
 * 开发环境配置:
 *   - 开发平台 : AURIX-Studio 版本-1.10.2  (简称ADS 1.10.x)
 *   - 文件编码 : UTF-8  (AURIX-Studio-1.10.x 默认编码)
 *   - 目标芯片 : TC387QP (TriCore™ @ 300 MHz X4 10 Mbyte flash, 1568 KB of RAM)
 *   - 外置晶振 : 20MHz
 *   - 系统PLL : 300MHz + 300MHz + 300MHz + 300MHz
 * 
 * GPL-3.0 许可证声明摘要:
 * 1. 允许自由使用、修改、分发本软件
 * 2. 分发修改后的版本时，必须以相同许可证发布
 * 3. 必须保留原始版权声明和许可证信息
 * 4. 不提供任何担保，使用风险自负
 * 5. 完整协议文本请参见项目根目录 LICENSE 文件
 *******************************************************************************/

#include "LQ_PWM_Moto.h"


/*LLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLL
@函数名称：void MotorInit(void)
@功能说明：电机PWM初始化
@参数说明：无
@函数返回：无
@调用方法：MotorInit(100);
@备    注：驱动4个电机
QQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQ*/
void MotorInit(void)
{
    /* TC3X7 miniVC V3.0 只用 Motor3/Motor4 两个轮电机 H 桥。
       Motor2 (P21.2 / ATOM0_CH0) 已复用给负压风机 (fan_init)，此处初始化它会
       把风机通道覆盖成 10kHz；Motor1 本板未使用。故跳过 MOTOR1/MOTOR2。 */
    ATOM_PWM_InitConfig(MOTOR3_P, 0, MOTOR_FREQUENCY);
    ATOM_PWM_InitConfig(MOTOR4_P, 0, MOTOR_FREQUENCY);

    PIN_InitConfig(MOTOR3_I, PIN_MODE_OUTPUT, 0);
    PIN_InitConfig(MOTOR4_I, PIN_MODE_OUTPUT, 0);
}

#ifdef USE7843or7971
void MotorCtrL(Motor_e Motor, sint32 motor)
{
    switch (Motor)
    {
    case Motor1:
        if (motor > 0)
        {
            ATOM_PWM_SetDuty(MOTOR1_P, motor, MOTOR_FREQUENCY);
            PIN_Write(MOTOR1_I, 0);
        }
        else
        {
            ATOM_PWM_SetDuty(MOTOR1_P, (ATOM_PWM_MAX + motor), MOTOR_FREQUENCY);
            PIN_Write(MOTOR1_I, 1);
        }
        break;
    case Motor2:
        if (motor > 0)
        {
            ATOM_PWM_SetDuty(MOTOR2_P, motor, MOTOR_FREQUENCY);
            PIN_Write(MOTOR2_I, 0);
        }
        else
        {
            ATOM_PWM_SetDuty(MOTOR2_P, (ATOM_PWM_MAX + motor), MOTOR_FREQUENCY);
            PIN_Write(MOTOR2_I, 1);
        }
        break;
    case Motor3:
        if (motor > 0)
        {
            ATOM_PWM_SetDuty(MOTOR3_P, motor, MOTOR_FREQUENCY);
            PIN_Write(MOTOR3_I, 0);
        }
        else
        {
            ATOM_PWM_SetDuty(MOTOR3_P, (ATOM_PWM_MAX + motor), MOTOR_FREQUENCY);
            PIN_Write(MOTOR3_I, 1);
        }
        break;
    case Motor4:
        if (motor > 0)
        {
            ATOM_PWM_SetDuty(MOTOR4_P, motor, MOTOR_FREQUENCY);
            PIN_Write(MOTOR4_I, 0);
        }
        else
        {
            ATOM_PWM_SetDuty(MOTOR4_P, (ATOM_PWM_MAX + motor), MOTOR_FREQUENCY);
            PIN_Write(MOTOR4_I, 1);
        }
        break;
    }
}

#else // USEDRV8701

void MotorCtrL(Motor_e Motor, sint32 motor)
{
    switch (Motor)
    {
    case Motor1:
        if (motor > 0)
        {
            ATOM_PWM_SetDuty(MOTOR1_P, motor, MOTOR_FREQUENCY);
            PIN_Write(MOTOR1_I, 0);
        }
        else
        {
            ATOM_PWM_SetDuty(MOTOR1_P, (0 - motor), MOTOR_FREQUENCY);
            PIN_Write(MOTOR1_I, 1);
        }
        break;
    case Motor2:
        if (motor > 0)
        {
            ATOM_PWM_SetDuty(MOTOR2_P, motor, MOTOR_FREQUENCY);
            PIN_Write(MOTOR2_I, 0);
        }
        else
        {
            ATOM_PWM_SetDuty(MOTOR2_P, (0 - motor), MOTOR_FREQUENCY);
            PIN_Write(MOTOR2_I, 1);
        }
        break;
    case Motor3:
        if (motor > 0)
        {
            ATOM_PWM_SetDuty(MOTOR3_P, motor, MOTOR_FREQUENCY);
            PIN_Write(MOTOR3_I, 0);
        }
        else
        {
            ATOM_PWM_SetDuty(MOTOR3_P, (0 - motor), MOTOR_FREQUENCY);
            PIN_Write(MOTOR3_I, 1);
        }
        break;
    case Motor4:
        if (motor > 0)
        {
            ATOM_PWM_SetDuty(MOTOR4_P, motor, MOTOR_FREQUENCY);
            PIN_Write(MOTOR4_I, 0);
        }
        else
        {
            ATOM_PWM_SetDuty(MOTOR4_P, (0 - motor), MOTOR_FREQUENCY);
            PIN_Write(MOTOR4_I, 1);
        }
        break;
    }
}
#endif
void Test_Motor(void)
{
    short duty = 1500;
    char txt[16];
    GPIO_LED_Init();
    GPIO_KEY_Init();
    MotorInit();
    Display_Init(0);         // LCD初始化
    Display_CLS(U16_BLACK); // 蓝色屏幕
    Display_CLS(U16_BLACK); // 清屏
    Display_showString(0, 0, "   LQ Motor Test      ", U16_WHITE, U16_BLACK, 16);

    while (1)
    {
//        if (KEY_Read(KEY0) == 0) // 按下KEY0键，占空比减小
//        {
//            if (duty > -ATOM_PWM_MAX)
//                duty -= 100;
//        }
//        if (KEY_Read(KEY2) == 0) // 按下KEY2键，占空比加大
//        {
//            if (duty < ATOM_PWM_MAX) // 满占空比为12500
//                duty += 100;
//        }
//        if (KEY_Read(KEY1) == 0) // 按下KEY1键，占空比中值
//        {
//            duty = 1500;
//        }
for(duty=0;duty<10000;duty+=50){
        sprintf(txt, "PWM: %05d;", duty);
        printf(txt);
        Display_showString(0, 5, txt, U16_WHITE, U16_BLACK, 16); // 字符串显示
//        MotorCtrL(Motor1, duty);
//        MotorCtrL(Motor2, duty);
        MotorCtrL(Motor3, duty);
        MotorCtrL(Motor4, duty);

        LED_Ctrl(LED0, RVS); // 电平翻转,LED闪烁
        Delay_Ms(100);       // 延时等待
    }
for(duty=0;duty>-10000;duty-=50){
        sprintf(txt, "PWM: %05d;", duty);
        printf(txt);
        Display_showString(0, 5, txt, U16_WHITE, U16_BLACK, 16); // 字符串显示
//        MotorCtrL(Motor1, duty);
//        MotorCtrL(Motor2, duty);
        MotorCtrL(Motor3, duty);
        MotorCtrL(Motor4, duty);

        LED_Ctrl(LED0, RVS); // 电平翻转,LED闪烁
        Delay_Ms(100);       // 延时等待
    }
    }
}
