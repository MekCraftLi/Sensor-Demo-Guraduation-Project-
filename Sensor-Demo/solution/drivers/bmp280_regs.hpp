/**
 *******************************************************************************
 * @file    bmp280_regs.hpp
 * @brief   BMP280 寄存器地址、过采样/滤波枚举与配置字节打包函数
 *******************************************************************************
 * @attention
 *
 * none
 *
 *******************************************************************************
 * @note
 *
 * 寄存器与枚举取值源自 Bosch BST-BMP280-DS001-19 P24-P30。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */
/* Define to prevent recursive inclusion -----------------------------------------------------------------------------*/

#ifndef SENSOR_DEMO_BMP280_REGS_HPP
#define SENSOR_DEMO_BMP280_REGS_HPP

/*-------- 1. includes and imports -----------------------------------------------------------------------------------*/


/* I. interface */

/* II. OS */

/* III. middlewares */

/* IV. drivers */

/* V. standard lib */
#include <stdint.h>


/*-------- 2. data type ----------------------------------------------------------------------------------------------*/



namespace drv::bmp280::reg {

/**
 * @brief 7-bit I2C 从机地址（SDO 接 GND -> 0x76, SDO 接 VDDIO -> 0x77）
 */
constexpr uint8_t kAddrSdoLow  = 0x76U;
constexpr uint8_t kAddrSdoHigh = 0x77U;

/**
 * @brief 寄存器地址表（源自 BST-BMP280-DS001-19 P24）
 */
constexpr uint8_t kCalibStart  = 0x88U; // 0x88..0x9F 共 24 字节校准参数
constexpr uint8_t kId          = 0xD0U; // 芯片 ID
constexpr uint8_t kReset       = 0xE0U; // 软复位控制
constexpr uint8_t kStatus      = 0xF3U; // 测量状态
constexpr uint8_t kCtrlMeas    = 0xF4U; // 过采样与电源模式
constexpr uint8_t kConfig      = 0xF5U; // 待机时间、IIR 滤波与 SPI 模式
constexpr uint8_t kPressMsb    = 0xF7U; // 0xF7..0xFC 连续 6 字节突发读

/**
 * @brief 特征常量
 */
constexpr uint8_t kChipId      = 0x58U; // BMP280 固定芯片 ID
constexpr uint8_t kSoftReset   = 0xB6U; // 软复位写值

/**
 * @brief 温度/气压过采样倍数
 */
enum class Oversampling : uint8_t {
    Skip = 0U, // 跳过该通道测量
    X1   = 1U, // 1 次采样
    X2   = 2U, // 2 次采样
    X4   = 3U, // 4 次采样
    X8   = 4U, // 8 次采样
    X16  = 5U, // 16 次采样
};

/**
 * @brief 电源模式
 */
enum class PowerMode : uint8_t {
    Sleep  = 0U, // 休眠，不测量
    Forced = 1U, // 单次强制测量，结束后回到休眠
    Normal = 3U, // 周期性连续测量
};

/**
 * @brief IIR 低通滤波系数
 */
enum class IirFilter : uint8_t {
    Off = 0U, // 关闭滤波
    X2  = 1U, // 系数 2
    X4  = 2U, // 系数 4
    X8  = 3U, // 系数 8
    X16 = 4U, // 系数 16
};

/**
 * @brief Normal 模式待机时间
 */
enum class StandbyTime : uint8_t {
    Ms0_5  = 0U, // 0.5 ms
    Ms62_5 = 1U, // 62.5 ms
    Ms125  = 2U, // 125 ms
    Ms250  = 3U, // 250 ms
    Ms500  = 4U, // 500 ms
    Ms1000 = 5U, // 1000 ms
    Ms2000 = 6U, // 2000 ms
    Ms4000 = 7U, // 4000 ms
};

/**
 * @brief 打包 ctrl_meas 寄存器字节
 * @param osrs_t 温度过采样
 * @param osrs_p 气压过采样
 * @param mode 电源模式
 * @return ctrl_meas 寄存器值
 */
constexpr uint8_t packCtrlMeas(Oversampling osrs_t, Oversampling osrs_p, PowerMode mode) noexcept {
    return static_cast<uint8_t>((static_cast<uint8_t>(osrs_t) << 5U) | (static_cast<uint8_t>(osrs_p) << 2U) |
                                static_cast<uint8_t>(mode));
}

/**
 * @brief 打包 config 寄存器字节
 * @param t_sb 待机时间
 * @param filter IIR 滤波系数
 * @param spi3w 是否启用 SPI 三线模式
 * @return config 寄存器值
 */
constexpr uint8_t packConfig(StandbyTime t_sb, IirFilter filter, bool spi3w = false) noexcept {
    return static_cast<uint8_t>((static_cast<uint8_t>(t_sb) << 5U) | (static_cast<uint8_t>(filter) << 2U) |
                                (spi3w ? 1U : 0U));
}

} // namespace drv::bmp280::reg


/*-------- 3. interface ---------------------------------------------------------------------------------------------*/




/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_BMP280_REGS_HPP
