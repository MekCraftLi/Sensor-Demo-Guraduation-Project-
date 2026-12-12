/**
 *******************************************************************************
 * @file    hal_io.hpp
 * @brief   HAL 底层 I/O 抽象：毫秒/微秒计时、GPIO 读写与 LCD 控制
 *******************************************************************************
 * @attention
 *
 * initMicrosTimer() 必须在任何 nowUs()/delayUs() 调用之前执行。
 *
 *******************************************************************************
 * @note
 *
 * 全部为内联或零开销转发，保持与 HAL 驱动同层，不引入额外抽象成本。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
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

/**
 * @brief 获取系统毫秒计数
 * @return HAL 节拍计数（ms），约 49.7 天回绕
 */
inline uint32_t nowMs() noexcept { return HAL_GetTick(); }

/**
 * @brief 毫秒级阻塞延时
 * @param ms 延时长度（ms）
 */
inline void delayMs(uint32_t ms) noexcept { HAL_Delay(ms); }

/**
 * @brief 初始化 TIM6 微秒计时器（1 MHz = 1 us/tick）
 */
void initMicrosTimer() noexcept;

/**
 * @brief 读取微秒计数器
 * @return 当前计数值（us），16 位回绕
 */
uint16_t nowUs() noexcept;

/**
 * @brief 微秒级忙等延时（自动分段，支持任意长度）
 * @param us 延时长度（us）
 */
void delayUs(uint32_t us) noexcept;

/**
 * @brief 写 GPIO 电平
 * @param port 端口
 * @param pin 引脚掩码
 * @param high true 输出高电平
 */
inline void writePin(GPIO_TypeDef* port, uint16_t pin, bool high) noexcept {
    HAL_GPIO_WritePin(port, pin, high ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/**
 * @brief 读 GPIO 电平
 * @param port 端口
 * @param pin 引脚掩码
 * @return true 表示高电平
 */
inline bool readPin(GPIO_TypeDef* port, uint16_t pin) noexcept { return HAL_GPIO_ReadPin(port, pin) == GPIO_PIN_SET; }

/**
 * @brief 控制 LCD 片选
 * @param high true 取消片选
 */
inline void writeLcdCs(bool high) noexcept { writePin(cfg::board::kLcdCsPort, cfg::board::kLcdCsPin, high); }

/**
 * @brief 控制 LCD 数据/命令选择
 * @param high true 表示数据，false 表示命令
 */
inline void writeLcdDc(bool high) noexcept { writePin(cfg::board::kLcdDcPort, cfg::board::kLcdDcPin, high); }

/**
 * @brief 控制板载 LED
 * @param high true 熄灭（低电平点亮）
 */
inline void writeLed(bool high) noexcept { writePin(cfg::board::kLedPort, cfg::board::kLedPin, high); }

} // namespace core::hal



/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_HAL_IO_HPP
