#pragma once

#include <stdint.h>
#include "core/types.hpp"
#include "core/utils.hpp"
#include "config/sys_params.hpp"

namespace core {

class DataStore {
public:
    void init(const ThresholdConfig& defaults) noexcept;

    // 传感器数据写入接口（内置滑动平均滤波 + 衍生量计算 + 报警判定）
    void updateDht22(float temp_c, float humi_rh, bool online) noexcept;
    void updateBh1750(float lux, bool online) noexcept;
    void updateBmp280(float pressure_hpa, float bmp_temp_c, bool online) noexcept;

    // 通信心跳与阈值更新
    void setTxActive(bool active) noexcept;
    void setThresholds(const ThresholdConfig& cfg) noexcept;

    // 只读访问视图
    const EnvData&         data() const noexcept       { return data_; }
    const ThresholdConfig& thresholds() const noexcept { return thresholds_; }

    // 脏标记管理（供 UiPresenter 消费）
    uint16_t peekDirty() const noexcept { return dirty_mask_; }
    uint16_t takeDirty() noexcept {
        const uint16_t m = dirty_mask_;
        dirty_mask_ = 0U;
        return m;
    }

private:
    void recomputeDerivedAndAlarm() noexcept;

    EnvData                                  data_{};
    ThresholdConfig                          thresholds_{};
    MovingAvg<float, cfg::sys::kFilterOrder> temp_ma_{};
    MovingAvg<float, cfg::sys::kFilterOrder> humi_ma_{};
    MovingAvg<float, cfg::sys::kFilterOrder> lux_ma_{};
    MovingAvg<float, cfg::sys::kFilterOrder> pres_ma_{};
    uint16_t                                 dirty_mask_ = DirtyBit::kAll;
};

} // namespace core
