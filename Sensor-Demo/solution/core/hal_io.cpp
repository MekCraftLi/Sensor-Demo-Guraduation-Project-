/**
 *******************************************************************************
 * @file    hal_io.cpp
 * @brief   TIM6 微秒计时器实现：1 MHz 自由运行计数与忙等延时
 *******************************************************************************
 * @attention
 *
 * TIM6 由本模块独占，其他模块不得重复初始化或修改其分频。
 *
 *******************************************************************************
 * @note
 *
 * nowUs() 返回 16 位计数器，跨回绕的时间差需使用无符号相减。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */


/* ------- define ----------------------------------------------------------------------------------------------------*/




/* ------- include ---------------------------------------------------------------------------------------------------*/

#include "core/hal_io.hpp"




/* ------- class prototypes-------------------------------------------------------------------------------------------*/





/* ------- macro -----------------------------------------------------------------------------------------------------*/





/* ------- variables -------------------------------------------------------------------------------------------------*/



namespace core::hal {

namespace {
TIM_HandleTypeDef g_htim6{}; // TIM6 微秒计时器句柄
}

} // namespace core::hal


/* ------- function implement ----------------------------------------------------------------------------------------*/


namespace core::hal {

/**
 * @brief 初始化并启动 TIM6 微秒计时器
 */
void initMicrosTimer() noexcept {
    __HAL_RCC_TIM6_CLK_ENABLE();

    g_htim6.Instance               = TIM6;
    g_htim6.Init.Prescaler         = static_cast<uint32_t>((cfg::board::kSysClkHz / 1'000'000UL) - 1UL);
    g_htim6.Init.CounterMode       = TIM_COUNTERMODE_UP;
    g_htim6.Init.Period            = 0xFFFFU;
    g_htim6.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    (void)HAL_TIM_Base_Init(&g_htim6);
    (void)HAL_TIM_Base_Start(&g_htim6);
}

/**
 * @brief 读取 TIM6 微秒计数
 * @return 当前计数值（us）
 */
uint16_t nowUs() noexcept { return static_cast<uint16_t>(__HAL_TIM_GET_COUNTER(&g_htim6)); }

/**
 * @brief 微秒级忙等延时
 * @param us 延时长度（us）
 */
void delayUs(uint32_t us) noexcept {
    while (us > 0U) {
        const uint16_t chunk = (us > 30000U) ? 30000U : static_cast<uint16_t>(us);
        const uint16_t start = nowUs();
        while (static_cast<uint16_t>(nowUs() - start) < chunk) {
        }
        us -= chunk;
    }
}

} // namespace core::hal
