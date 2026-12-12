/**
 *******************************************************************************
 * @file    board_pins.hpp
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

#ifndef SENSOR_DEMO_BOARD_PINS_HPP
#define SENSOR_DEMO_BOARD_PINS_HPP

/*-------- 1. includes and imports -----------------------------------------------------------------------------------*/


/* I. interface */

/* II. OS */

/* III. middlewares */

/* IV. drivers */
#include "stm32f1xx_hal.h"
/* V. standard lib */


/*-------- 2. data type ----------------------------------------------------------------------------------------------*/




/*-------- 3. interface ---------------------------------------------------------------------------------------------*/


namespace cfg::board {

// 系统时钟（来自 CubeMX 72 MHz PLL 配置）
constexpr uint32_t kSysClkHz          = 72'000'000UL;
constexpr uint16_t kBacklightArr      = 999U; // TIM4_CH2 1 kHz PWM (0..999)

// 1.54" 240x240 SPI3 彩屏控制引脚（LXBF103ZE-P1 FPC1）
inline GPIO_TypeDef* const kLcdCsPort = GPIOD;
constexpr uint16_t kLcdCsPin          = GPIO_PIN_11;

inline GPIO_TypeDef* const kLcdDcPort = GPIOD;
constexpr uint16_t kLcdDcPin          = GPIO_PIN_12;

inline GPIO_TypeDef* const kLcdBlPort = GPIOD;
constexpr uint16_t kLcdBlPin          = GPIO_PIN_13; // TIM4_CH2 Remap

// 板载用户 LED（PC13，低电平点亮）
inline GPIO_TypeDef* const kLedPort   = GPIOC;
constexpr uint16_t kLedPin            = GPIO_PIN_13;

// DHT22 单总线（PA1 = TIM2_CH2 + DMA1_Channel7）
inline GPIO_TypeDef* const kDhtPort   = GPIOA;
constexpr uint16_t kDhtPin            = GPIO_PIN_1;

// I2C 总线引脚（PB6=SCL, PB7=SDA，共用 BMP280 + BH1750）
inline GPIO_TypeDef* const kI2cPort   = GPIOB;
constexpr uint16_t kI2cSclPin         = GPIO_PIN_6;
constexpr uint16_t kI2cSdaPin         = GPIO_PIN_7;

} // namespace cfg::board


/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_BOARD_PINS_HPP
