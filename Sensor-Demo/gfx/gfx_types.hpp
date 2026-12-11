#pragma once

#include <stdint.h>

namespace gfx {

struct Rect {
    uint16_t x;
    uint16_t y;
    uint16_t w;
    uint16_t h;
};

struct StaticRect {
    Rect     rect;
    uint16_t color;
};

enum class Align : uint8_t {
    Left,
    Center,
    Right,
};

struct Glyph4 {
    uint8_t  code;
    uint8_t  w;
    uint8_t  h;
    int8_t   x_off;
    int8_t   y_off;
    uint8_t  advance;
    uint16_t offset;
};

struct Font4 {
    uint8_t        line_height;
    uint8_t        glyph_count;
    const Glyph4*  glyphs;
    const uint8_t* bitmap;
};

// 大端字节序转换（8-bit SPI3 DMA 直接发送给 ST7789）
constexpr inline uint16_t toWire565(uint16_t c) noexcept {
    return static_cast<uint16_t>((c << 8U) | (c >> 8U));
}

// 4-bit 抗锯齿 Alpha 混合 (alpha: 0..15)，返回标准 RGB565
constexpr inline uint16_t blend565(uint16_t fg, uint16_t bg, uint8_t alpha4) noexcept {
    if (alpha4 == 0U)  return bg;
    if (alpha4 == 15U) return fg;
    const uint32_t inv = 15U - alpha4;
    const uint32_t r = (((fg >> 11U) & 0x1FU) * alpha4 + ((bg >> 11U) & 0x1FU) * inv + 7U) / 15U;
    const uint32_t g = (((fg >> 5U)  & 0x3FU) * alpha4 + ((bg >> 5U)  & 0x3FU) * inv + 7U) / 15U;
    const uint32_t b = (( fg         & 0x1FU) * alpha4 + ( bg         & 0x1FU) * inv + 7U) / 15U;
    return static_cast<uint16_t>((r << 11U) | (g << 5U) | b);
}

} // namespace gfx
