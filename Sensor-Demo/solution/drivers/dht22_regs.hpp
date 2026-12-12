/**
 *******************************************************************************
 * @file    dht22_regs.hpp
 * @brief   DHT22/AM2302 单总线协议时序常量（源自 DHT22_规格书.pdf P1-P3）
 *******************************************************************************
 * @attention
 *
 * 所有时间常量均以 TIM2 1 MHz 计数（1 tick = 1 us）为基准，修改时钟后需重新核算。
 *
 *******************************************************************************
 * @note
 *
 * 位宽判定采用下降沿间隔，因此相邻边沿的时间差直接对应位 0/1 的高电平长度。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */
/* Define to prevent recursive inclusion -----------------------------------------------------------------------------*/

#ifndef SENSOR_DEMO_DHT22_REGS_HPP
#define SENSOR_DEMO_DHT22_REGS_HPP

/*-------- 1. includes and imports -----------------------------------------------------------------------------------*/


/* I. interface */

/* II. OS */

/* III. middlewares */

/* IV. drivers */

/* V. standard lib */
#include <stdint.h>


/*-------- 2. data type ----------------------------------------------------------------------------------------------*/



namespace drv::dht22::reg {

// 上电稳定与主机起始信号时序
constexpr uint32_t kPowerOnStableMs   = 2000U; // 上电稳定等待 >= 2s
constexpr uint32_t kStartLowUs        = 1100U; // 主机拉低 >= 800us，典型 1ms
constexpr uint32_t kCaptureTimeoutMs  = 25U;   // 整帧 40-bit 耗时约 5ms，25ms 超时保护

/**
 * @brief 下降沿间隔判定门限（TIM2 计数频率 = 1 MHz -> 1 tick = 1 us）
 */
constexpr uint16_t kRespMinUs         = 110U; // 应答 80us低 + 80us高 ≈ 160us
constexpr uint16_t kRespMaxUs         = 240U; // 应答最大间隔
constexpr uint16_t kBitZeroMinUs      = 55U;  // 位0: 50us低 + 26~28us高 ≈ 77us
constexpr uint16_t kBitOneThresholdUs = 100U; // 位1: 50us低 + 70us高 ≈ 120us
constexpr uint16_t kBitOneMaxUs       = 160U; // 位1最大间隔

constexpr uint8_t kEdgeCount          = 42U; // 1个应答起点 + 40个数据位起点 + 1个结束沿

} // namespace drv::dht22::reg


/*-------- 3. interface ---------------------------------------------------------------------------------------------*/




/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_DHT22_REGS_HPP
