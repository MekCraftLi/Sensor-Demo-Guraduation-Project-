#pragma once

#include <stdint.h>
#include "stm32f1xx_hal.h"
#include "config/board_pins.hpp"

namespace core::hal {

// 毫秒级计时与延时（纯 HAL API）
inline uint32_t nowMs() noexcept {
    return HAL_GetTick();
}

inline void delayMs(uint32_t ms) noexcept {
    HAL_Delay(ms);
}

// 基于 TIM6 HAL 的微秒级计时器 (1 MHz = 1 us/tick)
void     initMicrosTimer() noexcept;
uint16_t nowUs() noexcept;
void     delayUs(uint32_t us) noexcept;

// 统一 HAL GPIO 读写辅助
inline void writePin(GPIO_TypeDef* port, uint16_t pin, bool high) noexcept {
    HAL_GPIO_WritePin(port, pin, high ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

inline bool readPin(GPIO_TypeDef* port, uint16_t pin) noexcept {
    return HAL_GPIO_ReadPin(port, pin) == GPIO_PIN_SET;
}

inline void writeLcdCs(bool high) noexcept {
    writePin(cfg::board::kLcdCsPort, cfg::board::kLcdCsPin, high);
}

inline void writeLcdDc(bool high) noexcept {
    writePin(cfg::board::kLcdDcPort, cfg::board::kLcdDcPin, high);
}

inline void writeLed(bool high) noexcept {
    writePin(cfg::board::kLedPort, cfg::board::kLedPin, high);
}

} // namespace core::hal
