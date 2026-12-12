/**
 *******************************************************************************
 * @file    st7789.cpp
 * @brief   ST7789 驱动实现：面板初始化、窗口寻址、DMA 刷屏与背光 PWM
 *******************************************************************************
 * @attention
 *
 * SPI3 发送完成回调依赖全局实例指针转发，初始化前不得产生 SPI3 DMA 传输。
 *
 *******************************************************************************
 * @note
 *
 * 背光在清屏前保持 0，避免上电过程中出现随机显存花屏。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */


/* ------- define ----------------------------------------------------------------------------------------------------*/




/* ------- include ---------------------------------------------------------------------------------------------------*/

#include "drivers/st7789.hpp"
#include "config/board_pins.hpp"
#include "core/hal_io.hpp"
#include "drivers/st7789_regs.hpp"




/* ------- class prototypes-------------------------------------------------------------------------------------------*/





/* ------- macro -----------------------------------------------------------------------------------------------------*/





/* ------- variables -------------------------------------------------------------------------------------------------*/



namespace drv {

namespace {
St7789* g_st7789_instance = nullptr; // ISR 转发用的唯一实例
}

} // namespace drv


/* ------- function implement ----------------------------------------------------------------------------------------*/


namespace drv {

/**
 * @brief 配置 LCD 控制引脚与背光 PWM
 */
void St7789::initControlPinsAndPwm() noexcept {
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_AFIO_CLK_ENABLE();
    __HAL_RCC_TIM4_CLK_ENABLE();

    // PD11 (CS), PD12 (DC): 推挽输出
    GPIO_InitTypeDef gpio{};
    gpio.Pin   = cfg::board::kLcdCsPin | cfg::board::kLcdDcPin;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(cfg::board::kLcdCsPort, &gpio);

    core::hal::writeLcdCs(true);
    core::hal::writeLcdDc(true);

    // PD13 (BL): 复用推挽输出 -> TIM4_CH2 Remap PWM
    gpio.Pin   = cfg::board::kLcdBlPin;
    gpio.Mode  = GPIO_MODE_AF_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(cfg::board::kLcdBlPort, &gpio);

    __HAL_AFIO_REMAP_TIM4_ENABLE();

    // TIM4_CH2 PWM1: 72 MHz / 72 = 1 MHz, ARR = 999 -> 1 kHz PWM
    htim4_.Instance               = TIM4;
    htim4_.Init.Prescaler         = static_cast<uint32_t>((cfg::board::kSysClkHz / 1'000'000UL) - 1UL);
    htim4_.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim4_.Init.Period            = cfg::board::kBacklightArr;
    htim4_.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim4_.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    (void)HAL_TIM_PWM_Init(&htim4_);

    TIM_OC_InitTypeDef oc{};
    oc.OCMode     = TIM_OCMODE_PWM1;
    oc.Pulse      = 0U; // 清屏前先关背光防花屏
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    oc.OCFastMode = TIM_OCFAST_DISABLE;
    (void)HAL_TIM_PWM_ConfigChannel(&htim4_, &oc, TIM_CHANNEL_2);
    (void)HAL_TIM_PWM_Start(&htim4_, TIM_CHANNEL_2);
}

/**
 * @brief 发送单字节命令
 * @param cmd 命令码
 */
void St7789::writeCmd(uint8_t cmd) noexcept {
    waitIdle();
    core::hal::writeLcdCs(false);
    core::hal::writeLcdDc(false);
    (void)HAL_SPI_Transmit(&hspi_, &cmd, 1U, 10U);
    core::hal::writeLcdCs(true);
}

/**
 * @brief 发送命令参数数据
 * @param data 数据缓冲
 * @param len 数据长度
 */
void St7789::writeData(const uint8_t* data, uint16_t len) noexcept {
    waitIdle();
    core::hal::writeLcdCs(false);
    core::hal::writeLcdDc(true);
    (void)HAL_SPI_Transmit(&hspi_, const_cast<uint8_t*>(data), len, 20U);
    core::hal::writeLcdCs(true);
}

/**
 * @brief 发送单字节数据
 * @param byte 数据
 */
void St7789::writeDataByte(uint8_t byte) noexcept { writeData(&byte, 1U); }

/**
 * @brief 写入面板初始化序列并开启显示
 */
void St7789::init() noexcept {
    g_st7789_instance = this;
    dma_busy_         = false;
    initControlPinsAndPwm();

    core::hal::delayMs(20U);
    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::SwReset));
    core::hal::delayMs(120U);

    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::MadCtl));
    writeDataByte(st7789::reg::kMadCtlNormal);

    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::ColMod));
    writeDataByte(st7789::reg::kColModRgb565);

    static constexpr uint8_t kPorch[] = {0x0C, 0x0C, 0x00, 0x33, 0x33};
    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::PorCtrl));
    writeData(kPorch, sizeof(kPorch));

    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::GCtrl));
    writeDataByte(0x35U);

    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::VcomS));
    writeDataByte(0x19U);

    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::LcmCtrl));
    writeDataByte(0x2CU);

    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::VdvVrhEn));
    writeDataByte(0x01U);

    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::VrhS));
    writeDataByte(0x12U);

    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::VdvS));
    writeDataByte(0x20U);

    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::FrCtrl2));
    writeDataByte(0x0FU);

    static constexpr uint8_t kPwCtrl1[] = {0xA4, 0xA1};
    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::PwCtrl1));
    writeData(kPwCtrl1, sizeof(kPwCtrl1));

    static constexpr uint8_t kPvGam[] = {0xD0, 0x04, 0x0D, 0x11, 0x13, 0x2B, 0x3F,
                                         0x54, 0x4C, 0x18, 0x0D, 0x0B, 0x1F, 0x23};
    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::PvGamCtrl));
    writeData(kPvGam, sizeof(kPvGam));

    static constexpr uint8_t kNvGam[] = {0xD0, 0x04, 0x0C, 0x11, 0x13, 0x2C, 0x3F,
                                         0x44, 0x51, 0x2F, 0x1F, 0x1F, 0x20, 0x23};
    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::NvGamCtrl));
    writeData(kNvGam, sizeof(kNvGam));

    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::InvOn));
    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::SlpOut));
    core::hal::delayMs(120U);
    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::DispOn));
}

/**
 * @brief 设置背光占空比
 * @param permille 亮度千分比，超过 ARR 时自动钳位
 */
void St7789::setBacklight(uint16_t permille) noexcept {
    if (permille > cfg::board::kBacklightArr) {
        permille = cfg::board::kBacklightArr;
    }
    __HAL_TIM_SET_COMPARE(&htim4_, TIM_CHANNEL_2, permille);
}

/**
 * @brief 设置矩形显存窗口
 * @param x0 左起像素
 * @param y0 上起像素
 * @param x1 右闭区间像素
 * @param y1 下闭区间像素
 */
void St7789::setWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) noexcept {
    const uint8_t col[4] = {
        static_cast<uint8_t>(x0 >> 8U),
        static_cast<uint8_t>(x0 & 0xFFU),
        static_cast<uint8_t>(x1 >> 8U),
        static_cast<uint8_t>(x1 & 0xFFU),
    };
    const uint8_t row[4] = {
        static_cast<uint8_t>(y0 >> 8U),
        static_cast<uint8_t>(y0 & 0xFFU),
        static_cast<uint8_t>(y1 >> 8U),
        static_cast<uint8_t>(y1 & 0xFFU),
    };
    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::CaSet));
    writeData(col, 4U);
    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::RaSet));
    writeData(row, 4U);
    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::RamWr));
}

/**
 * @brief 通过 SPI DMA 推送像素数据
 * @param wire_rgb565 大端字节序 RGB565 数据
 * @param pixel_count 像素个数
 */
void St7789::pushPixelsDma(const uint16_t* wire_rgb565, size_t pixel_count) noexcept {
    if (pixel_count == 0U) {
        return;
    }
    waitIdle();
    dma_busy_ = true;
    core::hal::writeLcdCs(false);
    core::hal::writeLcdDc(true);
    if (HAL_SPI_Transmit_DMA(&hspi_, const_cast<uint8_t*>(reinterpret_cast<const uint8_t*>(wire_rgb565)),
                             static_cast<uint16_t>(pixel_count * 2U)) != HAL_OK) {
        core::hal::writeLcdCs(true);
        dma_busy_ = false;
    }
}

/**
 * @brief 忙等直到当前 DMA 传输结束
 */
void St7789::waitIdle() noexcept {
    while (dma_busy_) {
    }
}

/**
 * @brief SPI 发送完成回调转发入口（ISR 上下文）
 */
void St7789::onSpiTxCompleteFromIsr() noexcept {
    core::hal::writeLcdCs(true);
    dma_busy_ = false;
}

} // namespace drv

/**
 * @brief SPI 发送完成回调，转发至 St7789 实例
 * @param hspi 触发回调的 SPI 句柄
 */
extern "C" void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef* hspi) {
    if (hspi == &hspi3 && drv::g_st7789_instance != nullptr) {
        drv::g_st7789_instance->onSpiTxCompleteFromIsr();
    }
}
