/**
 *******************************************************************************
 * @file    default_thresholds.hpp
 * @brief   出厂默认阈值与自适应背光亮度范围
 *******************************************************************************
 * @attention
 *
 * none
 *
 *******************************************************************************
 * @note
 *
 * 运行期阈值可由上位机二进制命令覆盖，本文件仅作为上电初始值。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */
/* Define to prevent recursive inclusion -----------------------------------------------------------------------------*/

#ifndef SENSOR_DEMO_DEFAULT_THRESHOLDS_HPP
#define SENSOR_DEMO_DEFAULT_THRESHOLDS_HPP

/*-------- 1. includes and imports -----------------------------------------------------------------------------------*/


/* I. interface */
#include "core/types.hpp"

/* II. OS */

/* III. middlewares */

/* IV. drivers */

/* V. standard lib */


/*-------- 2. data type ----------------------------------------------------------------------------------------------*/




/*-------- 3. interface ---------------------------------------------------------------------------------------------*/



namespace cfg::defaults {

/**
 * @brief 出厂默认运行期业务阈值
 */
// 运行中可由 PC 上位机二进制命令动态覆盖
constexpr core::ThresholdConfig kThresholds = {
    35.0f,    // temp_max_c
    0.0f,     // temp_min_c
    80.0f,    // humi_max_rh
    2000.0f,  // lux_max
    1013.25f, // p0_hpa
    true,     // auto_backlight
};

/**
 * @brief 自适应背光亮度范围（千分比 0..1000）
 */
constexpr uint16_t kBacklightMinPermille = 180U;
constexpr uint16_t kBacklightMaxPermille = 950U;

} // namespace cfg::defaults


/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_DEFAULT_THRESHOLDS_HPP
