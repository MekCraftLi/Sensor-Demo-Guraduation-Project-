#pragma once

#include <stdint.h>
#include "gfx/gfx_types.hpp"
#include "drivers/st7789.hpp"
#include "config/sys_params.hpp"

namespace gfx {

// 最小化中层渲染器：单行条带无闪烁离屏混合 + HAL SPI3 DMA 推送
class SlotRenderer {
public:
    explicit SlotRenderer(drv::St7789& lcd) noexcept : lcd_(lcd) {}

    void fillRect(const Rect& r, uint16_t color) noexcept;
    void fillPillWithText(const Rect& r, uint16_t outer_bg, uint16_t pill_bg,
                          uint16_t text_fg, const Font4& font, const char* text) noexcept;
    void fillCircleInBox(const Rect& box, uint16_t bg, uint16_t dot_color) noexcept;
    void drawTextBox(const Rect& box, uint16_t bg, uint16_t fg,
                     const Font4& font, const char* text, Align align = Align::Left,
                     bool append_degree_ring = false, uint16_t degree_color = 0U) noexcept;

private:
    const Glyph4* findGlyph(const Font4& font, char c) const noexcept;
    uint16_t      measureTextWidth(const Font4& font, const char* text) const noexcept;

    drv::St7789& lcd_;
    // 片上 SRAM 行条带缓冲（240 * 16 * 2B = 7680 B）
    uint16_t     strip_[cfg::sys::kLcdWidth * cfg::sys::kStripHeight]{};
};

} // namespace gfx
