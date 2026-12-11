#pragma once

#include <stdint.h>

namespace drv::dht22::reg {

// DHT22 / AM2302 单总线协议时序常量（源自 DHT22_规格书.pdf P1-P3）
constexpr uint32_t kPowerOnStableMs  = 2000U; // 上电稳定等待 >= 2s
constexpr uint32_t kStartLowUs       = 1100U; // 主机拉低 >= 800us，典型 1ms
constexpr uint32_t kCaptureTimeoutMs = 25U;   // 整帧 40-bit 耗时约 5ms，25ms 超时保护

// 下降沿间隔判定门限（TIM2 计数频率 = 1 MHz -> 1 tick = 1 us）
constexpr uint16_t kRespMinUs        = 110U;  // 应答 80us低 + 80us高 ≈ 160us
constexpr uint16_t kRespMaxUs        = 240U;
constexpr uint16_t kBitZeroMinUs     = 55U;   // 位0: 50us低 + 26~28us高 ≈ 77us
constexpr uint16_t kBitOneThresholdUs= 100U;  // 位1: 50us低 + 70us高 ≈ 120us
constexpr uint16_t kBitOneMaxUs      = 160U;

constexpr uint8_t  kEdgeCount        = 42U;   // 1个应答起点 + 40个数据位起点 + 1个结束沿

} // namespace drv::dht22::reg
