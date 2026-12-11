#pragma once

#include <stdint.h>

namespace drv::bmp280::reg {

// 7-bit I2C 从机地址（SDO 接 GND -> 0x76, SDO 接 VDDIO -> 0x77）
constexpr uint8_t kAddrSdoLow  = 0x76U;
constexpr uint8_t kAddrSdoHigh = 0x77U;

// 寄存器地址表（源自 BST-BMP280-DS001-19 P24）
constexpr uint8_t kCalibStart  = 0x88U; // 0x88..0x9F 共 24 字节校准参数
constexpr uint8_t kId          = 0xD0U;
constexpr uint8_t kReset       = 0xE0U;
constexpr uint8_t kStatus      = 0xF3U;
constexpr uint8_t kCtrlMeas    = 0xF4U;
constexpr uint8_t kConfig      = 0xF5U;
constexpr uint8_t kPressMsb    = 0xF7U; // 0xF7..0xFC 连续 6 字节突发读

// 特征常量
constexpr uint8_t kChipId      = 0x58U;
constexpr uint8_t kSoftReset   = 0xB6U;

enum class Oversampling : uint8_t {
    Skip = 0U,
    X1   = 1U,
    X2   = 2U,
    X4   = 3U,
    X8   = 4U,
    X16  = 5U,
};

enum class PowerMode : uint8_t {
    Sleep  = 0U,
    Forced = 1U,
    Normal = 3U,
};

enum class IirFilter : uint8_t {
    Off = 0U,
    X2  = 1U,
    X4  = 2U,
    X8  = 3U,
    X16 = 4U,
};

enum class StandbyTime : uint8_t {
    Ms0_5  = 0U,
    Ms62_5 = 1U,
    Ms125  = 2U,
    Ms250  = 3U,
    Ms500  = 4U,
    Ms1000 = 5U,
    Ms2000 = 6U,
    Ms4000 = 7U,
};

constexpr uint8_t packCtrlMeas(Oversampling osrs_t, Oversampling osrs_p, PowerMode mode) noexcept {
    return static_cast<uint8_t>((static_cast<uint8_t>(osrs_t) << 5U) |
                                (static_cast<uint8_t>(osrs_p) << 2U) |
                                static_cast<uint8_t>(mode));
}

constexpr uint8_t packConfig(StandbyTime t_sb, IirFilter filter, bool spi3w = false) noexcept {
    return static_cast<uint8_t>((static_cast<uint8_t>(t_sb) << 5U) |
                                (static_cast<uint8_t>(filter) << 2U) |
                                (spi3w ? 1U : 0U));
}

} // namespace drv::bmp280::reg
