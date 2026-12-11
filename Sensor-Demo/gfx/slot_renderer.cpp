#include "gfx/slot_renderer.hpp"

namespace gfx {

const Glyph4* SlotRenderer::findGlyph(const Font4& font, char c) const noexcept {
    const uint8_t target = static_cast<uint8_t>(c);
    int16_t lo = 0;
    int16_t hi = static_cast<int16_t>(font.glyph_count) - 1;
    while (lo <= hi) {
        const int16_t mid = static_cast<int16_t>((lo + hi) >> 1);
        const uint8_t code = font.glyphs[mid].code;
        if (code == target) return &font.glyphs[mid];
        if (code < target)  lo = mid + 1;
        else                hi = mid - 1;
    }
    return nullptr;
}

uint16_t SlotRenderer::measureTextWidth(const Font4& font, const char* text) const noexcept {
    uint16_t total = 0U;
    for (const char* p = text; *p != '\0'; ++p) {
        if (const Glyph4* g = findGlyph(font, *p)) {
            total = static_cast<uint16_t>(total + g->advance);
        }
    }
    return total;
}

void SlotRenderer::fillRect(const Rect& r, uint16_t color) noexcept {
    if (r.w == 0U || r.h == 0U) return;
    const uint16_t wire = toWire565(color);
    const uint16_t max_rows = static_cast<uint16_t>((cfg::sys::kLcdWidth * cfg::sys::kStripHeight) / r.w);

    uint16_t y_done = 0U;
    while (y_done < r.h) {
        const uint16_t chunk_h = ((r.h - y_done) < max_rows) ? static_cast<uint16_t>(r.h - y_done) : max_rows;
        const size_t pixels = static_cast<size_t>(r.w) * chunk_h;
        lcd_.waitIdle();
        for (size_t i = 0U; i < pixels; ++i) {
            strip_[i] = wire;
        }
        lcd_.setWindow(r.x, static_cast<uint16_t>(r.y + y_done),
                       static_cast<uint16_t>(r.x + r.w - 1U),
                       static_cast<uint16_t>(r.y + y_done + chunk_h - 1U));
        lcd_.pushPixelsDma(strip_, pixels);
        y_done = static_cast<uint16_t>(y_done + chunk_h);
    }
    lcd_.waitIdle();
}

void SlotRenderer::fillCircleInBox(const Rect& box, uint16_t bg, uint16_t dot_color) noexcept {
    if (box.w == 0U || box.h == 0U || (static_cast<size_t>(box.w) * box.h) > (cfg::sys::kLcdWidth * cfg::sys::kStripHeight)) {
        return;
    }
    const uint16_t wire_bg  = toWire565(bg);
    const uint16_t wire_dot = toWire565(dot_color);
    const int16_t  cx2      = static_cast<int16_t>(box.w) - 1;
    const int16_t  cy2      = static_cast<int16_t>(box.h) - 1;
    const int16_t  rad      = (box.w < box.h ? box.w : box.h) - 1;
    const int32_t  r2       = static_cast<int32_t>(rad) * rad;

    lcd_.waitIdle();
    for (uint16_t y = 0U; y < box.h; ++y) {
        const int32_t dy = static_cast<int32_t>(y * 2) - cy2;
        for (uint16_t x = 0U; x < box.w; ++x) {
            const int32_t dx = static_cast<int32_t>(x * 2) - cx2;
            strip_[static_cast<size_t>(y) * box.w + x] = ((dx * dx + dy * dy) <= r2) ? wire_dot : wire_bg;
        }
    }
    lcd_.setWindow(box.x, box.y, static_cast<uint16_t>(box.x + box.w - 1U), static_cast<uint16_t>(box.y + box.h - 1U));
    lcd_.pushPixelsDma(strip_, static_cast<size_t>(box.w) * box.h);
    lcd_.waitIdle();
}

void SlotRenderer::fillPillWithText(const Rect& r, uint16_t outer_bg, uint16_t pill_bg,
                                    uint16_t text_fg, const Font4& font, const char* text) noexcept {
    const size_t pixels = static_cast<size_t>(r.w) * r.h;
    if (pixels == 0U || pixels > (cfg::sys::kLcdWidth * cfg::sys::kStripHeight)) {
        return;
    }
    const uint16_t wire_outer = toWire565(outer_bg);
    const uint16_t wire_pill  = toWire565(pill_bg);
    const int16_t  rad        = static_cast<int16_t>(r.h / 2U);

    lcd_.waitIdle();
    // 1. 填充胶囊形状（左右半圆端点）
    for (uint16_t y = 0U; y < r.h; ++y) {
        const int32_t dy = static_cast<int32_t>(y) - rad;
        int16_t inset = 0;
        for (int16_t dx = rad; dx >= 0; --dx) {
            if ((dx * dx + dy * dy) <= (rad * rad)) {
                inset = static_cast<int16_t>(rad - dx);
                break;
            }
        }
        for (uint16_t x = 0U; x < r.w; ++x) {
            const bool inside = (x >= static_cast<uint16_t>(inset)) &&
                                (x < static_cast<uint16_t>(r.w - inset));
            strip_[static_cast<size_t>(y) * r.w + x] = inside ? wire_pill : wire_outer;
        }
    }

    // 2. 居中混合 4-bit 抗锯齿文字
    const uint16_t tw = measureTextWidth(font, text);
    int16_t pen_x = static_cast<int16_t>((r.w > tw) ? ((r.w - tw) / 2U) : 0U);
    const int16_t pen_y = static_cast<int16_t>((r.h > font.line_height) ? ((r.h - font.line_height) / 2U) : 0U);

    for (const char* p = text; *p != '\0'; ++p) {
        const Glyph4* g = findGlyph(font, *p);
        if (!g) continue;
        const uint8_t* bm = &font.bitmap[g->offset];
        const uint16_t row_bytes = static_cast<uint16_t>((g->w + 1U) >> 1U);
        for (uint8_t gy = 0U; gy < g->h; ++gy) {
            const int16_t py = static_cast<int16_t>(pen_y + g->y_off + gy);
            if (py < 0 || py >= static_cast<int16_t>(r.h)) continue;
            for (uint8_t gx = 0U; gx < g->w; ++gx) {
                const int16_t px = static_cast<int16_t>(pen_x + g->x_off + gx);
                if (px < 0 || px >= static_cast<int16_t>(r.w)) continue;
                const uint8_t packed = bm[static_cast<size_t>(gy) * row_bytes + (gx >> 1U)];
                const uint8_t a4 = (gx & 1U) ? (packed & 0x0FU) : (packed >> 4U);
                if (a4 > 0U) {
                    strip_[static_cast<size_t>(py) * r.w + px] = toWire565(blend565(text_fg, pill_bg, a4));
                }
            }
        }
        pen_x = static_cast<int16_t>(pen_x + g->advance);
    }

    lcd_.setWindow(r.x, r.y, static_cast<uint16_t>(r.x + r.w - 1U), static_cast<uint16_t>(r.y + r.h - 1U));
    lcd_.pushPixelsDma(strip_, pixels);
    lcd_.waitIdle();
}

void SlotRenderer::drawTextBox(const Rect& box, uint16_t bg, uint16_t fg,
                               const Font4& font, const char* text, Align align,
                               bool append_degree_ring, uint16_t degree_color) noexcept {
    if (box.w == 0U || box.h == 0U) return;

    const uint16_t wire_bg = toWire565(bg);
    const uint16_t wire_deg = toWire565(degree_color);
    const uint16_t deg_extra = append_degree_ring ? 14U : 0U;
    const uint16_t tw = static_cast<uint16_t>(measureTextWidth(font, text) + deg_extra);

    int16_t start_x = 0;
    if (align == Align::Center && box.w > tw) {
        start_x = static_cast<int16_t>((box.w - tw) / 2U);
    } else if (align == Align::Right && box.w > tw) {
        start_x = static_cast<int16_t>(box.w - tw);
    }
    const int16_t start_y = static_cast<int16_t>((box.h > font.line_height) ? ((box.h - font.line_height) / 2U) : 0U);

    // 按片上条带分片渲染，确保 56px 大数字也能 0 闪烁完整混合推送
    const uint16_t max_rows = static_cast<uint16_t>((cfg::sys::kLcdWidth * cfg::sys::kStripHeight) / box.w);
    uint16_t y_slice = 0U;
    while (y_slice < box.h) {
        const uint16_t sh = ((box.h - y_slice) < max_rows) ? static_cast<uint16_t>(box.h - y_slice) : max_rows;
        const size_t pixels = static_cast<size_t>(box.w) * sh;

        lcd_.waitIdle();
        for (size_t i = 0U; i < pixels; ++i) {
            strip_[i] = wire_bg;
        }

        int16_t pen_x = start_x;
        for (const char* p = text; *p != '\0'; ++p) {
            const Glyph4* g = findGlyph(font, *p);
            if (!g) continue;
            const uint8_t* bm = &font.bitmap[g->offset];
            const uint16_t row_bytes = static_cast<uint16_t>((g->w + 1U) >> 1U);
            for (uint8_t gy = 0U; gy < g->h; ++gy) {
                const int16_t py = static_cast<int16_t>(start_y + g->y_off + gy);
                if (py < static_cast<int16_t>(y_slice) || py >= static_cast<int16_t>(y_slice + sh)) continue;
                const uint16_t local_y = static_cast<uint16_t>(py - y_slice);
                for (uint8_t gx = 0U; gx < g->w; ++gx) {
                    const int16_t px = static_cast<int16_t>(pen_x + g->x_off + gx);
                    if (px < 0 || px >= static_cast<int16_t>(box.w)) continue;
                    const uint8_t packed = bm[static_cast<size_t>(gy) * row_bytes + (gx >> 1U)];
                    const uint8_t a4 = (gx & 1U) ? (packed & 0x0FU) : (packed >> 4U);
                    if (a4 > 0U) {
                        strip_[static_cast<size_t>(local_y) * box.w + px] = toWire565(blend565(fg, bg, a4));
                    }
                }
            }
            pen_x = static_cast<int16_t>(pen_x + g->advance);
        }

        // 若需要绘制精致圆环度号 '°'（外径 12px，环宽 3px）
        if (append_degree_ring) {
            const int16_t cx = static_cast<int16_t>(pen_x + 7);
            const int16_t cy = static_cast<int16_t>(start_y + 12);
            for (int16_t dy = -6; dy <= 6; ++dy) {
                const int16_t py = static_cast<int16_t>(cy + dy);
                if (py < static_cast<int16_t>(y_slice) || py >= static_cast<int16_t>(y_slice + sh)) continue;
                const uint16_t local_y = static_cast<uint16_t>(py - y_slice);
                for (int16_t dx = -6; dx <= 6; ++dx) {
                    const int16_t px = static_cast<int16_t>(cx + dx);
                    if (px < 0 || px >= static_cast<int16_t>(box.w)) continue;
                    const int16_t d2 = static_cast<int16_t>(dx * dx + dy * dy);
                    if (d2 >= 10 && d2 <= 36) {
                        strip_[static_cast<size_t>(local_y) * box.w + px] = wire_deg;
                    }
                }
            }
        }

        lcd_.setWindow(box.x, static_cast<uint16_t>(box.y + y_slice),
                       static_cast<uint16_t>(box.x + box.w - 1U),
                       static_cast<uint16_t>(box.y + y_slice + sh - 1U));
        lcd_.pushPixelsDma(strip_, pixels);
        y_slice = static_cast<uint16_t>(y_slice + sh);
    }
    lcd_.waitIdle();
}

} // namespace gfx
