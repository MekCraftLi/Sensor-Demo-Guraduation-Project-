/**
 *******************************************************************************
 * @file    data_store.hpp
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

#ifndef SENSOR_DEMO_DATA_STORE_HPP
#define SENSOR_DEMO_DATA_STORE_HPP

/*-------- 1. includes and imports -----------------------------------------------------------------------------------*/


/* I. interface */
#include "config/sys_params.hpp"
#include "core/types.hpp"
#include "core/utils.hpp"

/* II. OS */

/* III. middlewares */

/* IV. drivers */

/* V. standard lib */
#include <stdint.h>

/*-------- 2. data type ----------------------------------------------------------------------------------------------*/




/*-------- 3. interface ---------------------------------------------------------------------------------------------*/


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
    const EnvData& data() const noexcept { return data_; }
    const ThresholdConfig& thresholds() const noexcept { return thresholds_; }

    // 脏标记管理（供 UiPresenter 消费）
    uint16_t peekDirty() const noexcept { return dirty_mask_; }
    uint16_t takeDirty() noexcept {
        const uint16_t m = dirty_mask_;
        dirty_mask_      = 0U;
        return m;
    }

  private:
    void recomputeDerivedAndAlarm() noexcept;

    EnvData data_{};
    ThresholdConfig thresholds_{};
    MovingAvg<float, cfg::sys::kFilterOrder> temp_ma_{};
    MovingAvg<float, cfg::sys::kFilterOrder> humi_ma_{};
    MovingAvg<float, cfg::sys::kFilterOrder> lux_ma_{};
    MovingAvg<float, cfg::sys::kFilterOrder> pres_ma_{};
    uint16_t dirty_mask_ = DirtyBit::kAll;
};

} // namespace core



/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_DATA_STORE_HPP
