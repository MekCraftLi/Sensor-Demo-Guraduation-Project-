/**
 *******************************************************************************
 * @file    bmp280.hpp
 * @brief   BMP280 气压/温度传感器驱动（I2C 接口，Normal 模式，IIR 滤波）
 *******************************************************************************
 * @attention
 *
 * 器件 7-bit 地址由 SDO 引脚决定：SDO 接 GND -> 0x76，SDO 接 VDDIO -> 0x77。
 *
 *******************************************************************************
 * @note
 *
 * 补偿算法采用 Bosch 手册 3.12 节的 32/64-bit 定点实现，全程无浮点运算。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */
/* Define to prevent recursive inclusion -----------------------------------------------------------------------------*/

#ifndef SENSOR_DEMO_BMP280_HPP
#define SENSOR_DEMO_BMP280_HPP

/*-------- 1. includes and imports -----------------------------------------------------------------------------------*/


/* I. interface */

/* II. OS */

/* III. middlewares */

/* IV. drivers */
#include "drivers/bmp280_regs.hpp"
#include "drivers/i2c_bus.hpp"
/* V. standard lib */
#include <stdint.h>


/*-------- 2. data type ----------------------------------------------------------------------------------------------*/




/*-------- 3. interface ---------------------------------------------------------------------------------------------*/



namespace drv {

/**
 * @brief BMP280 气压/温度传感器驱动类
 *
 * 初始化时读取出厂校准参数，读取时一次突发完成温度与气压的原始采样。
 */
class Bmp280 {
  public:
    /**
     * @brief 传感器初始化参数
     */
    struct Config {
        uint8_t addr7                    = bmp280::reg::kAddrSdoLow;        // 7-bit I2C 从机地址
        bmp280::reg::Oversampling osrs_t = bmp280::reg::Oversampling::X2;   // 温度过采样倍数
        bmp280::reg::Oversampling osrs_p = bmp280::reg::Oversampling::X16;  // 气压过采样倍数
        bmp280::reg::PowerMode mode      = bmp280::reg::PowerMode::Normal;  // 电源模式
        bmp280::reg::IirFilter filter    = bmp280::reg::IirFilter::X16;     // IIR 低通滤波系数
        bmp280::reg::StandbyTime standby = bmp280::reg::StandbyTime::Ms250; // Normal 模式待机时间
    };

    /**
     * @brief 一次读取结果
     */
    struct Reading {
        float pressure_hpa = 1013.25f; // 气压（hPa）
        float temp_c       = 0.0f;     // 芯片温度（°C）
    };

    /**
     * @brief 构造函数，绑定已初始化的 I2C 总线
     * @param bus I2C 总线引用
     */
    explicit Bmp280(I2cBus& bus) noexcept : bus_(bus) {}

    /**
     * @brief 校验芯片 ID、读取校准系数并配置测量参数
     * @param cfg 初始化参数
     * @retval true 初始化成功
     * @retval false 芯片 ID 不符或 I2C 通信失败
     */
    bool init(const Config& cfg) noexcept;

    /**
     * @brief 软复位器件（0xB6 写入复位寄存器）
     * @retval true 复位指令写入成功
     * @retval false I2C 通信失败
     */
    bool softReset() noexcept;

    /**
     * @brief 读取一次温度与气压
     * @param out 输出测量结果
     * @retval true 读取成功
     * @retval false I2C 通信失败
     */
    bool read(Reading& out) noexcept;

    /**
     * @brief 查询传感器在线状态
     * @return true 表示最近一次通信成功
     */
    bool isOnline() const noexcept { return online_; }

  private:
    /**
     * @brief 出厂校准系数（0x88..0x9F，共 24 字节）
     */
    struct CalibData {
        uint16_t dig_T1; // 温度补偿基准
        int16_t dig_T2;  // 温度补偿增益
        int16_t dig_T3;  // 温度补偿二阶项
        uint16_t dig_P1; // 气压补偿基准
        int16_t dig_P2;  // 气压补偿一阶项
        int16_t dig_P3;  // 气压补偿二阶项
        int16_t dig_P4;  // 气压补偿三阶项
        int16_t dig_P5;  // 气压补偿四阶项
        int16_t dig_P6;  // 气压补偿五阶项
        int16_t dig_P7;  // 气压补偿偏移项
        int16_t dig_P8;  // 气压补偿线性项
        int16_t dig_P9;  // 气压补偿高阶项
    };

    /**
     * @brief Bosch 32-bit 定点温度补偿
     * @param adc_T 温度 ADC 原始值（20-bit）
     * @return 温度，单位 0.01 °C
     */
    int32_t compensateTempInt32(int32_t adc_T) noexcept;

    /**
     * @brief Bosch 64-bit 高精度气压补偿
     * @param adc_P 气压 ADC 原始值（20-bit）
     * @return 气压，Q24.8 格式（Pa）
     */
    uint32_t compensatePressInt64(int32_t adc_P) const noexcept;

    I2cBus& bus_;            // 外部 I2C 总线
    Config cfg_{};           // 当前运行配置
    CalibData calib_{};      // 出厂校准系数
    int32_t t_fine_ = 0;     // 温度细调值，气压补偿依赖
    bool online_    = false; // 在线标志
};

} // namespace drv


/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_BMP280_HPP
