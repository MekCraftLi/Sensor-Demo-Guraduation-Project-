#pragma once

#include "core/types.hpp"

namespace cfg::defaults {

// 出厂默认运行期业务阈值（运行中可由 PC 上位机二进制命令动态覆盖）
constexpr core::ThresholdConfig kThresholds = {
    35.0f,    // temp_max_c
    0.0f,     // temp_min_c
    80.0f,    // humi_max_rh
    2000.0f,  // lux_max
    1013.25f, // p0_hpa
    true,     // auto_backlight
};

// 自适应背光亮度范围（千分比 0..1000）
constexpr uint16_t kBacklightMinPermille = 180U;
constexpr uint16_t kBacklightMaxPermille = 950U;

} // namespace cfg::defaults
