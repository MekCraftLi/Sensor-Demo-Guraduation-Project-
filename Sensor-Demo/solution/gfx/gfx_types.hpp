/**
 *******************************************************************************
 * @file    gfx_types.hpp
 * @brief   V3-C 图形基础类型：矩形、字体描述与 RGB565 色彩运算
 *******************************************************************************
 * @attention
 *
 * none
 *
 *******************************************************************************
 * @note
 *
 * 全部为 constexpr 内联实现，可直接用于渲染热路径而不引入调用开销。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */
/* Define to prevent recursive inclusion -----------------------------------------------------------------------------*/

#ifndef SENSOR_DEMO_GFX_TYPES_HPP
#define SENSOR_DEMO_GFX_TYPES_HPP

/*-------- 1. includes and imports -----------------------------------------------------------------------------------*/


/* I. interface */

/* II. OS */

/* III. middlewares */

/* IV. drivers */

/* V. standard lib */
#include <stdint.h>


/*-------- 2. data type ----------------------------------------------------------------------------------------------*/



namespace gfx {

/**
 * @brief 轴对齐矩形区域
 */
struct Rect {
    uint16_t x; // 左上角 X 坐标
    uint16_t y; // 左上角 Y 坐标
    uint16_t w; // 宽度
    uint16_t h; // 高度
};

/**
 * @brief 带填充色的静态矩形
 */
struct StaticRect {
    Rect rect;      // 矩形区域
    uint16_t color; // RGB565 填充色
};

/**
 * @brief 文本水平对齐方式
 */
enum class Align : uint8_t {
    Left,   // 左对齐
    Center, // 居中
    Right,  // 右对齐
};

/**
 * @brief 4-bit 抗锯齿字形描述
 */
struct Glyph4 {
    uint8_t code;    // 字符编码
    uint8_t w;       // 位图宽度（像素）
    uint8_t h;       // 位图高度（像素）
    int8_t x_off;    // 相对笔位置的 X 偏移
    int8_t y_off;    // 相对行顶部的 Y 偏移
    uint8_t advance; // 步进宽度
    uint16_t offset; // 位图在字体表中的字节偏移
};

/**
 * @brief 4-bit 抗锯齿字体描述
 */
struct Font4 {
    uint8_t line_height;   // 行高（像素）
    uint8_t glyph_count;   // 字形数量
    const Glyph4* glyphs;  // 字形表（按 code 升序，便于二分查找）
    const uint8_t* bitmap; // 打包位图数据（每字节 2 像素）
};

/**
 * @brief RGB565 主机序转 SPI 大端字节序
 * @param c 主机序 RGB565 颜色
 * @return 字节交换后的颜色
 */
constexpr inline uint16_t toWire565(uint16_t c) noexcept { return static_cast<uint16_t>((c << 8U) | (c >> 8U)); }

/**
 * @brief 4-bit Alpha 混合 RGB565 颜色
 * @param fg 前景色（RGB565）
 * @param bg 背景色（RGB565）
 * @param alpha4 前景不透明度，0..15
 * @return 混合后的 RGB565 颜色
 */
constexpr inline uint16_t blend565(uint16_t fg, uint16_t bg, uint8_t alpha4) noexcept {
    if (alpha4 == 0U)
        return bg;
    if (alpha4 == 15U)
        return fg;
    const uint32_t inv = 15U - alpha4;
    const uint32_t r   = (((fg >> 11U) & 0x1FU) * alpha4 + ((bg >> 11U) & 0x1FU) * inv + 7U) / 15U;
    const uint32_t g   = (((fg >> 5U) & 0x3FU) * alpha4 + ((bg >> 5U) & 0x3FU) * inv + 7U) / 15U;
    const uint32_t b   = ((fg & 0x1FU) * alpha4 + (bg & 0x1FU) * inv + 7U) / 15U;
    return static_cast<uint16_t>((r << 11U) | (g << 5U) | b);
}

} // namespace gfx


/*-------- 3. interface ---------------------------------------------------------------------------------------------*/




/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_GFX_TYPES_HPP
