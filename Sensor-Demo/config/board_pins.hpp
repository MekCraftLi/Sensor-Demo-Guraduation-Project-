#pragma once

#include <stdint.h>
#include "stm32f1xx.h"

namespace cfg::board {

// 系统时钟（来自 CubeMX 72 MHz PLL 配置）
constexpr uint32_t kSysClkHz  = 72'000'000UL;
constexpr uint32_t kApb1ClkHz = 36'000'000UL;
constexpr uint32_t kApb2ClkHz = 72'000'000UL;

// 1.54" 240x240 SPI3 彩屏控制引脚（LXBF103ZE-P1 FPC1）
constexpr uintptr_t kLcdCsPortAddr = GPIOD_BASE;
constexpr uint16_t  kLcdCsPinMask  = (1U << 11);  // PD11

constexpr uintptr_t kLcdDcPortAddr = GPIOD_BASE;
constexpr uint16_t  kLcdDcPinMask  = (1U << 12);  // PD12

constexpr uintptr_t kLcdBlPortAddr = GPIOD_BASE;
constexpr uint16_t  kLcdBlPinMask  = (1U << 13);  // PD13 (TIM4_CH2 Remap PWM)
constexpr uint16_t  kBacklightArr  = 999U;        // 1 kHz PWM 分辨率 0..1000

// 板载用户 LED（低电平点亮）
constexpr uintptr_t kLedPortAddr   = GPIOC_BASE;
constexpr uint16_t  kLedPinMask    = (1U << 13);  // PC13

// DHT22 单总线（PA1 = TIM2_CH2 + DMA1_Channel7）
constexpr uintptr_t kDhtPortAddr   = GPIOA_BASE;
constexpr uint16_t  kDhtPinMask    = (1U << 1);   // PA1
constexpr uint8_t   kDhtPinNum     = 1U;

// I2C1（PB6=SCL, PB7=SDA，共用 BMP280 + BH1750）
constexpr uint32_t  kI2c1ClockHz   = 100'000UL;   // 标准 100 kHz，长杜邦线更稳

} // namespace cfg::board
