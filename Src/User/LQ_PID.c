/*******************************************************************************
 * @file                ���ļ���LQ_TC387_Software_Library ������Դ���ļ���һ����
 * @author              chiusir
 * @email               chiusir@163.com
 * @version             V2.0.0
 * @update              2026��3��24��
 * @copyright           ��Ȩ���� (C) 2025-2026 ��������Ƽ����޹�˾
 * @website             http://www.lqist.cn
 * @taobao              http://longqiu.taobao.com
 *
 * @brief               ����Ƽ� LQ_TC387���İ�����������
 *
 * ��������ѭGPL-3.0��ԴЭ�鷢����ּ��ΪTC387оƬǶ��ʽϵͳ������ṩ�������֡���������TC387Ӧ�ó���Ĳο�
 * ��ҵ��;��������λʹ�ã�����ǰ��ϵ http://www.lqist.cn �����Ȩ
 *
 * ������������:
 *   - ����ƽ̨ : AURIX-Studio �汾-1.10.2  (���ADS 1.10.x)
 *   - �ļ����� : UTF-8  (AURIX-Studio-1.10.x Ĭ�ϱ���)
 *   - Ŀ��оƬ : TC387QP (TriCore? @ 300 MHz X4 10 Mbyte flash, 1568 KB of RAM)
 *   - ���þ��� : 20MHz
 *   - ϵͳPLL : 300MHz + 300MHz + 300MHz + 300MHz
 * 
 * GPL-3.0 ����֤����ժҪ:
 * 1. ��������ʹ�á��޸ġ��ַ�������
 * 2. �ַ��޸ĺ�İ汾ʱ����������ͬ����֤����
 * 3. ���뱣��ԭʼ��Ȩ����������֤��Ϣ
 * 4. ���ṩ�κε�����ʹ�÷����Ը�
 * 5. ����Э���ı���μ���Ŀ��Ŀ¼ LICENSE �ļ�
 *******************************************************************************/

#include "LQ_PID.h"


/*!
  * @brief    �޷�����
  *
  * @param    amt   �� ����
  * @param    low   �� ���ֵ
  * @param    high  �� ���ֵ
  *
  * @return   ��
  *
  * @note     ��
  *
  * @see      ��
  *
  * @date     2020/6/8
  */
float constrain_float(float amt, float low, float high)
{
	return ((amt)<(low)?(low):((amt)>(high)?(high):(amt)));
}

short constrain_short(short amt, short low, short high)
{
    return ((amt)<(low)?(low):((amt)>(high)?(high):(amt)));
}


/*!
  * @brief    pid������ʼ������
  *
  * @param    ��
  *
  * @return   ��
  *
  * @note     ��
  *
  * @see      ��
  *
  * @date     2020/6/8
  */
void PidInit(pid_param_t * pid)
{
	pid->kp        = 0;
	pid->ki        = 0;
	pid->kd        = 0;
	pid->imax      = 0;
	pid->out_p     = 0;
	pid->out_i     = 0;
	pid->out_d     = 0;
	pid->out       = 0;
	pid->integrator= 0;
	pid->last_error= 0;
	pid->last_derivative   = 0;
	pid->last_t    = 0;
}


/*!
  * @brief    pidλ��ʽ���������
  *
  * @param    pid     pid����
  * @param    error   pid�������
  *
  * @return   PID������
  *
  * @note     ��
  *
  * @see      ��
  *
  * @date     2020/6/8
  */
float PidLocCtrl(pid_param_t * pid, float error)
{
	/* �ۻ���� */
	pid->integrator += error;

	/* ����޷� */
	constrain_float(pid->integrator, -pid->imax, pid->imax);


	pid->out_p = pid->kp * error;
	pid->out_i = pid->ki * pid->integrator;
	pid->out_d = pid->kd * (error - pid->last_error);

	pid->last_error = error;

	pid->out = pid->out_p + pid->out_i + pid->out_d;

	return pid->out;
}


/*!
  * @brief    pid����ʽ���������
  *
  * @param    pid     pid����
  * @param    error   pid�������
  *
  * @return   PID������   ע���������Ѿ��������ϴν��
  *
  * @note     ��
  *
  * @see      ��
  *
  * @date     2020/6/8
  */
float PidIncCtrl(pid_param_t * pid, float error)
{

	pid->out_p = pid->kp * error;
	pid->out_i = pid->ki * (error - pid->last_error);
	pid->out_d = pid->kd * ((error - pid->last_error) - pid->last_derivative);

	pid->last_derivative = error - pid->last_error;
	pid->last_error = error;

	pid->out += pid->out_p + pid->out_i + pid->out_d;

	return pid->out;
}

