#pragma once

#include <stdint.h>
#include "core/hal_io.hpp"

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
