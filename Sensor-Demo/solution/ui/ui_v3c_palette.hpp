/**
 *******************************************************************************
 * @file    ui_v3c_palette.hpp
 * @brief   V3-C 界面 RGB565 调色板常量（Tokyo Meteo Editorial 风格）
 *******************************************************************************
 * @attention
 *
 * 由 tools/export_ui_v3c.py 自动生成，请勿手工修改。
 *
 *******************************************************************************
 * @note
 *
 * 颜色值为主机序 RGB565，送屏前需经 gfx::toWire565() 转换为大端字节序。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */
/* Define to prevent recursive inclusion -----------------------------------------------------------------------------*/

#ifndef SENSOR_DEMO_UI_V3C_PALETTE_HPP
#define SENSOR_DEMO_UI_V3C_PALETTE_HPP

/*-------- 1. includes and imports -----------------------------------------------------------------------------------*/


/* I. interface */

/* II. OS */

/* III. middlewares */

/* IV. drivers */

/* V. standard lib */
#include <stdint.h>


/*-------- 2. data type ----------------------------------------------------------------------------------------------*/



namespace ui::v3c::pal {

/**
 * @brief 基础界面色
 */
constexpr uint16_t kBgIvory          = 0xFFDEU; // #FAF8F3
constexpr uint16_t kBarCream         = 0xF77CU; // #F3EFE6
constexpr uint16_t kPresBg           = 0xEF9FU; // #EEF2FF
constexpr uint16_t kBorderMain       = 0x2924U; // #2A2723
constexpr uint16_t kBorderSub        = 0xCE16U; // #C8C3B6

/**
 * @brief 功能区强调色
 */
constexpr uint16_t kTempTerra        = 0xC201U; // #C2410C
constexpr uint16_t kHumiTeal         = 0x0BB2U; // #0E7490
constexpr uint16_t kLuxOchre         = 0xB281U; // #B45309
constexpr uint16_t kPresIndigo       = 0x3170U; // #312E81
constexpr uint16_t kPresLabel        = 0x41D9U; // #4338CA
constexpr uint16_t kPresUnit         = 0x633EU; // #6366F1

/**
 * @brief 状态与文字色
 */
constexpr uint16_t kOkGreen          = 0x1407U; // #15803D
constexpr uint16_t kAlarmRed         = 0xE0E5U; // #E11D2E
constexpr uint16_t kAlarmSoft        = 0xFF3CU; // #FFE4E6
constexpr uint16_t kInkDark          = 0x18E3U; // #1F1D1A
constexpr uint16_t kWhite            = 0xFFFFU; // #FFFFFF

/**
 * @brief 温度刻度六格光谱
 */
constexpr uint16_t kSpectrumOn[6]    = {0x231DU, 0x0CB1U, 0x1509U, 0xDBA0U, 0xEAC1U, 0xE0E5U};
constexpr uint16_t kSpectrumOff[6]   = {0xDF5FU, 0xCFDEU, 0xDFFCU, 0xFF98U, 0xFF7AU, 0xFF3CU};
constexpr uint16_t kSpectrumAlarmOff = 0xFE7AU;

} // namespace ui::v3c::pal


/*-------- 3. interface ---------------------------------------------------------------------------------------------*/




/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_UI_V3C_PALETTE_HPP
