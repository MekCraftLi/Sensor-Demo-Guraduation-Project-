/**
 *******************************************************************************
 * @file    sys_params.hpp
 * @brief   简要描述
 *******************************************************************************
 * @attention
 *
 * none
 *
 *******************************************************************************
 * @note
 *
 * none
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/12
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
#include <stdint.h>
#include <stddef.h>


/*-------- 2. data type ----------------------------------------------------------------------------------------------*/




/*-------- 3. interface ---------------------------------------------------------------------------------------------*/


namespace cfg::sys {

// 裸机协作式任务节拍 (ms)
constexpr uint32_t kFastSampleMs  = 500U;   // BMP280 + BH1750 采样与背光调节
constexpr uint32_t kDhtSampleMs   = 2000U;  // DHT22 手册最小间隔 >= 2s
constexpr uint32_t kRenderCheckMs = 100U;   // 检查 DataStore 脏位并局部刷新屏幕
constexpr uint32_t kTelemetryMs   = 1000U;  // 向上位机发送二进制遥测帧
constexpr uint32_t kTxPulseMs     = 200U;   // TX 状态圆点亮起持续时长

// 滑动平均滤波窗口阶数
constexpr size_t   kFilterOrder   = 5U;

// 屏幕分辨率与行条带离屏渲染缓冲（240 * 16 * 2B = 7680 B）
constexpr uint16_t kLcdWidth      = 240U;
constexpr uint16_t kLcdHeight     = 240U;
constexpr uint16_t kStripHeight   = 16U;

// 上位机串口 DMA 缓冲区（2 的幂次便于无锁环形缓冲）
constexpr size_t   kUartRxDmaSize = 64U;
constexpr size_t   kUartRxRingCap = 256U;
constexpr size_t   kUartTxBufSize = 64U;

} // namespace cfg::sys


/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_SYS_PARAMS_HPP
