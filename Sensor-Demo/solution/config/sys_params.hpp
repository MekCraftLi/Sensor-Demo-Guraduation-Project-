/**
 *******************************************************************************
 * @file    sys_params.hpp
 * @brief   系统级运行参数：任务节拍、滤波窗口、显示缓冲与串口缓冲尺寸
 *******************************************************************************
 * @attention
 *
 * 环形缓冲容量必须为 2 的幂；DMA 缓冲大小同时决定单帧最大长度。
 *
 *******************************************************************************
 * @note
 *
 * 所有尺寸在编译期确定，修改后需重新核算 RAM 占用与任务负载。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */
/* Define to prevent recursive inclusion -----------------------------------------------------------------------------*/

#ifndef SENSOR_DEMO_SYS_PARAMS_HPP
#define SENSOR_DEMO_SYS_PARAMS_HPP

/*-------- 1. includes and imports -----------------------------------------------------------------------------------*/


/* I. interface */

/* II. OS */

/* III. middlewares */

/* IV. drivers */

/* V. standard lib */
#include <stddef.h>
#include <stdint.h>


/*-------- 2. data type ----------------------------------------------------------------------------------------------*/




/*-------- 3. interface ---------------------------------------------------------------------------------------------*/


namespace cfg::sys {

/**
 * @brief 裸机协作式任务节拍（ms）
 */
constexpr uint32_t kFastSampleMs  = 500U;  // BMP280 + BH1750 采样与背光调节
constexpr uint32_t kDhtSampleMs   = 2000U; // DHT22 手册最小间隔 >= 2s
constexpr uint32_t kRenderCheckMs = 100U;  // 检查 DataStore 脏位并局部刷新屏幕
constexpr uint32_t kTelemetryMs   = 1000U; // 向上位机发送二进制遥测帧
constexpr uint32_t kTxPulseMs     = 200U;  // TX 状态圆点亮起持续时长

/**
 * @brief 滑动平均滤波窗口阶数
 */
constexpr size_t kFilterOrder     = 5U;

/**
 * @brief 屏幕分辨率与行条带离屏渲染缓冲参数
 */
// 240 * 16 * 2B = 7680 B
constexpr uint16_t kLcdWidth      = 240U;
constexpr uint16_t kLcdHeight     = 240U;
constexpr uint16_t kStripHeight   = 16U;

/**
 * @brief 上位机串口 DMA 缓冲区（2 的幂次便于无锁环形缓冲）
 */
constexpr size_t kUartRxDmaSize   = 64U;
constexpr size_t kUartRxRingCap   = 256U;
constexpr size_t kUartTxBufSize   = 64U;

} // namespace cfg::sys


/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_SYS_PARAMS_HPP
