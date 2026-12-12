/**
 *******************************************************************************
 * @file    bmp280.cpp
 * @brief   BMP280 驱动实现：校准系数解析、Bosch 定点补偿与数据读取
 *******************************************************************************
 * @attention
 *
 * none
 *
 *******************************************************************************
 * @note
 *
 * 补偿算法严格按 Bosch 手册 3.12 节的整数流程实现，避免 MCU 浮点误差。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */


/* ------- define ----------------------------------------------------------------------------------------------------*/




/* ------- include ---------------------------------------------------------------------------------------------------*/

#include "drivers/bmp280.hpp"
#include "core/hal_io.hpp"




/* ------- class prototypes-------------------------------------------------------------------------------------------*/





/* ------- macro -----------------------------------------------------------------------------------------------------*/





/* ------- variables -------------------------------------------------------------------------------------------------*/





/* ------- function implement ----------------------------------------------------------------------------------------*/


namespace drv {

namespace {
/**
 * @brief 读取小端 16 位无符号数
 * @param p 字节指针
 * @return 解析结果
 */
inline uint16_t leU16(const uint8_t* p) noexcept {
    return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8U);
}

/**
 * @brief 读取小端 16 位有符号数
 * @param p 字节指针
 * @return 解析结果
 */
inline int16_t leS16(const uint8_t* p) noexcept { return static_cast<int16_t>(leU16(p)); }
} // namespace

/**
 * @brief 软复位器件
 * @return 是否复位成功
 */
bool Bmp280::softReset() noexcept {
    if (!bus_.writeReg(cfg_.addr7, bmp280::reg::kReset, bmp280::reg::kSoftReset)) {
        return false;
    }
    core::hal::delayMs(5U);
    return true;
}

/**
 * @brief 校验芯片并读取校准系数后写入测量配置
 * @param cfg 初始化参数
 * @return 是否初始化成功
 */
bool Bmp280::init(const Config& cfg) noexcept {
    cfg_       = cfg;
    online_    = false;

    uint8_t id = 0U;
    if (!bus_.readRegs(cfg_.addr7, bmp280::reg::kId, &id, 1U) || id != bmp280::reg::kChipId) {
        return false;
    }

    (void)softReset();

    // 读取 24 字节出厂校准系数 (0x88..0x9F)
    uint8_t raw[24]{};
    if (!bus_.readRegs(cfg_.addr7, bmp280::reg::kCalibStart, raw, sizeof(raw))) {
        return false;
    }
    calib_.dig_T1            = leU16(&raw[0]);
    calib_.dig_T2            = leS16(&raw[2]);
    calib_.dig_T3            = leS16(&raw[4]);
    calib_.dig_P1            = leU16(&raw[6]);
    calib_.dig_P2            = leS16(&raw[8]);
    calib_.dig_P3            = leS16(&raw[10]);
    calib_.dig_P4            = leS16(&raw[12]);
    calib_.dig_P5            = leS16(&raw[14]);
    calib_.dig_P6            = leS16(&raw[16]);
    calib_.dig_P7            = leS16(&raw[18]);
    calib_.dig_P8            = leS16(&raw[20]);
    calib_.dig_P9            = leS16(&raw[22]);

    const uint8_t config_val = bmp280::reg::packConfig(cfg_.standby, cfg_.filter);
    const uint8_t ctrl_val   = bmp280::reg::packCtrlMeas(cfg_.osrs_t, cfg_.osrs_p, cfg_.mode);

    if (!bus_.writeReg(cfg_.addr7, bmp280::reg::kConfig, config_val)) {
        return false;
    }
    if (!bus_.writeReg(cfg_.addr7, bmp280::reg::kCtrlMeas, ctrl_val)) {
        return false;
    }

    online_ = true;
    return true;
}

/**
 * @brief Bosch 手册 3.12 节官方 32-bit 定点温度补偿
 * @param adc_T 温度 ADC 原始值
 * @return 温度，单位 0.01 °C
 */
int32_t Bmp280::compensateTempInt32(int32_t adc_T) noexcept {
    const int32_t var1 =
        ((((adc_T >> 3) - (static_cast<int32_t>(calib_.dig_T1) << 1))) * static_cast<int32_t>(calib_.dig_T2)) >> 11;
    const int32_t tmp  = ((adc_T >> 4) - static_cast<int32_t>(calib_.dig_T1));
    const int32_t var2 = (((tmp * tmp) >> 12) * static_cast<int32_t>(calib_.dig_T3)) >> 14;
    t_fine_            = var1 + var2;
    return (t_fine_ * 5 + 128) >> 8;
}

/**
 * @brief Bosch 手册 3.12 节官方 64-bit 高精度气压补偿
 * @param adc_P 气压 ADC 原始值
 * @return 气压，Q24.8 格式（Pa）
 */
uint32_t Bmp280::compensatePressInt64(int32_t adc_P) const noexcept {
    int64_t var1 = static_cast<int64_t>(t_fine_) - 128000;
    int64_t var2 = var1 * var1 * static_cast<int64_t>(calib_.dig_P6);
    var2         = var2 + ((var1 * static_cast<int64_t>(calib_.dig_P5)) << 17);
    var2         = var2 + (static_cast<int64_t>(calib_.dig_P4) << 35);
    var1         = ((var1 * var1 * static_cast<int64_t>(calib_.dig_P3)) >> 8) +
                   ((var1 * static_cast<int64_t>(calib_.dig_P2)) << 12);
    var1         = (((static_cast<int64_t>(1) << 47) + var1) * static_cast<int64_t>(calib_.dig_P1)) >> 33;
    if (var1 == 0) {
        return 0U;
    }
    int64_t p = 1048576 - adc_P;
    p         = (((p << 31) - var2) * 3125) / var1;
    var1      = (static_cast<int64_t>(calib_.dig_P9) * (p >> 13) * (p >> 13)) >> 25;
    var2      = (static_cast<int64_t>(calib_.dig_P8) * p) >> 19;
    p         = ((p + var1 + var2) >> 8) + (static_cast<int64_t>(calib_.dig_P7) << 4);
    return static_cast<uint32_t>(p);
}

/**
 * @brief 读取一次温度与气压
 * @param out 输出测量结果
 * @return 是否读取成功
 */
bool Bmp280::read(Reading& out) noexcept {
    // 手册 3.9 节：一次性突发读出 0xF7..0xFC 共 6 字节，防止高低字节跨帧错位
    uint8_t buf[6]{};
    if (!bus_.readRegs(cfg_.addr7, bmp280::reg::kPressMsb, buf, sizeof(buf))) {
        online_ = false;
        return false;
    }

    const int32_t adc_P   = (static_cast<int32_t>(buf[0]) << 12) | (static_cast<int32_t>(buf[1]) << 4) |
                            (static_cast<int32_t>(buf[2]) >> 4);
    const int32_t adc_T   = (static_cast<int32_t>(buf[3]) << 12) | (static_cast<int32_t>(buf[4]) << 4) |
                            (static_cast<int32_t>(buf[5]) >> 4);

    // 必须先算温度更新 t_fine_，再算气压
    const int32_t t_x100  = compensateTempInt32(adc_T);
    const uint32_t p_q248 = compensatePressInt64(adc_P);

    out.temp_c            = static_cast<float>(t_x100) * 0.01f;
    out.pressure_hpa      = (static_cast<float>(p_q248) / 256.0f) * 0.01f;
    online_               = true;
    return true;
}

} // namespace drv
