/**
 *******************************************************************************
 * @file    types.hpp
 * @brief   全局数据类型：舒适度、报警/在线/脏位与环境数据快照
 *******************************************************************************
 * @attention
 *
 * EnvData 是 UI、DataStore 与通信模块共享的唯一快照结构，字段顺序变更需同步上位机协议。
 *
 *******************************************************************************
 * @note
 *
 * 位掩码统一使用 uint8_t/uint16_t 组合，避免位域在不同编译器下的布局差异。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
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

/**
 * @brief 环境舒适度状态
 */
enum class ComfortLevel : uint8_t {
    Comfort = 0, // 舒适
    Warm    = 1, // 偏热
    Cool    = 2, // 偏冷
    Humid   = 3, // 潮湿
    Dry     = 4, // 干燥
    Alarm   = 5, // 任一指标超限
};

/**
 * @brief 报警位定义
 */
namespace AlarmBit {
constexpr uint8_t kTemp = 1U << 0; // 温度超限
constexpr uint8_t kHumi = 1U << 1; // 湿度超限
constexpr uint8_t kLux  = 1U << 2; // 光照超限
} // namespace AlarmBit

/**
 * @brief 传感器在线位定义
 */
namespace OnlineBit {
constexpr uint8_t kDht22  = 1U << 0; // DHT22 在线
constexpr uint8_t kBh1750 = 1U << 1; // BH1750 在线
constexpr uint8_t kBmp280 = 1U << 2; // BMP280 在线
} // namespace OnlineBit

/**
 * @brief 脏位定义（供局部刷新消费）
 */
namespace DirtyBit {
constexpr uint16_t kTemp    = 1U << 0; // 温度变化
constexpr uint16_t kHumi    = 1U << 1; // 湿度变化
constexpr uint16_t kLux     = 1U << 2; // 光照变化
constexpr uint16_t kPres    = 1U << 3; // 气压变化
constexpr uint16_t kDerived = 1U << 4; // 露点 / 海拔 / 舒适度
constexpr uint16_t kAlarm   = 1U << 5; // 报警状态变化
constexpr uint16_t kTxDot   = 1U << 6; // TX 心跳点变化
constexpr uint16_t kAll     = 0xFFFFU; // 全量刷新
} // namespace DirtyBit

/**
 * @brief 全局统一环境数据快照
 *
 * 由 DataStore 唯一维护，UI 与上位机只读消费。
 */
struct EnvData {
    float temp_c          = 0.0f;     // 主温度（DHT22 滤波值，掉线时 BMP280 兜底）
    float bmp_temp_c      = 0.0f;     // BMP280 芯片副温度
    float humi_rh         = 0.0f;     // 相对湿度 (%RH)
    float lux             = 0.0f;     // 光照强度 (lx)
    float pressure_hpa    = 1013.25f; // 大气压强 (hPa)

    float dew_point_c     = 0.0f;                  // 露点温度 (°C)
    int16_t altitude_m    = 0;                     // 相对海拔 (m)
    ComfortLevel comfort  = ComfortLevel::Comfort; // 舒适度

    uint8_t alarm_bits    = 0U;    // AlarmBit 组合
    uint8_t online_bits   = 0U;    // OnlineBit 组合
    bool tx_active        = false; // TX 心跳灯状态
    uint32_t last_tick_ms = 0U;    // 最近一次数据更新时间戳
};

/**
 * @brief 运行期可配置阈值（支持上位机二进制下发修改）
 */
struct ThresholdConfig {
    float temp_max_c    = 35.0f;    // 温度上限 (°C)
    float temp_min_c    = 0.0f;     // 温度下限 (°C)
    float humi_max_rh   = 80.0f;    // 湿度上限 (%RH)
    float lux_max       = 2000.0f;  // 光照上限 (lx)
    float p0_hpa        = 1013.25f; // 海平面参考气压 (hPa)
    bool auto_backlight = true;     // 是否启用自适应背光
};

} // namespace core


/*-------- 3. interface ---------------------------------------------------------------------------------------------*/




/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_TYPES_HPP
