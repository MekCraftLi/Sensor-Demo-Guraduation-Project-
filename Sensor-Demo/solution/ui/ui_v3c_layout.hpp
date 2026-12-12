/**
 *******************************************************************************
 * @file    ui_v3c_layout.hpp
 * @brief   V3-C 静态背景矩形与 9 个互不重叠动态槽位坐标（240x240）
 *******************************************************************************
 * @attention
 *
 * 由 tools/export_ui_v3c.py 自动生成，请勿手工修改。
 *
 *******************************************************************************
 * @note
 *
 * 槽位坐标精确到像素，互不重叠，可安全按脏位单槽刷新而不影响相邻区域。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */
/* Define to prevent recursive inclusion -----------------------------------------------------------------------------*/

#ifndef SENSOR_DEMO_UI_V3C_LAYOUT_HPP
#define SENSOR_DEMO_UI_V3C_LAYOUT_HPP

/*-------- 1. includes and imports -----------------------------------------------------------------------------------*/


/* I. interface */
#include "gfx/gfx_types.hpp"
#include "ui/ui_v3c_palette.hpp"
/* II. OS */

/* III. middlewares */

/* IV. drivers */

/* V. standard lib */


/*-------- 2. data type ----------------------------------------------------------------------------------------------*/



namespace ui::v3c::layout {

/**
 * @brief 静态背景与结构框线（开机仅绘制 1 次）
 */
constexpr gfx::StaticRect kStaticRects[] = {
    // 2px 炭黑外边框
    {{0, 0, 240, 2}, pal::kBorderMain},
    {{0, 238, 240, 2}, pal::kBorderMain},
    {{0, 0, 2, 240}, pal::kBorderMain},
    {{238, 0, 2, 240}, pal::kBorderMain},

    // 四大功能区底色
    {{2, 2, 236, 30}, pal::kBarCream},    // 顶栏
    {{2, 34, 198, 100}, pal::kBgIvory},   // 主温度区
    {{202, 34, 36, 100}, pal::kBarCream}, // 右侧 6 格温度标尺槽
    {{2, 136, 236, 62}, pal::kBgIvory},   // 中栏 湿度 / 光照
    {{2, 200, 236, 38}, pal::kPresBg},    // 底栏 气压 / 海拔

    // 2px 内分割线
    {{2, 32, 236, 2}, pal::kBorderSub},
    {{200, 34, 2, 100}, pal::kBorderSub},
    {{2, 134, 236, 2}, pal::kBorderSub},
    {{119, 136, 2, 62}, pal::kBorderSub},
    {{2, 198, 236, 2}, pal::kBorderSub},
};

/**
 * @brief 9 个互不重叠的动态槽位（精确像素坐标，彻底避免脏矩形合并）
 */
namespace slot {
constexpr gfx::Rect kTopBar     = {2, 2, 236, 30};     // 报警时整条顶栏变色
constexpr gfx::Rect kStatusPill = {8, 7, 88, 20};      // COMFORT / ALARM! 圆角胶囊
constexpr gfx::Rect kDewText    = {126, 9, 86, 16};    // DEW 15C
constexpr gfx::Rect kTxDot      = {218, 12, 10, 10};   // TX 串口心跳圆点
constexpr gfx::Rect kTempLabel  = {10, 40, 120, 16};   // TEMPERATURE
constexpr gfx::Rect kTempVal    = {8, 58, 186, 70};    // 24.6°（56px Outfit）
constexpr gfx::Rect kTempScale  = {208, 41, 24, 86};   // 6 格光谱刻度
constexpr gfx::Rect kHumiCell   = {2, 136, 117, 62};   // 湿度整格（含报警翻红）
constexpr gfx::Rect kLuxCell    = {121, 136, 117, 62}; // 光照整格（含报警翻红）
constexpr gfx::Rect kPresLabel  = {10, 211, 44, 16};   // PRES
constexpr gfx::Rect kPresVal    = {54, 205, 130, 28};  // 1012.4 hPa
constexpr gfx::Rect kAltVal     = {186, 211, 48, 16};  // +7m
} // namespace slot

} // namespace ui::v3c::layout


/*-------- 3. interface ---------------------------------------------------------------------------------------------*/




/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_UI_V3C_LAYOUT_HPP
