/**
 *******************************************************************************
 * @file    hal_io.cpp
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


/* ------- define ----------------------------------------------------------------------------------------------------*/




/* ------- include ---------------------------------------------------------------------------------------------------*/

#include "core/hal_io.hpp"




/* ------- class prototypes-------------------------------------------------------------------------------------------*/





/* ------- macro -----------------------------------------------------------------------------------------------------*/





/* ------- variables -------------------------------------------------------------------------------------------------*/





/* ------- function implement ----------------------------------------------------------------------------------------*/


namespace core::hal {

namespace {
TIM_HandleTypeDef g_htim6{};
}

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

uint16_t nowUs() noexcept { return static_cast<uint16_t>(__HAL_TIM_GET_COUNTER(&g_htim6)); }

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
