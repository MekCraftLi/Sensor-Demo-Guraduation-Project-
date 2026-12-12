/**
 *******************************************************************************
 * @file    ui_presenter.hpp
 * @brief   V3-C 界面更新器：按脏位局部刷新动态槽位
 *******************************************************************************
 * @attention
 *
 * 依赖 UiPresenter 持有 SlotRenderer 与 V3-C 布局/字体/调色板资源，构造前需完成 LCD 初始化。
 *
 *******************************************************************************
 * @note
 *
 * 内部保存上一次渲染快照，浮点轻微抖动不会触发重复刷屏。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */
/* Define to prevent recursive inclusion -----------------------------------------------------------------------------*/

#ifndef SENSOR_DEMO_UI_PRESENTER_HPP
#define SENSOR_DEMO_UI_PRESENTER_HPP

/*-------- 1. includes and imports -----------------------------------------------------------------------------------*/


/* I. interface */
#include "core/types.hpp"
#include "gfx/slot_renderer.hpp"
/* II. OS */

/* III. middlewares */

/* IV. drivers */

/* V. standard lib */
#include <stdint.h>


/*-------- 2. data type ----------------------------------------------------------------------------------------------*/




/*-------- 3. interface ---------------------------------------------------------------------------------------------*/



namespace ui {

/**
 * @brief V3-C 界面更新器
 *
 * 监听 DataStore 脏位，仅重绘真正发生变化的槽位，静止画面不产生 SPI 流量。
 */
class UiPresenter {
  public:
    /**
     * @brief 构造函数，绑定渲染器
     * @param renderer 已初始化的图形渲染器
     */
    explicit UiPresenter(gfx::SlotRenderer& renderer) noexcept : r_(renderer) {}

    /**
     * @brief 绘制一次性静态背景与结构框线
     */
    void drawStaticFrame() noexcept;

    /**
     * @brief 按脏位刷新动态界面
     * @param data 当前环境数据快照
     * @param dirty_mask DataStore 脏位掩码
     * @param force_all 是否强制重绘全部槽位
     */
    void render(const core::EnvData& data, uint16_t dirty_mask, bool force_all = false) noexcept;

  private:
    /**
     * @brief 刷新顶栏（状态胶囊、露点与 TX 心跳点）
     * @param d 当前环境数据
     * @param full_bar 是否整条重绘（报警状态切换时）
     */
    void drawTopBar(const core::EnvData& d, bool full_bar) noexcept;

    /**
     * @brief 刷新主温度数值
     * @param d 当前环境数据
     */
    void drawTempVal(const core::EnvData& d) noexcept;

    /**
     * @brief 刷新右侧六格温度刻度
     * @param d 当前环境数据
     */
    void drawTempScale(const core::EnvData& d) noexcept;

    /**
     * @brief 刷新湿度整格
     * @param d 当前环境数据
     */
    void drawHumiCell(const core::EnvData& d) noexcept;

    /**
     * @brief 刷新光照整格
     * @param d 当前环境数据
     */
    void drawLuxCell(const core::EnvData& d) noexcept;

    /**
     * @brief 刷新气压与海拔
     * @param d 当前环境数据
     */
    void drawPresAndAlt(const core::EnvData& d) noexcept;

    gfx::SlotRenderer& r_; // 外部渲染器

    // 上次已渲染快照（避免浮点微抖动引起无意义刷屏）
    int16_t last_temp_x10_           = -9999;                     // 温度 x10
    int16_t last_humi_int_           = -999;                      // 湿度整数
    int32_t last_lux_int_            = -1;                        // 照度整数
    int32_t last_pres_x10_           = -1;                        // 气压 x10
    int16_t last_dew_int_            = -999;                      // 露点整数
    int16_t last_alt_m_              = -9999;                     // 海拔（m）
    uint8_t last_steps_              = 0xFFU;                     // 温度刻度激活格数
    uint8_t last_alarm_              = 0xFFU;                     // 上次报警位
    core::ComfortLevel last_comfort_ = core::ComfortLevel::Alarm; // 上次舒适度
    bool last_tx_active_             = false;                     // 上次 TX 心跳状态
};

} // namespace ui


/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_UI_PRESENTER_HPP
