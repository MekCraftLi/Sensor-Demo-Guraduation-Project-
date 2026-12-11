#pragma once

#include <stdint.h>
#include "stm32f1xx.h"
#include "config/board_pins.hpp"

// SysTick_Handler 中 HAL_IncTick() 递增的全局毫秒计数器（直接内联读取，零函数调用开销）
extern "C" volatile uint32_t uwTick;

namespace core::reg {

// 零开销内联毫秒读取（单条 LDR 指令，替代 HAL_GetTick）
inline uint32_t nowMs() noexcept {
    return uwTick;
}

// 启用 Cortex-M3 DWT 周期计数器（72 MHz 下每周期 13.89 ns）
inline void initDwt() noexcept {
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0U;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

inline uint32_t cycles() noexcept {
    return DWT->CYCCNT;
}

// 精确微秒级延时（基于 DWT->CYCCNT，不占用硬件定时器）
inline void delayUs(uint32_t us) noexcept {
    const uint32_t start = DWT->CYCCNT;
    const uint32_t ticks = us * (cfg::board::kSysClkHz / 1'000'000UL);
    while ((DWT->CYCCNT - start) < ticks) {
        __NOP();
    }
}

// 毫秒级延时（仅用于初始化阶段的芯片上电等待，主循环严禁阻塞调用）
inline void delayMsBlocking(uint32_t ms) noexcept {
    const uint32_t start = nowMs();
    while ((nowMs() - start) < ms) {
        __NOP();
    }
}

// 零开销静态 GPIO 引脚模板（直接写 BSRR/BRR 与读 IDR）
template <uintptr_t PortAddr, uint16_t PinMask>
struct Pin {
    static inline GPIO_TypeDef* port() noexcept {
        return reinterpret_cast<GPIO_TypeDef*>(PortAddr);
    }
    static inline void high() noexcept   { port()->BSRR = PinMask; }
    static inline void low() noexcept    { port()->BRR  = PinMask; }
    static inline void write(bool v) noexcept {
        if (v) high();
        else   low();
    }
    static inline void toggle() noexcept { port()->ODR ^= PinMask; }
    static inline bool read() noexcept   { return (port()->IDR & PinMask) != 0U; }
};

// 直接写 TIM4->CCR2 更新 PD13 LCD 背光 PWM 占空比 (0..1000)
inline void setBacklightPermille(uint16_t permille) noexcept {
    if (permille > cfg::board::kBacklightArr) {
        permille = cfg::board::kBacklightArr;
    }
    TIM4->CCR2 = permille;
}

// 预定义板载控制脚类型
using LcdCsPin = Pin<cfg::board::kLcdCsPortAddr, cfg::board::kLcdCsPinMask>;
using LcdDcPin = Pin<cfg::board::kLcdDcPortAddr, cfg::board::kLcdDcPinMask>;
using LedPin   = Pin<cfg::board::kLedPortAddr,   cfg::board::kLedPinMask>;

} // namespace core::reg
