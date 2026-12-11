#pragma once

#include <stdint.h>

namespace drv::st7789::reg {

enum class Cmd : uint8_t {
    SwReset  = 0x01U,
    SlpOut   = 0x11U,
    InvOn    = 0x21U, // 1.54" IPS 常黑屏需开启反显
    DispOff  = 0x28U,
    DispOn   = 0x29U,
    CaSet    = 0x2AU, // 列地址 X
    RaSet    = 0x2BU, // 行地址 Y
    RamWr    = 0x2CU, // 写显存
    MadCtl   = 0x36U, // 显存方向与 RGB 顺序
    ColMod   = 0x3AU, // 像素色深格式
    PorCtrl  = 0xB2U,
    GCtrl    = 0xB7U,
    VcomS    = 0xBBU,
    LcmCtrl  = 0xC0U,
    VdvVrhEn = 0xC2U,
    VrhS     = 0xC3U,
    VdvS     = 0xC4U,
    FrCtrl2  = 0xC6U,
    PwCtrl1  = 0xD0U,
    PvGamCtrl= 0xE0U,
    NvGamCtrl= 0xE1U,
};

constexpr uint8_t kMadCtlNormal = 0x00U; // 竖屏正常方向, X/Y 偏移 0
constexpr uint8_t kColModRgb565 = 0x05U; // 16-bit RGB565

} // namespace drv::st7789::reg
