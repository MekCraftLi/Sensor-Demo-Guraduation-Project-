#pragma once

#include <stdint.h>

namespace drv::bh1750::reg {

// 7-bit I2C 地址（ADDR=L -> 0x23, ADDR=H -> 0x5C）
constexpr uint8_t kAddrLow  = 0x23U;
constexpr uint8_t kAddrHigh = 0x5CU;

// 指令集（源自 BH1750FVI.pdf P5，每条指令写入后必须有 STOP）
enum class Opcode : uint8_t {
    PowerDown    = 0x00U,
    PowerOn      = 0x01U,
    Reset        = 0x07U,
    ContHRes     = 0x10U, // 1 lx 分辨率, 典型 120ms (最大 180ms), 抑制 50/60Hz 闪烁
    ContHRes2    = 0x11U, // 0.5 lx 分辨率, 典型 120ms
    ContLRes     = 0x13U, // 4 lx 分辨率, 典型 16ms
    OneTimeHRes  = 0x20U,
    OneTimeHRes2 = 0x21U,
    OneTimeLRes  = 0x23U,
};

constexpr uint8_t kMtregMin     = 31U;
constexpr uint8_t kMtregDefault = 69U;
constexpr uint8_t kMtregMax     = 254U;

constexpr uint8_t packMtregHigh(uint8_t mtreg) noexcept {
    return static_cast<uint8_t>(0x40U | ((mtreg >> 5U) & 0x07U));
}

constexpr uint8_t packMtregLow(uint8_t mtreg) noexcept { return static_cast<uint8_t>(0x60U | (mtreg & 0x1FU)); }

} // namespace drv::bh1750::reg
