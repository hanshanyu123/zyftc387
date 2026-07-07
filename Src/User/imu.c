#include "imu.h"

extern uint8_t GyroType;

#define IMU_SAMPLE_HZ              1000.0f
#define IMU_SAMPLE_US              1000u
#define IMU_CALIBRATION_SAMPLES    1000u

#define DEG_TO_RAD                 0.01745329252f
#define RAD_TO_DEG                 57.29577951308f
#define MAHONY_TWOKP_DEF           (2.0f * 0.5f)
#define MAHONY_TWOKI_DEF           (2.0f * 0.0f)

float twoKi = MAHONY_TWOKI_DEF;
float mahony_q0 = 1.0f;
float mahony_q1 = 0.0f;
float mahony_q2 = 0.0f;
float mahony_q3 = 0.0f;
float integralFBx = 0.0f;
float integralFBy = 0.0f;
float integralFBz = 0.0f;
float invSampleFreq = 1.0f / IMU_SAMPLE_HZ;

float roll_mahony = 0.0f;
float pitch_mahony = 0.0f;
float yaw_mahony = 0.0f;

float imu_roll = 0.0f;
float imu_pitch = 0.0f;
float imu_yaw = 0.0f;

float imu_gyro[3] = {0.0f, 0.0f, 0.0f};
float imu_accel[3] = {0.0f, 0.0f, 0.0f};
float gyro_correct[3] = {0.0f, 0.0f, 0.0f};
float temp = 0.0f;

uint8 anglesComputed = 0;
uint8 attitude_flag = 0;
uint8 imu_attitude_ready = 0;

static uint8 imu_init_ok = 0;
static uint8 mahony_inited = 0;
static uint32 correct_times = 0;

static float Mahony_invSqrt(float x)
{
    if(x <= 0.0f)
    {
        return 0.0f;
    }
    return 1.0f / sqrtf(x);
}

void imu_init(void)
{
    uint8 i;

    Mahony_Init(IMU_SAMPLE_HZ);

    for(i = 0; i < 3; i++)
    {
        imu_gyro[i] = 0.0f;
        imu_accel[i] = 0.0f;
        gyro_correct[i] = 0.0f;
    }

    roll_mahony = 0.0f;
    pitch_mahony = 0.0f;
    yaw_mahony = 0.0f;
    imu_roll = 0.0f;
    imu_pitch = 0.0f;
    imu_yaw = 0.0f;
    correct_times = 0;
    attitude_flag = 0;
    imu_attitude_ready = 0;
    mahony_inited = 0;

    (void)SPI_Gryo_Init();
    imu_init_ok = (GyroType != error);
}

void imu_task(void)
{
    static uint32 last_time_us = 0;
    uint32 now_time_us;
    uint32 delta_time_us;

    if(!imu_init_ok)
    {
        return;
    }

    now_time_us = STM_GetNowUs(STM0);
    if(0 == last_time_us)
    {
        last_time_us = now_time_us;
        return;
    }

    delta_time_us = (uint32)(now_time_us - last_time_us);
    if(delta_time_us < IMU_SAMPLE_US)
    {
        return;
    }
    last_time_us = now_time_us;
    invSampleFreq = (float)delta_time_us * 0.000001f;

    INS_Task();
}

void IMU_task(void)
{
    imu_task();
}

void INS_Task(void)
{
    short ax, ay, az, gx, gy, gz;
    float gyro_scale_dps;
    float accel_scale_g;

    if (ICM_Get_Raw_data(&ax, &ay, &az, &gx, &gy, &gz) != 0)
    {
        return;
    }

    if ((GyroType == SPI_LSM6DSR) || (GyroType == SPI_LQ9AGMV))
    {
        gyro_scale_dps = 0.070f;       /* LSM6DSR, 2000 dps */
        accel_scale_g = 0.000061f;     /* LSM6DSR, 2 g */
    }
    else if ((GyroType == SPI_ICM42605) || (GyroType == SPI_ICM42688))
    {
        gyro_scale_dps = 1.0f / 32.8f; /* configured for 1000 dps */
        accel_scale_g = 1.0f / 4096.0f;/* configured for 8 g */
    }
    else
    {
        gyro_scale_dps = 1.0f / 16.4f; /* configured for 2000 dps */
        accel_scale_g = 1.0f / 8192.0f;/* configured for 4 g */
    }

    imu_gyro[0] = (float)gx * gyro_scale_dps * DEG_TO_RAD;
    imu_gyro[1] = (float)gy * gyro_scale_dps * DEG_TO_RAD;
    imu_gyro[2] = (float)gz * gyro_scale_dps * DEG_TO_RAD;
    imu_accel[0] = (float)ax * accel_scale_g;
    imu_accel[1] = (float)ay * accel_scale_g;
    imu_accel[2] = (float)az * accel_scale_g;

    if(!mahony_inited)
    {
        MahonyAHRSinit(imu_accel[0], imu_accel[1], imu_accel[2], 0.0f, 0.0f, 0.0f);
        mahony_inited = 1;
    }

    if(attitude_flag)
    {
        Mahony_update(imu_gyro[0] - gyro_correct[0],
                      imu_gyro[1] - gyro_correct[1],
                      imu_gyro[2] - gyro_correct[2],
                      imu_accel[0],
                      imu_accel[1],
                      imu_accel[2],
                      0.0f,
                      0.0f,
                      0.0f);
        Mahony_computeAngles();
        imu_attitude_ready = 1;
    }
    else
    {
        gyro_correct[0] += imu_gyro[0];
        gyro_correct[1] += imu_gyro[1];
        gyro_correct[2] += imu_gyro[2];
        correct_times++;

        if(correct_times >= IMU_CALIBRATION_SAMPLES)
        {
            gyro_correct[0] /= (float)correct_times;
            gyro_correct[1] /= (float)correct_times;
            gyro_correct[2] /= (float)correct_times;
            attitude_flag = 1;
            imu_attitude_ready = 1;
        }
    }
}

void Mahony_Init(float sampleFrequency)
{
    twoKi = MAHONY_TWOKI_DEF;
    mahony_q0 = 1.0f;
    mahony_q1 = 0.0f;
    mahony_q2 = 0.0f;
    mahony_q3 = 0.0f;
    integralFBx = 0.0f;
    integralFBy = 0.0f;
    integralFBz = 0.0f;
    invSampleFreq = 1.0f / sampleFrequency;
    anglesComputed = 0;
}

void MahonyAHRSinit(float ax, float ay, float az, float mx, float my, float mz)
{
    float roll;
    float pitch;
    float yaw;
    float cy;
    float sy;
    float cr;
    float sr;
    float cp;
    float sp;

    (void)mx;
    (void)my;
    (void)mz;

    if((ax != 0.0f) || (ay != 0.0f) || (az != 0.0f))
    {
        roll = atan2f(ay, az);
        pitch = atan2f(-ax, sqrtf(ay * ay + az * az));
        yaw = 0.0f;

        cy = cosf(yaw * 0.5f);
        sy = sinf(yaw * 0.5f);
        cr = cosf(roll * 0.5f);
        sr = sinf(roll * 0.5f);
        cp = cosf(pitch * 0.5f);
        sp = sinf(pitch * 0.5f);

        mahony_q0 = cy * cr * cp + sy * sr * sp;
        mahony_q1 = cy * sr * cp - sy * cr * sp;
        mahony_q2 = cy * cr * sp + sy * sr * cp;
        mahony_q3 = sy * cr * cp - cy * sr * sp;
        anglesComputed = 0;
    }
}

void Mahony_update(float gx, float gy, float gz, float ax, float ay, float az, float mx, float my, float mz)
{
    float recipNorm;
    float q0q0;
    float q0q1;
    float q0q2;
    float q0q3;
    float q1q1;
    float q1q2;
    float q1q3;
    float q2q2;
    float q2q3;
    float q3q3;
    float hx;
    float hy;
    float bx;
    float bz;
    float halfvx;
    float halfvy;
    float halfvz;
    float halfwx;
    float halfwy;
    float halfwz;
    float halfex;
    float halfey;
    float halfez;
    float qa;
    float qb;
    float qc;

    if((mx == 0.0f) && (my == 0.0f) && (mz == 0.0f))
    {
        MahonyAHRSupdateIMU(gx, gy, gz, ax, ay, az);
        return;
    }

    if(!((ax == 0.0f) && (ay == 0.0f) && (az == 0.0f)))
    {
        recipNorm = Mahony_invSqrt(ax * ax + ay * ay + az * az);
        ax *= recipNorm;
        ay *= recipNorm;
        az *= recipNorm;

        recipNorm = Mahony_invSqrt(mx * mx + my * my + mz * mz);
        mx *= recipNorm;
        my *= recipNorm;
        mz *= recipNorm;

        q0q0 = mahony_q0 * mahony_q0;
        q0q1 = mahony_q0 * mahony_q1;
        q0q2 = mahony_q0 * mahony_q2;
        q0q3 = mahony_q0 * mahony_q3;
        q1q1 = mahony_q1 * mahony_q1;
        q1q2 = mahony_q1 * mahony_q2;
        q1q3 = mahony_q1 * mahony_q3;
        q2q2 = mahony_q2 * mahony_q2;
        q2q3 = mahony_q2 * mahony_q3;
        q3q3 = mahony_q3 * mahony_q3;

        hx = 2.0f * (mx * (0.5f - q2q2 - q3q3) + my * (q1q2 - q0q3) + mz * (q1q3 + q0q2));
        hy = 2.0f * (mx * (q1q2 + q0q3) + my * (0.5f - q1q1 - q3q3) + mz * (q2q3 - q0q1));
        bx = sqrtf(hx * hx + hy * hy);
        bz = 2.0f * (mx * (q1q3 - q0q2) + my * (q2q3 + q0q1) + mz * (0.5f - q1q1 - q2q2));

        halfvx = q1q3 - q0q2;
        halfvy = q0q1 + q2q3;
        halfvz = q0q0 - 0.5f + q3q3;
        halfwx = bx * (0.5f - q2q2 - q3q3) + bz * (q1q3 - q0q2);
        halfwy = bx * (q1q2 - q0q3) + bz * (q0q1 + q2q3);
        halfwz = bx * (q0q2 + q1q3) + bz * (0.5f - q1q1 - q2q2);

        halfex = (ay * halfvz - az * halfvy) + (my * halfwz - mz * halfwy);
        halfey = (az * halfvx - ax * halfvz) + (mz * halfwx - mx * halfwz);
        halfez = (ax * halfvy - ay * halfvx) + (mx * halfwy - my * halfwx);

        if(twoKi > 0.0f)
        {
            integralFBx += twoKi * halfex * invSampleFreq;
            integralFBy += twoKi * halfey * invSampleFreq;
            integralFBz += twoKi * halfez * invSampleFreq;
            gx += integralFBx;
            gy += integralFBy;
            gz += integralFBz;
        }
        else
        {
            integralFBx = 0.0f;
            integralFBy = 0.0f;
            integralFBz = 0.0f;
        }

        gx += MAHONY_TWOKP_DEF * halfex;
        gy += MAHONY_TWOKP_DEF * halfey;
        gz += MAHONY_TWOKP_DEF * halfez;
    }

    gx *= (0.5f * invSampleFreq);
    gy *= (0.5f * invSampleFreq);
    gz *= (0.5f * invSampleFreq);
    qa = mahony_q0;
    qb = mahony_q1;
    qc = mahony_q2;
    mahony_q0 += (-qb * gx - qc * gy - mahony_q3 * gz);
    mahony_q1 += (qa * gx + qc * gz - mahony_q3 * gy);
    mahony_q2 += (qa * gy - qb * gz + mahony_q3 * gx);
    mahony_q3 += (qa * gz + qb * gy - qc * gx);

    recipNorm = Mahony_invSqrt(mahony_q0 * mahony_q0 + mahony_q1 * mahony_q1 + mahony_q2 * mahony_q2 + mahony_q3 * mahony_q3);
    mahony_q0 *= recipNorm;
    mahony_q1 *= recipNorm;
    mahony_q2 *= recipNorm;
    mahony_q3 *= recipNorm;
    anglesComputed = 0;
}

void MahonyAHRSupdateIMU(float gx, float gy, float gz, float ax, float ay, float az)
{
    float recipNorm;
    float halfvx;
    float halfvy;
    float halfvz;
    float halfex;
    float halfey;
    float halfez;
    float qa;
    float qb;
    float qc;

    if(!((ax == 0.0f) && (ay == 0.0f) && (az == 0.0f)))
    {
        recipNorm = Mahony_invSqrt(ax * ax + ay * ay + az * az);
        ax *= recipNorm;
        ay *= recipNorm;
        az *= recipNorm;

        halfvx = mahony_q1 * mahony_q3 - mahony_q0 * mahony_q2;
        halfvy = mahony_q0 * mahony_q1 + mahony_q2 * mahony_q3;
        halfvz = mahony_q0 * mahony_q0 - 0.5f + mahony_q3 * mahony_q3;

        halfex = (ay * halfvz - az * halfvy);
        halfey = (az * halfvx - ax * halfvz);
        halfez = (ax * halfvy - ay * halfvx);

        if(twoKi > 0.0f)
        {
            integralFBx += twoKi * halfex * invSampleFreq;
            integralFBy += twoKi * halfey * invSampleFreq;
            integralFBz += twoKi * halfez * invSampleFreq;
            gx += integralFBx;
            gy += integralFBy;
            gz += integralFBz;
        }
        else
        {
            integralFBx = 0.0f;
            integralFBy = 0.0f;
            integralFBz = 0.0f;
        }

        gx += MAHONY_TWOKP_DEF * halfex;
        gy += MAHONY_TWOKP_DEF * halfey;
        gz += MAHONY_TWOKP_DEF * halfez;
    }

    gx *= (0.5f * invSampleFreq);
    gy *= (0.5f * invSampleFreq);
    gz *= (0.5f * invSampleFreq);
    qa = mahony_q0;
    qb = mahony_q1;
    qc = mahony_q2;
    mahony_q0 += (-qb * gx - qc * gy - mahony_q3 * gz);
    mahony_q1 += (qa * gx + qc * gz - mahony_q3 * gy);
    mahony_q2 += (qa * gy - qb * gz + mahony_q3 * gx);
    mahony_q3 += (qa * gz + qb * gy - qc * gx);

    recipNorm = Mahony_invSqrt(mahony_q0 * mahony_q0 + mahony_q1 * mahony_q1 + mahony_q2 * mahony_q2 + mahony_q3 * mahony_q3);
    mahony_q0 *= recipNorm;
    mahony_q1 *= recipNorm;
    mahony_q2 *= recipNorm;
    mahony_q3 *= recipNorm;
    anglesComputed = 0;
}

void Mahony_computeAngles(void)
{
    float sin_pitch;

    sin_pitch = -2.0f * (mahony_q1 * mahony_q3 - mahony_q0 * mahony_q2);
    if(sin_pitch > 1.0f)
    {
        sin_pitch = 1.0f;
    }
    else if(sin_pitch < -1.0f)
    {
        sin_pitch = -1.0f;
    }

    roll_mahony = atan2f(mahony_q0 * mahony_q1 + mahony_q2 * mahony_q3, 0.5f - mahony_q1 * mahony_q1 - mahony_q2 * mahony_q2) * RAD_TO_DEG;
    pitch_mahony = asinf(sin_pitch) * RAD_TO_DEG;
    yaw_mahony = atan2f(mahony_q1 * mahony_q2 + mahony_q0 * mahony_q3, 0.5f - mahony_q2 * mahony_q2 - mahony_q3 * mahony_q3) * RAD_TO_DEG;

    imu_roll = roll_mahony;
    imu_pitch = pitch_mahony;
    imu_yaw = yaw_mahony;
    anglesComputed = 1;
}

float getRoll(void)
{
    if(!anglesComputed)
    {
        Mahony_computeAngles();
    }
    return roll_mahony;
}

float getPitch(void)
{
    if(!anglesComputed)
    {
        Mahony_computeAngles();
    }
    return pitch_mahony;
}

float getYaw(void)
{
    if(!anglesComputed)
    {
        Mahony_computeAngles();
    }
    return yaw_mahony;
}

float getRollRadians(void)
{
    return getRoll() * DEG_TO_RAD;
}

float getPitchRadians(void)
{
    return getPitch() * DEG_TO_RAD;
}

float getYawRadians(void)
{
    return getYaw() * DEG_TO_RAD;
}

void printf_data(void)
{
    printf("%f,%f,%f\r\n", getRoll(), getPitch(), getYaw());
}
