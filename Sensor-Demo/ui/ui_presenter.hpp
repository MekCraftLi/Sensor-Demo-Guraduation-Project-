#pragma once

#include <stdint.h>
#include "core/types.hpp"
#include "gfx/slot_renderer.hpp"

namespace ui {

// 上层视图更新器：监听 DataStore 脏位，仅刷新真正发生变化的 V3-C 槽位
class UiPresenter {
public:
    explicit UiPresenter(gfx::SlotRenderer& renderer) noexcept : r_(renderer) {}

    void drawStaticFrame() noexcept;
    void render(const core::EnvData& data, uint16_t dirty_mask, bool force_all = false) noexcept;

private:
    void drawTopBar(const core::EnvData& d, bool full_bar) noexcept;
    void drawTempVal(const core::EnvData& d) noexcept;
    void drawTempScale(const core::EnvData& d) noexcept;
    void drawHumiCell(const core::EnvData& d) noexcept;
    void drawLuxCell(const core::EnvData& d) noexcept;
    void drawPresAndAlt(const core::EnvData& d) noexcept;

    gfx::SlotRenderer& r_;

    // 上次已渲染快照（避免浮点微抖动引起无意义刷屏）
    int16_t            last_temp_x10_  = -9999;
    int16_t            last_humi_int_  = -999;
    int32_t            last_lux_int_   = -1;
    int32_t            last_pres_x10_  = -1;
    int16_t            last_dew_int_   = -999;
    int16_t            last_alt_m_     = -9999;
    uint8_t            last_steps_     = 0xFFU;
    uint8_t            last_alarm_     = 0xFFU;
    core::ComfortLevel last_comfort_   = core::ComfortLevel::Alarm;
    bool               last_tx_active_ = false;
};

} // namespace ui
