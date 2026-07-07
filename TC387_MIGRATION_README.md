# zyftc387 迁移说明

本工程由 `zyf-fkdl`（TC264B + 原主板）迁移至龙邱 TC387QP V5 miniVC 核心板与 TC3X7 miniVC V3.0 驱控一体板。迁移后的可编译工程位于桌面 `zyftc387`；桌面 `sqytc387` 保留为未修改的 TC387 库副本。

## 已完成的适配

- 目标芯片与底层库已切换为 TC387QP、TC38x iLLD 和龙邱 TC387 驱动库。
- 原车的图像处理、三种任务逻辑、速度环、转向环、风机逻辑和 Mahony 姿态算法已迁移到 `Src/User`。
- 双摄接口改为板载单路神眼 MT9V034（188 x 120）；控制算法继续使用原工程实际启用的第一路图像。
- 屏幕输出已关闭，状态、控制命令及压缩二值图像统一改由板载 WiFi 串口传输。
- 板上 LSM6DSR/兼容 SPI IMU 改用 TC387 库的自动识别与原始数据接口。
- 蜂鸣器提示已移除，因为新主板原理图没有对应蜂鸣器资源。
- 上电默认不驱动电机，收到 `START` 且 IMU 完成静止校准后才使能控制。

## 原理图对应关系

| 功能 | TC387 miniVC V3.0 资源 | 工程定义 |
|---|---|---|
| 左轮电机 | Motor4：PWM1 P21.4，方向 GPIO1 P21.3 | `WHEEL_MOTOR_L = Motor4` |
| 右轮电机 | Motor3：PWM2 P20.8，方向 GPIO2 P21.5 | `WHEEL_MOTOR_R = Motor3` |
| 左编码器 | Encoder1：P33.7 / P33.6 | `ENC1_InPut_P33_7` / `ENC1_Dir_P33_6` |
| 右编码器 | Encoder4：P20.3 / P20.0 | `ENC4_InPut_P20_3` / `ENC4_Dir_P20_0` |
| 负压风机（电调+无刷电机） | P21.2，GTM ATOM0 CH0，50 Hz，1–2 ms 脉宽油门 | `IfxGtm_ATOM0_0_TOUT53_P21_2_OUT` |
| 摄像头数据 | P02.0 - P02.7 | TC387 `LQ_CAMERA`/DMA 驱动 |
| 摄像头时序 | PCLK P00.4，VSYNC P15.1 | TC387 `LQ_CAMERA`/ERU 驱动 |
| 摄像头配置 | SDA P11.11，SCL P11.12 | TC387 `LQ_CAMERA` 驱动 |
| 板载 IMU | QSPI2：CLK P15.3，MOSI P15.6，MISO P15.7，CS P15.2 | `LQ_SPI_Gryo` |
| WiFi 串口 | UART3：RX P00.1，TX P00.0，IO1 P00.5 | `LQ_Wireless_Config` |
| 有线调试串口 | UART0：RX P14.1，TX P14.0，115200 | `Cpu0_Main.c` |

电机和编码器左右符号沿用原车控制方向：左编码器 `-1`、右编码器 `+1`。机械安装方向无法通过原理图确定，因此首次实车测试必须核对；如读数反向，只修改 `Src/User/motor.h` 中的 `ENCODER_L_SIGN` / `ENCODER_R_SIGN`，不要在控制算法内到处取反。

## WiFi 配置与命令

WiFi 参数位于 `Src/Driver/inc/LQ_Wireless_Config.h`。当前保留库默认值：

- SSID：`LQwifi001`
- 密码：`longqiu123`
- UDP 远端：`192.168.137.1:8080`
- 模块本地 UDP 端口：`4321`
- MCU 串口：UART3，115200 bit/s

命令不区分大小写，以回车或换行结束：

| 命令 | 作用 |
|---|---|
| `MODE 1` / `MODE 2` / `MODE 3` | 选择原工程的三种任务并重新初始化该任务 |
| `START` | 等待 IMU 校准完成后启动控制 |
| `STOP` | 立即禁止控制并将电机输出置零 |
| `FAN 0..100` | 设置负压风机电调油门百分数（0=1 ms/停转，100=2 ms/满油门） |
| `STATUS` | 立即返回一条状态 |
| `IMG ON` / `IMG OFF` | 开关二值图传（默认开启） |
| `CLEAR` | 清除控制故障锁存 |

状态每 100 ms 发送一次，格式以 `STAT` 开头，含模式、运行状态、IMU、帧号、赛道偏差、路口、轮速、PWM、偏航角、任务计数和故障状态。

二值图像每秒最多一帧。数据包为 10 字节头部加 2820 字节位图：`A5 5A 49 width height frameL frameH lenL lenH 00`，随后是 188 x 120、从高位到低位打包的 1 bit 像素数据。

## 编译结果

已用 AURIX Development Studio 1.10.2 自带 TASKING 1.1r8 完整编译和链接通过：

- `Debug/LQ_TC387_Software_Library.elf`
- `Debug/LQ_TC387_Software_Library.hex`
- `Debug/LQ_TC387_Software_Library.map`
- ROM：104062 字节
- RAM：176596 字节（包含多帧图像缓冲）

## 首次上电顺序

1. 先让驱动轮悬空，风机保持断开或发送 `FAN 0`。
2. 烧录 `Debug/LQ_TC387_Software_Library.hex`，保持车辆静止约 1 秒完成 IMU 零偏校准。
3. 接收 WiFi 状态，确认 `imu=1`、图像帧号持续增加、静止轮速接近 0。
4. 手转左右轮，确认对应轮速通道及正负方向；必要时调整 `motor.h` 的两个编码器符号。
5. 发送 `MODE n`，再短时发送 `START`，核对两侧电机方向；任何异常立即发送 `STOP` 或断开驱动电源。
6. 最后再接风机（电调+无刷电机）；首次使用前需先用常规方式校准电调行程（1 ms=停/2 ms=满），再从较低油门逐步验证。

编译通过只能验证软件接口和链接正确；电机极性、编码器机械方向、IMU 安装轴向及 WiFi 实际网络参数仍必须在实物上按上述顺序确认。
