/**
 *******************************************************************************
 * @file    slot_renderer.hpp
 * @brief   条带式离屏渲染器：矩形填充、抗锯齿文字与圆形指示点
 *******************************************************************************
 * @attention
 *
 * 条带缓冲占用 240 * 16 * 2B = 7680 B 片上 SRAM，实例应由全局静态对象唯一持有。
 *
 *******************************************************************************
 * @note
 *
 * 所有绘制按 strip_ 缓冲分片打包，经 HAL SPI3 DMA 推送，避免整屏缓冲。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */
/* Define to prevent recursive inclusion -----------------------------------------------------------------------------*/

#ifndef SENSOR_DEMO_SLOT_RENDERER_HPP
#define SENSOR_DEMO_SLOT_RENDERER_HPP

/*-------- 1. includes and imports -----------------------------------------------------------------------------------*/


/* I. interface */
#include "config/sys_params.hpp"
#include "gfx/gfx_types.hpp"
/* II. OS */

/* III. middlewares */

/* IV. drivers */
#include "drivers/st7789.hpp"
/* V. standard lib */
#include <stdint.h>


/*-------- 2. data type ----------------------------------------------------------------------------------------------*/




/*-------- 3. interface ---------------------------------------------------------------------------------------------*/



namespace gfx {

/**
 * @brief 最小化中层渲染器
 *
 * 以行条带为离屏缓冲完成无闪烁混合，并通过 ST7789 DMA 接口逐片刷新。
 */
class SlotRenderer {
  public:
    /**
     * @brief 构造函数，绑定 LCD 驱动
     * @param lcd 已初始化的 ST7789 驱动
     */
    explicit SlotRenderer(drv::St7789& lcd) noexcept : lcd_(lcd) {}

    /**
     * @brief 填充纯色矩形
     * @param r 目标矩形
     * @param color RGB565 填充色
     */
    void fillRect(const Rect& r, uint16_t color) noexcept;

    /**
     * @brief 绘制居中文字的圆角胶囊
     * @param r 胶囊外接矩形
     * @param outer_bg 胶囊外部底色
     * @param pill_bg 胶囊内部底色
     * @param text_fg 文字颜色
     * @param font 字体描述
     * @param text 文本内容
     */
    void fillPillWithText(const Rect& r, uint16_t outer_bg, uint16_t pill_bg, uint16_t text_fg, const Font4& font,
                          const char* text) noexcept;

    /**
     * @brief 在方框内绘制实心圆点
     * @param box 外框
     * @param bg 外框底色
     * @param dot_color 圆点颜色
     */
    void fillCircleInBox(const Rect& box, uint16_t bg, uint16_t dot_color) noexcept;

    /**
     * @brief 绘制抗锯齿文本，可选附加度号圆环
     * @param box 文本区域
     * @param bg 背景色
     * @param fg 文本颜色
     * @param font 字体描述
     * @param text 文本内容
     * @param align 水平对齐方式
     * @param append_degree_ring 是否在文本末尾绘制度号圆环
     * @param degree_color 度号圆环颜色
     */
    void drawTextBox(const Rect& box, uint16_t bg, uint16_t fg, const Font4& font, const char* text,
                     Align align = Align::Left, bool append_degree_ring = false, uint16_t degree_color = 0U) noexcept;

  private:
    /**
     * @brief 在字形表中二分查找字符
     * @param font 字体描述
     * @param c 字符编码
     * @return 命中字形指针，未命中返回 nullptr
     */
    const Glyph4* findGlyph(const Font4& font, char c) const noexcept;

    /**
     * @brief 计算文本排版宽度
     * @param font 字体描述
     * @param text 文本内容
     * @return 总步进宽度（像素）
     */
    uint16_t measureTextWidth(const Font4& font, const char* text) const noexcept;

    drv::St7789& lcd_; // 外部 LCD 驱动
    // 片上 SRAM 行条带缓冲（240 * 16 * 2B = 7680 B）
    uint16_t strip_[cfg::sys::kLcdWidth * cfg::sys::kStripHeight]{};
};

} // namespace gfx


/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_SLOT_RENDERER_HPP
