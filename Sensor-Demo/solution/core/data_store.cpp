/**
 *******************************************************************************
 * @file    data_store.cpp
 * @brief   数据仓库实现：滤波写入、DHT22 掉线兜底、衍生量与报警判定
 *******************************************************************************
 * @attention
 *
 * none
 *
 *******************************************************************************
 * @note
 *
 * 露点采用 Magnus 公式，海拔采用国际气压高度公式，结果均做四舍五入取整。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */


/* ------- define ----------------------------------------------------------------------------------------------------*/




/* ------- include ---------------------------------------------------------------------------------------------------*/

#include "core/data_store.hpp"
#include "core/hal_io.hpp"
#include <math.h>




/* ------- class prototypes-------------------------------------------------------------------------------------------*/





/* ------- macro -----------------------------------------------------------------------------------------------------*/





/* ------- variables -------------------------------------------------------------------------------------------------*/





/* ------- function implement ----------------------------------------------------------------------------------------*/


namespace core {

/**
 * @brief 初始化仓库并载入默认阈值
 * @param defaults 默认阈值配置
 */
void DataStore::init(const ThresholdConfig& defaults) noexcept {
    data_       = EnvData{};
    thresholds_ = defaults;
    temp_ma_.reset();
    humi_ma_.reset();
    lux_ma_.reset();
    pres_ma_.reset();
    dirty_mask_ = DirtyBit::kAll;
}

/**
 * @brief 写入 DHT22 温湿度采样
 * @param temp_c 温度
 * @param humi_rh 相对湿度
 * @param online 本次采样是否有效
 */
void DataStore::updateDht22(float temp_c, float humi_rh, bool online) noexcept {
    if (online) {
        data_.online_bits |= OnlineBit::kDht22;
        data_.temp_c  = temp_ma_.push(temp_c);
        data_.humi_rh = humi_ma_.push(humi_rh);
        dirty_mask_ |= (DirtyBit::kTemp | DirtyBit::kHumi);
    } else {
        data_.online_bits &= static_cast<uint8_t>(~OnlineBit::kDht22);
        // DHT22 离线时自动由 BMP280 副温度兜底
        if (data_.online_bits & OnlineBit::kBmp280) {
            data_.temp_c = data_.bmp_temp_c;
            dirty_mask_ |= DirtyBit::kTemp;
        }
    }
    data_.last_tick_ms = hal::nowMs();
    recomputeDerivedAndAlarm();
}

/**
 * @brief 写入 BH1750 照度采样
 * @param lux 照度
 * @param online 本次采样是否有效
 */
void DataStore::updateBh1750(float lux, bool online) noexcept {
    if (online) {
        data_.online_bits |= OnlineBit::kBh1750;
        data_.lux = lux_ma_.push(lux);
        dirty_mask_ |= DirtyBit::kLux;
    } else {
        data_.online_bits &= static_cast<uint8_t>(~OnlineBit::kBh1750);
    }
    data_.last_tick_ms = hal::nowMs();
    recomputeDerivedAndAlarm();
}

/**
 * @brief 写入 BMP280 气压与副温度采样
 * @param pressure_hpa 气压
 * @param bmp_temp_c 芯片温度
 * @param online 本次采样是否有效
 */
void DataStore::updateBmp280(float pressure_hpa, float bmp_temp_c, bool online) noexcept {
    if (online) {
        data_.online_bits |= OnlineBit::kBmp280;
        data_.pressure_hpa = pres_ma_.push(pressure_hpa);
        data_.bmp_temp_c   = bmp_temp_c;
        if ((data_.online_bits & OnlineBit::kDht22) == 0U) {
            data_.temp_c = bmp_temp_c;
            dirty_mask_ |= DirtyBit::kTemp;
        }
        dirty_mask_ |= DirtyBit::kPres;
    } else {
        data_.online_bits &= static_cast<uint8_t>(~OnlineBit::kBmp280);
    }
    data_.last_tick_ms = hal::nowMs();
    recomputeDerivedAndAlarm();
}

/**
 * @brief 更新 TX 心跳灯状态
 * @param active true 点亮
 */
void DataStore::setTxActive(bool active) noexcept {
    if (data_.tx_active != active) {
        data_.tx_active = active;
        dirty_mask_ |= DirtyBit::kTxDot;
    }
}

/**
 * @brief 更新运行期阈值并重算衍生量与报警
 * @param cfg 新阈值配置
 */
void DataStore::setThresholds(const ThresholdConfig& cfg) noexcept {
    thresholds_ = cfg;
    recomputeDerivedAndAlarm();
    dirty_mask_ |= (DirtyBit::kAlarm | DirtyBit::kDerived);
}

/**
 * @brief 重算露点、海拔、报警位与舒适度
 */
void DataStore::recomputeDerivedAndAlarm() noexcept {
    // 1. Magnus 公式估算露点温度 (°C)
    const float rh     = (data_.humi_rh < 1.0f) ? 1.0f : data_.humi_rh;
    constexpr float kA = 17.625f;
    constexpr float kB = 243.04f;
    const float gamma  = logf(rh * 0.01f) + (kA * data_.temp_c) / (kB + data_.temp_c);
    data_.dew_point_c  = (kB * gamma) / (kA - gamma);

    // 2. 国际气压高度公式估算相对海拔 (m)
    const float p0     = (thresholds_.p0_hpa > 800.0f) ? thresholds_.p0_hpa : 1013.25f;
    const float ratio  = data_.pressure_hpa / p0;
    const float alt    = 44330.0f * (1.0f - powf(ratio, 0.190294957f));
    data_.altitude_m   = static_cast<int16_t>(alt >= 0.0f ? (alt + 0.5f) : (alt - 0.5f));

    // 3. 超限报警位判定
    uint8_t alarm      = 0U;
    if (data_.temp_c > thresholds_.temp_max_c || data_.temp_c < thresholds_.temp_min_c) {
        alarm |= AlarmBit::kTemp;
    }
    if (data_.humi_rh > thresholds_.humi_max_rh) {
        alarm |= AlarmBit::kHumi;
    }
    if (data_.lux > thresholds_.lux_max) {
        alarm |= AlarmBit::kLux;
    }

    if (alarm != data_.alarm_bits) {
        data_.alarm_bits = alarm;
        dirty_mask_ |= DirtyBit::kAlarm;
    }

    // 4. 舒适度状态映射
    ComfortLevel lvl = ComfortLevel::Comfort;
    if (alarm != 0U) {
        lvl = ComfortLevel::Alarm;
    } else if (data_.temp_c > 30.0f) {
        lvl = ComfortLevel::Warm;
    } else if (data_.temp_c < 15.0f) {
        lvl = ComfortLevel::Cool;
    } else if (data_.humi_rh > 70.0f) {
        lvl = ComfortLevel::Humid;
    } else if (data_.humi_rh < 30.0f) {
        lvl = ComfortLevel::Dry;
    }
    data_.comfort = lvl;
    dirty_mask_ |= DirtyBit::kDerived;
}

} // namespace core
