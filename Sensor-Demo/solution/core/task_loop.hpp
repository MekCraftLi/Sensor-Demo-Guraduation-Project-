/**
 *******************************************************************************
 * @file    task_loop.hpp
 * @brief   裸机协作式周期任务器（非阻塞、抗 32 位回绕）
 *******************************************************************************
 * @attention
 *
 * due() 依赖 core::hal::nowMs()，使用前必须完成 HAL 初始化（上电即满足）。
 *
 *******************************************************************************
 * @note
 *
 * 将上一次触发时刻与当前时刻做无符号相减，天然处理 32 位毫秒计数回绕。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */
/* Define to prevent recursive inclusion -----------------------------------------------------------------------------*/

#ifndef SENSOR_DEMO_TASK_LOOP_HPP
#define SENSOR_DEMO_TASK_LOOP_HPP

/*-------- 1. includes and imports -----------------------------------------------------------------------------------*/


/* I. interface */
#include "core/hal_io.hpp"
/* II. OS */

/* III. middlewares */

/* IV. drivers */

/* V. standard lib */

#include <stdint.h>

/*-------- 2. data type ----------------------------------------------------------------------------------------------*/




/*-------- 3. interface ---------------------------------------------------------------------------------------------*/

namespace core {

/**
 * @brief 极简裸机非阻塞周期任务器
 *
 * 直接内联读取系统毫秒计数，首次调用立即到期。
 */
class PeriodicTimer {
  public:
    /**
     * @brief 构造周期任务器
     * @param period_ms 触发周期（ms）
     */
    explicit constexpr PeriodicTimer(uint32_t period_ms) noexcept
        : period_ms_(period_ms), last_ms_(0U), started_(false) {}

    /**
     * @brief 判断本周期是否到期
     * @retval true 已到期（内部自动更新上次触发时刻）
     * @retval false 未到期
     */
    bool due() noexcept {
        const uint32_t now = hal::nowMs();
        if (!started_) {
            started_ = true;
            last_ms_ = now;
            return true;
        }
        if ((now - last_ms_) >= period_ms_) {
            last_ms_ = now;
            return true;
        }
        return false;
    }

    /**
     * @brief 重置计时起点为当前时刻
     */
    void reset() noexcept {
        last_ms_ = hal::nowMs();
        started_ = true;
    }

  private:
    uint32_t period_ms_; // 触发周期
    uint32_t last_ms_;   // 上次触发时刻
    bool started_;       // 是否已首次调用
};

} // namespace core


/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_TASK_LOOP_HPP
