#include "lq_include.h"
#include "track_camera.h"
#include "control.h"
#include "fan.h"
#include "imu.h"
#include "motor.h"
#include "telemetry.h"

IfxCpu_syncEvent g_cpuSyncEvent = 0;

int core0_main(void)
{
    cpu_init();
    IfxCpu_emitEvent(&g_cpuSyncEvent);
    IfxCpu_waitEvent(&g_cpuSyncEvent, 1);

    /* UART0 remains the wired programming/debug console. */
    UART_InitConfig(UART0_RX_P14_1, UART0_TX_P14_0, 115200);
    GPIO_LED_Init();

    /* Board services from the TC3X7 miniVC V3.0 schematic. */
    Telemetry_Init();
    cam_init();
    motor_init();
    fan_init();
    imu_init();

    /* CCU60 T12: 10 ms vehicle control; T13: 1 ms IMU sampling. */
    CCU6_InitConfig(CCU60, CCU6_Channel0, CONTROL_PERIOD_US);
    CCU6_InitConfig(CCU60, CCU6_Channel1, 1000u);

    UART_PutStr(WLS_UART_PORT, "INIT COMPLETE; SEND MODE n THEN START\r\n");

    while (1)
    {
        Telemetry_PollCommands();
        image_process_task();
        Telemetry_Task();
        Telemetry_SendImageTask();
        Delay_Ms(1);
    }
}
