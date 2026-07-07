#include "telemetry.h"
#include "track_camera.h"
#include "control.h"
#include "fan.h"
#include "imu.h"
#include "motor.h"
#include "task1.h"
#include "task2.h"
#include "task3.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TELEMETRY_STATUS_PERIOD_US 100000u
#define TELEMETRY_IMAGE_PERIOD_US  1000000u
#define TELEMETRY_CMD_LEN          64u
#define TELEMETRY_IMAGE_BYTES      ((IMAGEW * IMAGEH + 7u) / 8u)

static char command[TELEMETRY_CMD_LEN];
static uint8 command_length = 0;
static uint8 start_requested = 0;
static uint8 image_enabled = 1;
static uint8 fan_duty = 0;

static void telemetry_puts(const char *text)
{
    UART_PutStr(WLS_UART_PORT, (char *)text);
}

static uint8 telemetry_turn_count(void)
{
    if (control_task_mode == 1) return Task1_GetCount();
    if (control_task_mode == 3) return Task3_GetCount();
    return Task2_GetCount();
}

static uint8 telemetry_sequence_index(void)
{
    if (control_task_mode == 3) return Task3_GetSeqIndex();
    if (control_task_mode == 2) return Task2_GetSeqIndex();
    return 0;
}

static void telemetry_set_mode(uint8 mode)
{
    boolean interrupt_state;
    if ((mode < 1) || (mode > 3)) return;

    interrupt_state = IfxCpu_disableInterrupts();
    Control_SetEnabled(0);
    control_task_mode = mode;
    Control_Init();
    IfxCpu_restoreInterrupts(interrupt_state);
    start_requested = 0;
}

static void telemetry_status(void)
{
    char text[220];
    (void)sprintf(text,
                  "STAT mode=%u run=%u imu=%u frame=%lu off=%d j=%u side=%u "
                  "spd=%d,%d pwm=%d,%d yaw10=%d turn=%u seq=%u fault=%u white=%u fan=%u\r\n",
                  (unsigned int)control_task_mode,
                  (unsigned int)Control_GetEnabled(),
                  (unsigned int)imu_attitude_ready,
                  (unsigned long)Camera_GetFrameSequence(),
                  (int)Camera_GetTrackOffset(),
                  (unsigned int)junction_type_from_camera,
                  (unsigned int)junction_side,
                  (int)Motor_GetSpeedL(), (int)Motor_GetSpeedR(),
                  (int)Motor_GetPwmL(), (int)Motor_GetPwmR(),
                  (int)(imu_yaw * 10.0f),
                  (unsigned int)telemetry_turn_count(),
                  (unsigned int)telemetry_sequence_index(),
                  (unsigned int)Control_GetFaultStop(),
                  (unsigned int)Camera_GetWhiteStop(),
                  (unsigned int)fan_duty);
    telemetry_puts(text);
}

static void telemetry_execute_command(void)
{
    int value;

    if (strcmp(command, "START") == 0)
    {
        start_requested = 1;
        telemetry_puts("ACK START_PENDING\r\n");
    }
    else if (strcmp(command, "STOP") == 0)
    {
        start_requested = 0;
        Control_SetEnabled(0);
        telemetry_puts("ACK STOP\r\n");
    }
    else if (strcmp(command, "CLEAR") == 0)
    {
        Control_ClearFault();
        telemetry_puts("ACK CLEAR\r\n");
    }
    else if (strcmp(command, "STATUS") == 0)
    {
        telemetry_status();
    }
    else if (strcmp(command, "IMG ON") == 0)
    {
        image_enabled = 1;
        telemetry_puts("ACK IMG_ON\r\n");
    }
    else if (strcmp(command, "IMG OFF") == 0)
    {
        image_enabled = 0;
        telemetry_puts("ACK IMG_OFF\r\n");
    }
    else if (sscanf(command, "MODE %d", &value) == 1)
    {
        if ((value >= 1) && (value <= 3))
        {
            telemetry_set_mode((uint8)value);
            telemetry_puts("ACK MODE\r\n");
        }
        else telemetry_puts("ERR MODE_1_TO_3\r\n");
    }
    else if (sscanf(command, "FAN %d", &value) == 1)
    {
        if (value < 0) value = 0;
        if (value > 100) value = 100;
        fan_duty = (uint8)value;
        fan_set_duty((sint8)fan_duty);
        telemetry_puts("ACK FAN\r\n");
    }
    else
    {
        telemetry_puts("ERR CMD: START|STOP|MODE n|FAN n|IMG ON|IMG OFF|STATUS|CLEAR\r\n");
    }
}

void Telemetry_Init(void)
{
    lq_WLS_config();
    telemetry_puts("\r\nTC387 READY\r\n");
    telemetry_puts("CMD START|STOP|MODE 1..3|FAN 0..100|IMG ON|IMG OFF|STATUS|CLEAR\r\n");
}

void Telemetry_PollCommands(void)
{
    while (UART_GetCount(WLS_UART_PORT) > 0)
    {
        char ch = UART_GetChar(WLS_UART_PORT);
        if ((ch == '\r') || (ch == '\n'))
        {
            if (command_length > 0)
            {
                command[command_length] = '\0';
                telemetry_execute_command();
                command_length = 0;
            }
        }
        else if (command_length < (TELEMETRY_CMD_LEN - 1u))
        {
            if ((ch >= 'a') && (ch <= 'z')) ch = (char)(ch - 'a' + 'A');
            command[command_length++] = ch;
        }
        else
        {
            command_length = 0;
        }
    }

    if (start_requested && imu_attitude_ready && !Control_GetEnabled())
    {
        Control_SetEnabled(1);
        start_requested = 0;
        telemetry_puts("ACK STARTED\r\n");
    }
}

void Telemetry_Task(void)
{
    static uint32 last_status_us = 0;
    uint32 now = STM_GetNowUs(STM0);
    if ((uint32)(now - last_status_us) >= TELEMETRY_STATUS_PERIOD_US)
    {
        last_status_us = now;
        telemetry_status();
    }
}

void Telemetry_SendImageTask(void)
{
    static uint32 last_image_us = 0;
    static uint32 sent_frame = 0;
    static uint8 packed[TELEMETRY_IMAGE_BYTES];
    uint8 header[10];
    uint32 now;
    uint32 frame;
    uint32 i;
    const uint8 *image;

    if (!image_enabled) return;
    frame = Camera_GetFrameSequence();
    if ((frame == 0) || (frame == sent_frame)) return;
    now = STM_GetNowUs(STM0);
    if ((uint32)(now - last_image_us) < TELEMETRY_IMAGE_PERIOD_US) return;

    image = Camera_GetBinaryImage();
    memset(packed, 0, sizeof(packed));
    for (i = 0; i < (uint32)(IMAGEW * IMAGEH); i++)
    {
        if (image[i] != 0) packed[i >> 3] |= (uint8)(0x80u >> (i & 7u));
    }

    header[0] = 0xA5;
    header[1] = 0x5A;
    header[2] = 'I';
    header[3] = (uint8)IMAGEW;
    header[4] = (uint8)IMAGEH;
    header[5] = (uint8)(frame & 0xFFu);
    header[6] = (uint8)((frame >> 8) & 0xFFu);
    header[7] = (uint8)(TELEMETRY_IMAGE_BYTES & 0xFFu);
    header[8] = (uint8)((TELEMETRY_IMAGE_BYTES >> 8) & 0xFFu);
    header[9] = 0;
    UART_PutBuff(WLS_UART_PORT, header, sizeof(header));
    UART_PutBuff(WLS_UART_PORT, packed, sizeof(packed));

    sent_frame = frame;
    last_image_us = now;
}
