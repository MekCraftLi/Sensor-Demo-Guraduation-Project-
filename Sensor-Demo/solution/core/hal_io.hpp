/**
 *******************************************************************************
 * @file    hal_io.hpp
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

#ifndef SENSOR_DEMO_HAL_IO_HPP
#define SENSOR_DEMO_HAL_IO_HPP

/*-------- 1. includes and imports -----------------------------------------------------------------------------------*/





/* I. interface */
#include "config/board_pins.hpp"
/* II. OS */

/* III. middlewares */

/* IV. drivers */
#include "stm32f1xx_hal.h"
/* V. standard lib */
#include <stdint.h>

/*-------- 2. data type ----------------------------------------------------------------------------------------------*/




/*-------- 3. interface ---------------------------------------------------------------------------------------------*/


namespace core::hal {

// 毫秒级计时与延时（纯 HAL API）
inline uint32_t nowMs() noexcept { return HAL_GetTick(); }

inline void delayMs(uint32_t ms) noexcept { HAL_Delay(ms); }

// 基于 TIM6 HAL 的微秒级计时器 (1 MHz = 1 us/tick)
void initMicrosTimer() noexcept;
uint16_t nowUs() noexcept;
void delayUs(uint32_t us) noexcept;

// 统一 HAL GPIO 读写辅助
inline void writePin(GPIO_TypeDef* port, uint16_t pin, bool high) noexcept {
    HAL_GPIO_WritePin(port, pin, high ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

inline bool readPin(GPIO_TypeDef* port, uint16_t pin) noexcept { return HAL_GPIO_ReadPin(port, pin) == GPIO_PIN_SET; }

inline void writeLcdCs(bool high) noexcept { writePin(cfg::board::kLcdCsPort, cfg::board::kLcdCsPin, high); }

inline void writeLcdDc(bool high) noexcept { writePin(cfg::board::kLcdDcPort, cfg::board::kLcdDcPin, high); }

inline void writeLed(bool high) noexcept { writePin(cfg::board::kLedPort, cfg::board::kLedPin, high); }

} // namespace core::hal



/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_HAL_IO_HPP
