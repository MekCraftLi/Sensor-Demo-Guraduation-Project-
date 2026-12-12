/**
 *******************************************************************************
 * @file    data_store.hpp
 * @brief   全局数据仓库：传感器写入、滑动滤波、衍生量计算与脏位管理
 *******************************************************************************
 * @attention
 *
 * 非线程安全，仅允许在主循环上下文调用；中断内只做数据搬运。
 *
 *******************************************************************************
 * @note
 *
 * 所有写入接口内置换算与脏位标记，UI 只需消费 takeDirty() 即可按需刷新。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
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

/**
 * @brief 全局环境数据仓库
 *
 * 维护唯一 EnvData 快照、滤波窗口与阈值配置，负责衍生量与报警判定。
 */
class DataStore {
  public:
    /**
     * @brief 初始化仓库并载入默认阈值
     * @param defaults 默认阈值配置
     */
    void init(const ThresholdConfig& defaults) noexcept;

    /**
     * @brief 写入 DHT22 温湿度采样（含滤波与离线兜底）
     * @param temp_c 温度（°C）
     * @param humi_rh 相对湿度（%RH）
     * @param online 本次采样是否有效
     */
    void updateDht22(float temp_c, float humi_rh, bool online) noexcept;

    /**
     * @brief 写入 BH1750 照度采样（含滤波）
     * @param lux 照度（lx）
     * @param online 本次采样是否有效
     */
    void updateBh1750(float lux, bool online) noexcept;

    /**
     * @brief 写入 BMP280 气压与副温度采样（含滤波）
     * @param pressure_hpa 气压（hPa）
     * @param bmp_temp_c 芯片温度（°C）
     * @param online 本次采样是否有效
     */
    void updateBmp280(float pressure_hpa, float bmp_temp_c, bool online) noexcept;

    /**
     * @brief 更新 TX 心跳灯状态
     * @param active true 点亮
     */
    void setTxActive(bool active) noexcept;

    /**
     * @brief 更新运行期阈值并重算衍生量与报警
     * @param cfg 新阈值配置
     */
    void setThresholds(const ThresholdConfig& cfg) noexcept;

    /**
     * @brief 只读访问当前数据快照
     * @return 快照引用
     */
    const EnvData& data() const noexcept { return data_; }

    /**
     * @brief 只读访问当前阈值配置
     * @return 阈值引用
     */
    const ThresholdConfig& thresholds() const noexcept { return thresholds_; }

    /**
     * @brief 查看脏位但不清除
     * @return 脏位掩码
     */
    uint16_t peekDirty() const noexcept { return dirty_mask_; }

    /**
     * @brief 取出并清除脏位
     * @return 本次脏位掩码
     */
    uint16_t takeDirty() noexcept {
        const uint16_t m = dirty_mask_;
        dirty_mask_      = 0U;
        return m;
    }

  private:
    /**
     * @brief 重算露点、海拔、报警位与舒适度
     */
    void recomputeDerivedAndAlarm() noexcept;

    EnvData data_{};                                     // 当前数据快照
    ThresholdConfig thresholds_{};                       // 当前阈值
    MovingAvg<float, cfg::sys::kFilterOrder> temp_ma_{}; // 温度滤波
    MovingAvg<float, cfg::sys::kFilterOrder> humi_ma_{}; // 湿度滤波
    MovingAvg<float, cfg::sys::kFilterOrder> lux_ma_{};  // 照度滤波
    MovingAvg<float, cfg::sys::kFilterOrder> pres_ma_{}; // 气压滤波
    uint16_t dirty_mask_ = DirtyBit::kAll;               // 脏位掩码
};

} // namespace core


/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_DATA_STORE_HPP
