/**
 *******************************************************************************
 * @file    ui_presenter.cpp
 * @brief   V3-C 界面更新实现：槽位绘制、快照比对与脏位局部刷新
 *******************************************************************************
 * @attention
 *
 * none
 *
 *******************************************************************************
 * @note
 *
 * 除报警状态切换外，顶栏其他字段按快照差异增量刷新，避免整条重绘闪烁。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */


/* ------- define ----------------------------------------------------------------------------------------------------*/




/* ------- include ---------------------------------------------------------------------------------------------------*/

#include "ui/ui_presenter.hpp"
#include "ui/ui_v3c_fonts.hpp"
#include "ui/ui_v3c_layout.hpp"
#include "ui/ui_v3c_palette.hpp"
#include <stdio.h>




/* ------- class prototypes-------------------------------------------------------------------------------------------*/





/* ------- macro -----------------------------------------------------------------------------------------------------*/





/* ------- variables -------------------------------------------------------------------------------------------------*/





/* ------- function implement ----------------------------------------------------------------------------------------*/


namespace ui {

namespace {
/**
 * @brief 舒适度枚举转界面文案
 * @param lvl 舒适度状态
 * @return 固定字符串（Flash 常量，无需释放）
 */
const char* comfortText(core::ComfortLevel lvl) noexcept {
    switch (lvl) {
        case core::ComfortLevel::Comfort:
            return "COMFORT";
        case core::ComfortLevel::Warm:
            return "WARM";
        case core::ComfortLevel::Cool:
            return "COOL";
        case core::ComfortLevel::Humid:
            return "HUMID";
        case core::ComfortLevel::Dry:
            return "DRY";
        case core::ComfortLevel::Alarm:
            return "ALARM!";
    }
    return "OK";
}

/**
 * @brief 浮点四舍五入到最近整数
 * @param v 浮点输入
 * @return 四舍五入结果
 */
inline int16_t roundToInt(float v) noexcept { return static_cast<int16_t>(v >= 0.0f ? (v + 0.5f) : (v - 0.5f)); }
} // namespace

/**
 * @brief 绘制一次性静态背景与结构框线
 */
void UiPresenter::drawStaticFrame() noexcept {
    using namespace v3c;
    for (const auto& sr : layout::kStaticRects) {
        r_.fillRect(sr.rect, sr.color);
    }
    r_.drawTextBox(layout::slot::kTempLabel, pal::kBgIvory, pal::kTempTerra, fonts::kFontLabel12, "TEMPERATURE",
                   gfx::Align::Left);
    r_.drawTextBox(layout::slot::kPresLabel, pal::kPresBg, pal::kPresLabel, fonts::kFontLabel12, "PRES",
                   gfx::Align::Left);
}

/**
 * @brief 刷新顶栏（状态胶囊、露点与 TX 心跳点）
 * @param d 当前环境数据
 * @param full_bar 是否整条重绘
 */
void UiPresenter::drawTopBar(const core::EnvData& d, bool full_bar) noexcept {
    using namespace v3c;
    const bool alarm      = (d.alarm_bits != 0U);
    const uint16_t bar_bg = alarm ? pal::kAlarmRed : pal::kBarCream;

    if (full_bar) {
        r_.fillRect(layout::slot::kTopBar, bar_bg);
    }

    const uint16_t pill_bg = alarm ? pal::kWhite : pal::kOkGreen;
    const uint16_t pill_fg = alarm ? pal::kAlarmRed : pal::kWhite;
    r_.fillPillWithText(layout::slot::kStatusPill, bar_bg, pill_bg, pill_fg, fonts::kFontLabel12,
                        comfortText(d.comfort));

    char buf[16]{};
    const int16_t dew = roundToInt(d.dew_point_c);
    snprintf(buf, sizeof(buf), "DEW %d", static_cast<int>(dew));
    r_.drawTextBox(layout::slot::kDewText, bar_bg, alarm ? pal::kAlarmSoft : pal::kHumiTeal, fonts::kFontLabel12, buf,
                   gfx::Align::Right);

    const uint16_t dot_col =
        d.tx_active ? (alarm ? pal::kWhite : pal::kTempTerra) : (alarm ? pal::kAlarmSoft : pal::kBorderSub);
    r_.fillCircleInBox(layout::slot::kTxDot, bar_bg, dot_col);
}

/**
 * @brief 刷新主温度数值（含负零与度号圆环处理）
 * @param d 当前环境数据
 */
void UiPresenter::drawTempVal(const core::EnvData& d) noexcept {
    using namespace v3c;
    const bool aT       = (d.alarm_bits & core::AlarmBit::kTemp) != 0U;
    const int16_t t10   = roundToInt(d.temp_c * 10.0f);
    const int16_t whole = static_cast<int16_t>(t10 / 10);
    int16_t frac        = static_cast<int16_t>(t10 % 10);
    if (frac < 0)
        frac = static_cast<int16_t>(-frac);

    char buf[12]{};
    if (t10 < 0 && whole == 0) {
        snprintf(buf, sizeof(buf), "-0.%d", static_cast<int>(frac));
    } else {
        snprintf(buf, sizeof(buf), "%d.%d", static_cast<int>(whole), static_cast<int>(frac));
    }

    r_.drawTextBox(layout::slot::kTempVal, pal::kBgIvory, aT ? pal::kAlarmRed : pal::kTempTerra, fonts::kFontTemp56,
                   buf, gfx::Align::Left, true, pal::kInkDark);
}

/**
 * @brief 刷新右侧六格温度刻度
 * @param d 当前环境数据
 */
void UiPresenter::drawTempScale(const core::EnvData& d) noexcept {
    using namespace v3c;
    const bool aT = (d.alarm_bits & core::AlarmBit::kTemp) != 0U;
    int active    = roundToInt((d.temp_c / 45.0f) * 6.0f);
    if (active < 1)
        active = 1;
    if (active > 6)
        active = 6;

    const auto& box           = layout::slot::kTempScale;
    constexpr uint16_t kStepH = 11U;
    constexpr uint16_t kGap   = 4U;

    for (int i = 5; i >= 0; --i) {
        const uint16_t y = static_cast<uint16_t>(box.y + (5 - i) * (kStepH + kGap));
        const bool on    = (i + 1) <= active;
        uint16_t col     = pal::kSpectrumOff[i];
        if (aT) {
            col = on ? pal::kAlarmRed : pal::kSpectrumAlarmOff;
        } else {
            col = on ? pal::kSpectrumOn[i] : pal::kSpectrumOff[i];
        }
        r_.fillRect({box.x, y, box.w, kStepH}, col);
    }
}

/**
 * @brief 刷新湿度整格
 * @param d 当前环境数据
 */
void UiPresenter::drawHumiCell(const core::EnvData& d) noexcept {
    using namespace v3c;
    const bool aH     = (d.alarm_bits & core::AlarmBit::kHumi) != 0U;
    const uint16_t bg = aH ? pal::kAlarmRed : pal::kBgIvory;
    const uint16_t fg = aH ? pal::kWhite : pal::kHumiTeal;
    const auto& c     = layout::slot::kHumiCell;

    r_.fillRect(c, bg);
    r_.drawTextBox({static_cast<uint16_t>(c.x + 8U), static_cast<uint16_t>(c.y + 4U), 96U, 15U}, bg, fg,
                   fonts::kFontLabel12, "HUMI", gfx::Align::Left);

    char buf[10]{};
    snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(roundToInt(d.humi_rh)));
    r_.drawTextBox({static_cast<uint16_t>(c.x + 8U), static_cast<uint16_t>(c.y + 20U), 104U, 38U}, bg, fg,
                   fonts::kFontMetric34, buf, gfx::Align::Left);
}

/**
 * @brief 刷新光照整格
 * @param d 当前环境数据
 */
void UiPresenter::drawLuxCell(const core::EnvData& d) noexcept {
    using namespace v3c;
    const bool aL     = (d.alarm_bits & core::AlarmBit::kLux) != 0U;
    const uint16_t bg = aL ? pal::kAlarmRed : pal::kBgIvory;
    const uint16_t fg = aL ? pal::kWhite : pal::kLuxOchre;
    const auto& c     = layout::slot::kLuxCell;

    r_.fillRect(c, bg);
    r_.drawTextBox({static_cast<uint16_t>(c.x + 8U), static_cast<uint16_t>(c.y + 4U), 96U, 15U}, bg, fg,
                   fonts::kFontLabel12, "LUX", gfx::Align::Left);

    char buf[10]{};
    const int lux_i = static_cast<int>(d.lux < 0.0f ? 0 : (d.lux + 0.5f));
    snprintf(buf, sizeof(buf), "%d", lux_i);
    r_.drawTextBox({static_cast<uint16_t>(c.x + 8U), static_cast<uint16_t>(c.y + 20U), 104U, 38U}, bg, fg,
                   fonts::kFontMetric34, buf, gfx::Align::Left);
}

/**
 * @brief 刷新气压与海拔
 * @param d 当前环境数据
 */
void UiPresenter::drawPresAndAlt(const core::EnvData& d) noexcept {
    using namespace v3c;
    const int32_t p10 = static_cast<int32_t>(d.pressure_hpa * 10.0f + 0.5f);
    char pbuf[14]{};
    snprintf(pbuf, sizeof(pbuf), "%ld.%ld", static_cast<long>(p10 / 10), static_cast<long>(p10 % 10));
    r_.drawTextBox(layout::slot::kPresVal, pal::kPresBg, pal::kPresIndigo, fonts::kFontPres24, pbuf, gfx::Align::Left);

    char abuf[10]{};
    snprintf(abuf, sizeof(abuf), "%+dm", static_cast<int>(d.altitude_m));
    r_.drawTextBox(layout::slot::kAltVal, pal::kPresBg, pal::kOkGreen, fonts::kFontLabel12, abuf, gfx::Align::Right);
}

/**
 * @brief 按脏位刷新动态界面
 * @param d 当前环境数据
 * @param dirty_mask 脏位掩码
 * @param force_all 是否强制全量重绘
 */
void UiPresenter::render(const core::EnvData& d, uint16_t dirty_mask, bool force_all) noexcept {
    if (!force_all && dirty_mask == 0U) {
        return;
    }

    const int16_t t10   = roundToInt(d.temp_c * 10.0f);
    const int16_t h_int = roundToInt(d.humi_rh);
    const int32_t l_int = static_cast<int32_t>(d.lux + 0.5f);
    const int32_t p10   = static_cast<int32_t>(d.pressure_hpa * 10.0f + 0.5f);
    const int16_t dew   = roundToInt(d.dew_point_c);
    int steps_i         = roundToInt((d.temp_c / 45.0f) * 6.0f);
    if (steps_i < 1)
        steps_i = 1;
    if (steps_i > 6)
        steps_i = 6;
    const uint8_t steps          = static_cast<uint8_t>(steps_i);

    const bool alarm_bar_changed = ((d.alarm_bits != 0U) != (last_alarm_ != 0U));
    const bool top_changed = force_all || alarm_bar_changed || (d.comfort != last_comfort_) || (dew != last_dew_int_) ||
                             (d.tx_active != last_tx_active_);

    if (top_changed) {
        drawTopBar(d, force_all || alarm_bar_changed);
        last_comfort_   = d.comfort;
        last_dew_int_   = dew;
        last_tx_active_ = d.tx_active;
    }

    const bool aT_changed = ((d.alarm_bits & core::AlarmBit::kTemp) != (last_alarm_ & core::AlarmBit::kTemp));
    if (force_all || t10 != last_temp_x10_ || aT_changed) {
        drawTempVal(d);
        last_temp_x10_ = t10;
    }
    if (force_all || steps != last_steps_ || aT_changed) {
        drawTempScale(d);
        last_steps_ = steps;
    }

    const bool aH_changed = ((d.alarm_bits & core::AlarmBit::kHumi) != (last_alarm_ & core::AlarmBit::kHumi));
    if (force_all || h_int != last_humi_int_ || aH_changed) {
        drawHumiCell(d);
        last_humi_int_ = h_int;
    }

    const bool aL_changed = ((d.alarm_bits & core::AlarmBit::kLux) != (last_alarm_ & core::AlarmBit::kLux));
    if (force_all || l_int != last_lux_int_ || aL_changed) {
        drawLuxCell(d);
        last_lux_int_ = l_int;
    }

    if (force_all || p10 != last_pres_x10_ || d.altitude_m != last_alt_m_) {
        drawPresAndAlt(d);
        last_pres_x10_ = p10;
        last_alt_m_    = d.altitude_m;
    }

    last_alarm_ = d.alarm_bits;
}

} // namespace ui
