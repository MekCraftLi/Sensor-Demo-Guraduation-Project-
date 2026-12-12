/**
 *******************************************************************************
 * @file    task_loop.hpp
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

// 极简裸机非阻塞周期任务器（直接内联读 g_sys_ms / uwTick，天然防 32 位回绕）
class PeriodicTimer {
public:
    explicit constexpr PeriodicTimer(uint32_t period_ms) noexcept
        : period_ms_(period_ms), last_ms_(0U), started_(false) {}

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

    void reset() noexcept {
        last_ms_ = hal::nowMs();
        started_ = true;
    }

private:
    uint32_t period_ms_;
    uint32_t last_ms_;
    bool     started_;
};

} // namespace core


/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_TASK_LOOP_HPP
