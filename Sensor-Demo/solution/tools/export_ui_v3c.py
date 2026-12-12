#!/usr/bin/env python3
"""
V3-C (Tokyo Meteo Editorial) Build-Time UI Compiler
Exports:
  - ui/ui_v3c_palette.hpp : constexpr RGB565 palette tokens
  - ui/ui_v3c_fonts.hpp   : 4-bit anti-aliased packed glyph bitmaps (zero-RAM Flash)
  - ui/ui_v3c_layout.hpp  : static background rects & 9 disjoint dynamic slots
"""

import os
from datetime import datetime
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
UI_DIR = ROOT / "ui"
FONTS_LOCAL = ROOT / "tools" / "fonts"


def hex_to_rgb565(hx: str) -> int:
    hx = hx.lstrip("#")
    r, g, b = int(hx[0:2], 16), int(hx[2:4], 16), int(hx[4:6], 16)
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def find_font(preferred_names, fallbacks):
    for name in preferred_names:
        p = FONTS_LOCAL / name
        if p.exists():
            return str(p)
    for fb in fallbacks:
        if os.path.exists(fb):
            return fb
    raise FileNotFoundError(f"No font found among {preferred_names} or {fallbacks}")


def rasterize_font_4bit(font_path: str, px_size: int, charset: str, var_name: str):
    font = ImageFont.truetype(font_path, px_size)
    ascent, descent = font.getmetrics()
    line_height = ascent + descent

    glyphs = []
    bitmap_bytes = bytearray()

    for ch in charset:
        # Render on generous canvas to capture exact tight bounding box
        canvas_w = px_size * 2 + 16
        canvas_h = line_height + 24
        img = Image.new("L", (canvas_w, canvas_h), 0)
        draw = ImageDraw.Draw(img)
        origin_x, origin_y = 8, 8
        draw.text((origin_x, origin_y), ch, fill=255, font=font)
        adv = int(round(font.getlength(ch)))

        bbox = img.getbbox()
        if bbox is None:
            glyphs.append((ord(ch), 0, 0, 0, 0, max(adv, px_size // 3), len(bitmap_bytes)))
            continue

        x0, y0, x1, y1 = bbox
        w, h = x1 - x0, y1 - y0
        x_off = x0 - origin_x
        y_off = y0 - origin_y
        offset = len(bitmap_bytes)

        # Pack 2 pixels (4-bit alpha 0..15) per byte, row-major
        crop = img.crop(bbox)
        px = crop.load()
        for row in range(h):
            for col in range(0, w, 2):
                a0 = (px[col, row] + 8) // 17
                a1 = ((px[col + 1, row] + 8) // 17) if (col + 1 < w) else 0
                bitmap_bytes.append(((a0 & 0x0F) << 4) | (a1 & 0x0F))

        glyphs.append((ord(ch), w, h, x_off, y_off, max(adv, w + max(x_off, 0)), offset))

    glyphs.sort(key=lambda g: g[0])
    return {
        "name": var_name,
        "source": os.path.basename(font_path),
        "px_size": px_size,
        "line_height": line_height,
        "ascent": ascent,
        "glyphs": glyphs,
        "bitmap": bytes(bitmap_bytes),
    }


def temple_hpp_begin(file_name, brief, attention, note, guard, interface_includes=(), std_includes=()):
    """生成与 solution/temple.hpp 一致的统一文件头与前两个章节骨架。"""
    lines = [
        "/**",
        " *******************************************************************************",
        f" * @file    {file_name}",
        f" * @brief   {brief}",
        " *******************************************************************************",
        " * @attention",
        " *",
        f" * {attention}",
        " *",
        " *******************************************************************************",
        " * @note",
        " *",
        f" * {note}",
        " *",
        " *******************************************************************************",
        " * @author  MekLi",
        f" * @date    {datetime.now():%Y/%m/%d}",
        " * @version 1.0",
        " *******************************************************************************",
        " */",
        "/* Define to prevent recursive inclusion -----------------------------------------------------------------------------*/",
        "",
        f"#ifndef SENSOR_DEMO_{guard}_HPP",
        f"#define SENSOR_DEMO_{guard}_HPP",
        "",
        "/*-------- 1. includes and imports -----------------------------------------------------------------------------------*/",
        "",
        "",
        "/* I. interface */",
    ]
    if interface_includes:
        lines.extend(interface_includes)
    else:
        lines.append("")
    lines.extend(["/* II. OS */", "", "/* III. middlewares */", "", "/* IV. drivers */", "", "/* V. standard lib */"])
    lines.extend(std_includes)
    lines.extend(["", "", "/*-------- 2. data type ----------------------------------------------------------------------------------------------*/", "", "", ""])
    return lines


def temple_hpp_end(guard):
    """生成与 solution/temple.hpp 一致的尾部分章节骨架。"""
    return [
        "",
        "",
        "",
        "/*-------- 3. interface ---------------------------------------------------------------------------------------------*/",
        "",
        "",
        "",
        "",
        "/* C Interface */",
        "",
        "/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/",
        "",
        "",
        "",
        "",
        "/*-------- 5. factories ----------------------------------------------------------------------------------------------*/",
        "",
        "",
        "",
        "",
        "",
        f"#endif // SENSOR_DEMO_{guard}_HPP",
        "",
    ]


def generate_palette():
    palette = {
        "kBgIvory":     "#FAF8F3",
        "kBarCream":    "#F3EFE6",
        "kPresBg":      "#EEF2FF",
        "kBorderMain":  "#2A2723",
        "kBorderSub":   "#C8C3B6",
        "kTempTerra":   "#C2410C",
        "kHumiTeal":    "#0E7490",
        "kLuxOchre":    "#B45309",
        "kPresIndigo":  "#312E81",
        "kPresLabel":   "#4338CA",
        "kPresUnit":    "#6366F1",
        "kOkGreen":     "#15803D",
        "kAlarmRed":    "#E11D2E",
        "kAlarmSoft":   "#FFE4E6",
        "kInkDark":     "#1F1D1A",
        "kWhite":       "#FFFFFF",
    }
    spectrum_on  = ["#2563EB", "#0D9488", "#16A34A", "#D97706", "#EA580C", "#E11D2E"]
    spectrum_off = ["#DBEAFE", "#CCFBF1", "#DCFCE7", "#FEF3C7", "#FFEDD5", "#FFE4E6"]

    lines = temple_hpp_begin(
        "ui_v3c_palette.hpp",
        "V3-C 界面 RGB565 调色板常量（Tokyo Meteo Editorial 风格）",
        "由 tools/export_ui_v3c.py 自动生成，请勿手工修改。",
        "颜色值为主机序 RGB565，送屏前需经 gfx::toWire565() 转换为大端字节序。",
        "UI_V3C_PALETTE",
        std_includes=["#include <stdint.h>"],
    )
    lines.append("namespace ui::v3c::pal {")
    group_titles = {0: "基础界面色", 5: "功能区强调色", 11: "状态与文字色"}
    for idx, (k, hx) in enumerate(palette.items()):
        if idx in group_titles:
            if idx != 0:
                lines.append("")
            lines.extend(["/**", f" * @brief {group_titles[idx]}", " */"])
        lines.append(f"constexpr uint16_t {k:<14} = 0x{hex_to_rgb565(hx):04X}U; // {hx}")
    lines.append("")
    lines.extend(["/**", " * @brief 温度刻度六格光谱", " */"])
    lines.append("constexpr uint16_t kSpectrumOn[6]  = { " + ", ".join(f"0x{hex_to_rgb565(c):04X}U" for c in spectrum_on) + " };")
    lines.append("constexpr uint16_t kSpectrumOff[6] = { " + ", ".join(f"0x{hex_to_rgb565(c):04X}U" for c in spectrum_off) + " };")
    lines.append("constexpr uint16_t kSpectrumAlarmOff = 0x" + f"{hex_to_rgb565('#FECDD3'):04X}U;")
    lines.append("} // namespace ui::v3c::pal")
    lines.extend(temple_hpp_end("UI_V3C_PALETTE"))
    (UI_DIR / "ui_v3c_palette.hpp").write_text("\n".join(lines), encoding="utf-8")


def generate_fonts():
    font_specs = [
        (
            "kFontTemp56",
            find_font(["Outfit-ExtraBold.ttf", "Outfit-Bold.ttf"], [
                "/usr/share/fonts/pt-sans-fonts/PTS75F.ttf",
                "/usr/share/fonts/google-droid-sans-fonts/DroidSans-Bold.ttf",
                "/usr/share/fonts/dejavu-sans-fonts/DejaVuSans-Bold.ttf",
            ]),
            56,
            "0123456789.-",
        ),
        (
            "kFontMetric34",
            find_font(["Fraunces-Bold.ttf", "Fraunces-SemiBold.ttf"], [
                "/usr/share/fonts/stix-fonts/STIXTwoText-Bold.otf",
                "/usr/share/fonts/dejavu-serif-fonts/DejaVuSerif-Bold.ttf",
                "/usr/share/fonts/urw-base35/NimbusRoman-Bold.otf",
            ]),
            34,
            "0123456789.-%",
        ),
        (
            "kFontPres24",
            find_font(["SpaceMono-Bold.ttf"], [
                "/usr/share/fonts/fira-code/FiraCode-SemiBold.ttf",
                "/usr/share/fonts/dejavu-sans-mono-fonts/DejaVuSansMono-Bold.ttf",
            ]),
            24,
            "0123456789.-",
        ),
        (
            "kFontLabel12",
            find_font(["IBMPlexMono-Bold.ttf"], [
                "/usr/share/fonts/fira-code/FiraCode-SemiBold.ttf",
                "/usr/share/fonts/dejavu-sans-mono-fonts/DejaVuSansMono-Bold.ttf",
            ]),
            12,
            " !%+-./0123456789:ABCDEFGHIJKLMNOPQRSTUVWXYZahmpx",
        ),
    ]

    total_bytes = 0
    lines = temple_hpp_begin(
        "ui_v3c_fonts.hpp",
        "V3-C 界面 4-bit 抗锯齿字体表（Flash 常量，零 RAM 占用）",
        "由 tools/export_ui_v3c.py 自动生成，请勿手工修改。",
        "位图按字节打包（高 4-bit 为左侧像素），字形表按 code 升序排列以支持二分查找。",
        "UI_V3C_FONTS",
        interface_includes=['#include "gfx/gfx_types.hpp"'],
        std_includes=["#include <stdint.h>"],
    )
    lines.append("namespace ui::v3c::fonts {")
    lines.append("")

    for var_name, fpath, px_size, charset in font_specs:
        f = rasterize_font_4bit(fpath, px_size, charset, var_name)
        total_bytes += len(f["bitmap"]) + len(f["glyphs"]) * 12
        lines.append("/**")
        lines.append(
            f" * @brief {var_name} 字体位图：{f['source']} @ {px_size}px"
            f"（{len(f['glyphs'])} 字形，{len(f['bitmap'])} B）"
        )
        lines.append(" */")
        lines.append(f"constexpr uint8_t {var_name}_Bitmap[] = {{")
        bm = f["bitmap"]
        for i in range(0, len(bm), 16):
            chunk = ", ".join(f"0x{b:02X}" for b in bm[i:i+16])
            lines.append(f"    {chunk},")
        lines.append("};")
        lines.append("/**")
        lines.append(f" * @brief {var_name} 字形索引表")
        lines.append(" */")
        lines.append(f"constexpr gfx::Glyph4 {var_name}_Glyphs[] = {{")
        for code, w, h, xo, yo, adv, off in f["glyphs"]:
            lines.append(f"    {{ 0x{code:02X}U, {w}U, {h}U, {xo}, {yo}, {adv}U, {off}U }}, // '{chr(code)}'")
        lines.append("};")
        lines.append("/**")
        lines.append(f" * @brief {var_name} 字体描述符")
        lines.append(" */")
        lines.append(f"constexpr gfx::Font4 {var_name} = {{")
        lines.append(f"    {f['line_height']}U, {len(f['glyphs'])}U, {var_name}_Glyphs, {var_name}_Bitmap")
        lines.append("};")
        lines.append("")

    lines.append("} // namespace ui::v3c::fonts")
    lines.extend(temple_hpp_end("UI_V3C_FONTS"))
    (UI_DIR / "ui_v3c_fonts.hpp").write_text("\n".join(lines), encoding="utf-8")
    print(f"[ui_compiler] Generated ui_v3c_fonts.hpp (~{total_bytes / 1024.0:.1f} KB total Flash)")


def generate_layout():
    lines = temple_hpp_begin(
        "ui_v3c_layout.hpp",
        "V3-C 静态背景矩形与 9 个互不重叠动态槽位坐标（240x240）",
        "由 tools/export_ui_v3c.py 自动生成，请勿手工修改。",
        "槽位坐标精确到像素，互不重叠，可安全按脏位单槽刷新而不影响相邻区域。",
        "UI_V3C_LAYOUT",
        interface_includes=['#include "gfx/gfx_types.hpp"', '#include "ui/ui_v3c_palette.hpp"'],
    )
    body = """namespace ui::v3c::layout {

/**
 * @brief 静态背景与结构框线（开机仅绘制 1 次）
 */
constexpr gfx::StaticRect kStaticRects[] = {
    // 2px 炭黑外边框
    { {  0,   0, 240,   2 }, pal::kBorderMain },
    { {  0, 238, 240,   2 }, pal::kBorderMain },
    { {  0,   0,   2, 240 }, pal::kBorderMain },
    { {238,   0,   2, 240 }, pal::kBorderMain },

    // 四大功能区底色
    { {  2,   2, 236,  30 }, pal::kBarCream },  // 顶栏
    { {  2,  34, 198, 100 }, pal::kBgIvory  },  // 主温度区
    { {202,  34,  36, 100 }, pal::kBarCream },  // 右侧 6 格温度标尺槽
    { {  2, 136, 236,  62 }, pal::kBgIvory  },  // 中栏 湿度 / 光照
    { {  2, 200, 236,  38 }, pal::kPresBg   },  // 底栏 气压 / 海拔

    // 2px 内分割线
    { {  2,  32, 236,   2 }, pal::kBorderSub },
    { {200,  34,   2, 100 }, pal::kBorderSub },
    { {  2, 134, 236,   2 }, pal::kBorderSub },
    { {119, 136,   2,  62 }, pal::kBorderSub },
    { {  2, 198, 236,   2 }, pal::kBorderSub },
};

/**
 * @brief 9 个互不重叠的动态槽位（精确像素坐标，彻底避免脏矩形合并）
 */
namespace slot {
constexpr gfx::Rect kTopBar      = {   2,   2, 236,  30 }; // 报警时整条顶栏变色
constexpr gfx::Rect kStatusPill  = {   8,   7,  88,  20 }; // COMFORT / ALARM! 圆角胶囊
constexpr gfx::Rect kDewText     = { 126,   9,  86,  16 }; // DEW 15C
constexpr gfx::Rect kTxDot       = { 218,  12,  10,  10 }; // TX 串口心跳圆点
constexpr gfx::Rect kTempLabel   = {  10,  40, 120,  16 }; // TEMPERATURE
constexpr gfx::Rect kTempVal     = {   8,  58, 186,  70 }; // 24.6° (56px Outfit)
constexpr gfx::Rect kTempScale   = { 208,  41,  24,  86 }; // 6 格光谱刻度
constexpr gfx::Rect kHumiCell    = {   2, 136, 117,  62 }; // 湿度整格 (含报警翻红)
constexpr gfx::Rect kLuxCell     = { 121, 136, 117,  62 }; // 光照整格 (含报警翻红)
constexpr gfx::Rect kPresLabel   = {  10, 211,  44,  16 }; // PRES
constexpr gfx::Rect kPresVal     = {  54, 205, 130,  28 }; // 1012.4 hPa
constexpr gfx::Rect kAltVal      = { 186, 211,  48,  16 }; // +7m
} // namespace slot

} // namespace ui::v3c::layout"""
    lines.extend(body.splitlines())
    lines.extend(temple_hpp_end("UI_V3C_LAYOUT"))
    (UI_DIR / "ui_v3c_layout.hpp").write_text("\n".join(lines), encoding="utf-8")


if __name__ == "__main__":
    UI_DIR.mkdir(parents=True, exist_ok=True)
    generate_palette()
    generate_fonts()
    generate_layout()
    print("[ui_compiler] Exported V3-C static headers to ui/")
