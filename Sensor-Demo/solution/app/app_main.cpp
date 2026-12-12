/**
 *******************************************************************************
 * @file    app_main.cpp
 * @brief   应用层入口：装配传感器/显示/通信模块并调度裸机协作式主循环
 *******************************************************************************
 * @attention
 *
 * 必须在 CubeMX 完成时钟与外设初始化后由 main() 调用，函数不会返回。
 *
 *******************************************************************************
 * @note
 *
 * 主循环采用事件优先 + 周期任务模型，空闲时进入 WFI 低功耗并在中断中瞬间唤醒。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */


/* ------- define ----------------------------------------------------------------------------------------------------*/




/* ------- include ---------------------------------------------------------------------------------------------------*/

#include "config/board_pins.hpp"
#include "config/default_thresholds.hpp"
#include "config/sys_params.hpp"
#include "core/data_store.hpp"
#include "core/hal_io.hpp"
#include "core/task_loop.hpp"
#include "drivers/bh1750.hpp"
#include "drivers/bmp280.hpp"
#include "drivers/dht22.hpp"
#include "drivers/i2c_bus.hpp"
#include "drivers/st7789.hpp"
#include "drivers/uart_link.hpp"
#include "gfx/slot_renderer.hpp"
#include "spi.h"
#include "ui/ui_presenter.hpp"
#include "usart.h"




/* ------- class prototypes-------------------------------------------------------------------------------------------*/





/* ------- macro -----------------------------------------------------------------------------------------------------*/





/* ------- variables -------------------------------------------------------------------------------------------------*/

namespace {

// 零堆全局静态装配（所有权唯一且编译期确定内存占用）
core::DataStore g_store;                 // 全局数据仓库
drv::I2cBus g_i2c;                       // 传感器共享 I2C 总线
drv::Bmp280 g_bmp280(g_i2c);             // 气压/温度传感器
drv::Bh1750 g_bh1750(g_i2c);             // 光照传感器
drv::Dht22 g_dht22;                      // 温湿度传感器
drv::St7789 g_lcd(hspi3);                // 240x240 SPI 彩屏
drv::UartLink g_uart(huart1);            // 上位机串口链路
gfx::SlotRenderer g_renderer(g_lcd);     // 条带式渲染器
ui::UiPresenter g_presenter(g_renderer); // V3-C 界面更新器

} // namespace


/* ------- function implement ----------------------------------------------------------------------------------------*/


namespace {

/**
 * @brief 根据环境光照平滑映射背光亮度
 * @param lux 当前照度（lx）
 * @return 背光千分比，范围 180..950
 */
uint16_t computeAutoBacklight(float lux) noexcept {
    constexpr float kMaxLux = 1000.0f;
    float norm              = lux / kMaxLux;
    if (norm < 0.0f)
        norm = 0.0f;
    if (norm > 1.0f)
        norm = 1.0f;
    const uint16_t span =
        static_cast<uint16_t>(cfg::defaults::kBacklightMaxPermille - cfg::defaults::kBacklightMinPermille);
    return static_cast<uint16_t>(cfg::defaults::kBacklightMinPermille + norm * static_cast<float>(span));
}

} // namespace

/**
 * @brief 应用主入口：初始化外设与服务，随后进入永不退出的主循环
 */
extern "C" void app_main(void) {
    // 1. 初始化微秒计时器(TIM6)、数据仓库、外设总线与中断
    core::hal::initMicrosTimer();
    g_store.init(cfg::defaults::kThresholds);

    g_i2c.init();
    g_dht22.init();
    g_uart.init();

    // 2. 注入传感器运行参数并完成上电注册
    const drv::Bmp280::Config bmp_cfg = {
        drv::bmp280::reg::kAddrSdoLow,       drv::bmp280::reg::Oversampling::X2, drv::bmp280::reg::Oversampling::X16,
        drv::bmp280::reg::PowerMode::Normal, drv::bmp280::reg::IirFilter::X16,   drv::bmp280::reg::StandbyTime::Ms250,
    };
    (void)g_bmp280.init(bmp_cfg);

    const drv::Bh1750::Config bh_cfg = {
        drv::bh1750::reg::kAddrLow,
        drv::bh1750::reg::Opcode::ContHRes,
        drv::bh1750::reg::kMtregDefault,
    };
    (void)g_bh1750.init(bh_cfg);

    // 3. 初始化显示并完成 V3-C 静态框架与初始画面渲染，随后打开背光防花屏
    g_lcd.init();
    g_presenter.drawStaticFrame();
    g_presenter.render(g_store.data(), core::DirtyBit::kAll, true);
    g_lcd.setBacklight(720U);

    // 4. 定义裸机协作式周期节拍器
    core::PeriodicTimer fast_sensor_tmr(cfg::sys::kFastSampleMs);
    core::PeriodicTimer dht_sensor_tmr(cfg::sys::kDhtSampleMs);
    core::PeriodicTimer render_tmr(cfg::sys::kRenderCheckMs);
    core::PeriodicTimer telemetry_tmr(cfg::sys::kTelemetryMs);

    uint32_t tx_pulse_until_ms = 0U;
    const uint32_t boot_ms     = core::hal::nowMs();

    // 5. 裸机主循环：事件优先 + 采样环 + 渲染环 + 上位机遥测环 + 空闲休眠
    while (true) {
        // [A] 实时响应上位机下发的二进制阈值帧
        core::ThresholdConfig new_th{};
        if (g_uart.pollThresholdUpdate(new_th)) {
            g_store.setThresholds(new_th);
        }

        // [B] 轮询 DHT22 非阻塞 TIM2+DMA 采集完成状态
        drv::Dht22::Reading dht_rd{};
        const auto dht_st = g_dht22.poll(dht_rd);
        if (dht_st == drv::Dht22::PollState::Ready) {
            g_store.updateDht22(dht_rd.temp_c, dht_rd.humi_rh, true);
        } else if (dht_st == drv::Dht22::PollState::Error) {
            g_store.updateDht22(0.0f, 0.0f, false);
        }

        // [C] TX 心跳灯超时熄灭
        if (g_store.data().tx_active && static_cast<int32_t>(core::hal::nowMs() - tx_pulse_until_ms) >= 0) {
            g_store.setTxActive(false);
        }

        // [D] 快速传感器采样环 (500 ms: BMP280 + BH1750 + 自适应背光 + 报警 LED)
        if (fast_sensor_tmr.due()) {
            drv::Bmp280::Reading bmp_rd{};
            if (g_bmp280.read(bmp_rd)) {
                g_store.updateBmp280(bmp_rd.pressure_hpa, bmp_rd.temp_c, true);
            } else {
                (void)g_bmp280.init(bmp_cfg);
                g_store.updateBmp280(0.0f, 0.0f, false);
            }

            float lux = 0.0f;
            if (g_bh1750.readLux(lux)) {
                g_store.updateBh1750(lux, true);
                if (g_store.thresholds().auto_backlight) {
                    g_lcd.setBacklight(computeAutoBacklight(g_store.data().lux));
                }
            } else {
                (void)g_bh1750.init(bh_cfg);
                g_store.updateBh1750(0.0f, false);
            }

            // PC13 板载 LED 低电平点亮：报警时亮，正常时灭
            core::hal::writeLed(g_store.data().alarm_bits == 0U);
        }

        // [E] DHT22 采样环 (上电满 2s 后每 2000 ms 启动一次硬件捕获)
        if ((core::hal::nowMs() - boot_ms) >= drv::dht22::reg::kPowerOnStableMs && dht_sensor_tmr.due()) {
            (void)g_dht22.startSample();
        }

        // [F] 显示局部刷新环 (仅在 DataStore 存在脏位时按槽位 DMA 推送)
        if (render_tmr.due()) {
            const uint16_t dirty = g_store.takeDirty();
            if (dirty != 0U) {
                g_presenter.render(g_store.data(), dirty, false);
            }
        }

        // [G] 上位机二进制遥测上传环 (1000 ms)
        if (telemetry_tmr.due()) {
            if (g_uart.sendTelemetry(g_store.data())) {
                g_store.setTxActive(true);
                tx_pulse_until_ms = core::hal::nowMs() + cfg::sys::kTxPulseMs;
            }
        }

        // [H] HAL 标准空闲睡眠（SysTick 1ms / DMA / UART IDLE 中断会瞬间唤醒）
        HAL_PWR_EnterSLEEPMode(PWR_MAINREGULATOR_ON, PWR_SLEEPENTRY_WFI);
    }
}
