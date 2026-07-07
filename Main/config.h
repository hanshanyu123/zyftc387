/*******************************************************************************
 * @file                本文件是LQ_TC387_Software_Library 软件开源库文件的一部分
 * @author              chiusir
 * @email               chiusir@163.com
 * @version             V2.0.0
 * @update              2026年3月24日
 * @copyright           版权所有 (C) 2025-2026 北京龙邱科技有限公司
 * @website             http://www.lqist.cn
 * @taobao              http://longqiu.taobao.com
 *
 * @brief               龙邱科技 LQ_TC387核心板驱动库声明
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
#ifndef CONFIG_H
#define CONFIG_H

#include "LQ_UART.h"


//============================ 关于板子区别 ==================================//
#define  TC3x7_MINI_VC      (1)    /* TCX7_MINI_VM驱动一体板子，若为V7通用母板则 */

//========================== 关于printf打印问题 ===============================//

#define PRINTF_UART        (UART0)   /*eg:UART0/UART1/UART2/UART3 选择UART几作为printf端口 */

//========================== 关于电机 ==================================//
// 若要使用7843或7971电机驱动，取消下面这行的注释，并注释掉#define USEDRV8701这行
// #define USE7843or7971
#define USEDRV8701

//============================ 关于屏幕START ==================================//
/* !!!注意，如果使用龙邱TFT屏和母板，则现有母板屏幕接口仅支持软件SPI，若是IPS屏则支持硬件SPI */
/* !!!注意，如果使用龙邱TFT屏和母板 设置 USE_HARD_SPI=0 ; 龙邱IPS屏或其他TFT 设置 USE_HARD_SPI=1 ！！！*/
/* !!!注意，如果使用龙邱TFT屏和母板 设置 USE_HARD_SPI=0 ; 龙邱IPS屏或其他TFT 设置 USE_HARD_SPI=1 ！！！*/
/* !!!注意，如果使用龙邱TFT屏和母板 设置 USE_HARD_SPI=0 ; 龙邱IPS屏或其他TFT 设置 USE_HARD_SPI=1 ！！！*/

#define USE_HARD_SPI       (1)      // 1: 使用硬件SPI/QSPI ,0:使用软件SPI(具体模块头文件中选择各自是否使用QSPI或普通SPI)


/* 不同IPS屏幕定义不同的分辨率以下是各种屏幕类型的定义，根据实际需求取消对应屏幕类型的注释，并注释掉其他屏幕类型的定义 */
#define IPS114
// #define IPS130
// #define IPS154
// #define IPS200
// #define TFT18
// #define TFT20
// #define OLED
//============================ 关于屏幕 END==================================//
#endif
