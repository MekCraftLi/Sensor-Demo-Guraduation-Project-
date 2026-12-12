/**
 *******************************************************************************
 * @file    types.hpp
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

#ifndef SENSOR_DEMO_TYPES_HPP
#define SENSOR_DEMO_TYPES_HPP

/*-------- 1. includes and imports -----------------------------------------------------------------------------------*/


/* I. interface */

/* II. OS */

/* III. middlewares */

/* IV. drivers */

/* V. standard lib */
#include <stdint.h>

/*-------- 2. data type ----------------------------------------------------------------------------------------------*/


namespace core {

enum class ComfortLevel : uint8_t {
    Comfort = 0,
    Warm    = 1,
    Cool    = 2,
    Humid   = 3,
    Dry     = 4,
    Alarm   = 5,
};

namespace AlarmBit {
constexpr uint8_t kTemp = 1U << 0;
constexpr uint8_t kHumi = 1U << 1;
constexpr uint8_t kLux  = 1U << 2;
}

namespace OnlineBit {
constexpr uint8_t kDht22  = 1U << 0;
constexpr uint8_t kBh1750 = 1U << 1;
constexpr uint8_t kBmp280 = 1U << 2;
}

namespace DirtyBit {
constexpr uint16_t kTemp      = 1U << 0;
constexpr uint16_t kHumi      = 1U << 1;
constexpr uint16_t kLux       = 1U << 2;
constexpr uint16_t kPres      = 1U << 3;
constexpr uint16_t kDerived   = 1U << 4; // 露点 / 海拔 / 舒适度
constexpr uint16_t kAlarm     = 1U << 5;
constexpr uint16_t kTxDot     = 1U << 6;
constexpr uint16_t kAll       = 0xFFFFU;
}

// 全局统一环境数据快照（由 DataStore 唯一维护，UI 与上位机只读消费）
struct EnvData {
    float        temp_c       = 0.0f;      // 主温度（DHT22 滤波值，掉线时 BMP280 兜底）
    float        bmp_temp_c   = 0.0f;      // BMP280 芯片副温度
    float        humi_rh      = 0.0f;      // 相对湿度 (%RH)
    float        lux          = 0.0f;      // 光照强度 (lx)
    float        pressure_hpa = 1013.25f;  // 大气压强 (hPa)

    float        dew_point_c  = 0.0f;      // 露点温度 (°C)
    int16_t      altitude_m   = 0;         // 相对海拔 (m)
    ComfortLevel comfort      = ComfortLevel::Comfort;

    uint8_t      alarm_bits   = 0U;        // AlarmBit 组合
    uint8_t      online_bits  = 0U;        // OnlineBit 组合
    bool         tx_active    = false;     // TX 心跳灯状态
    uint32_t     last_tick_ms = 0U;
};

// 运行期可配置阈值（支持上位机二进制下发修改）
struct ThresholdConfig {
    float temp_max_c     = 35.0f;
    float temp_min_c     = 0.0f;
    float humi_max_rh    = 80.0f;
    float lux_max        = 2000.0f;
    float p0_hpa         = 1013.25f;
    bool  auto_backlight = true;
};

} // namespace core



/*-------- 3. interface ---------------------------------------------------------------------------------------------*/




/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_TYPES_HPP
