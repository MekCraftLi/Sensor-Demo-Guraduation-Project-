#include "drivers/st7789.hpp"
#include "drivers/st7789_regs.hpp"
#include "config/board_pins.hpp"
#include "core/reg_io.hpp"
#include "stm32f1xx.h"

namespace drv {

namespace {
St7789* g_st7789_instance = nullptr;
}

void St7789::initControlPinsAndPwm() noexcept {
    // 使能 GPIOD、AFIO、TIM4 时钟
    RCC->APB2ENR |= RCC_APB2ENR_IOPDEN | RCC_APB2ENR_AFIOEN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM4EN;

    // PD11 (CS), PD12 (DC): 通用推挽输出 50 MHz (MODE=11, CNF=00 -> 0x3)
    // PD13 (BL): 复用推挽输出 50 MHz (MODE=11, CNF=10 -> 0xB) -> TIM4_CH2 Remap
    GPIOD->CRH = (GPIOD->CRH & ~(0xFFFUL << 12U)) | (0xB33UL << 12U);
    core::reg::LcdCsPin::high();
    core::reg::LcdDcPin::high();

    // 开启 TIM4 完全重映射 (PD12..PD15 -> TIM4_CH1..CH4，仅启用 CH2=PD13)
    AFIO->MAPR |= AFIO_MAPR_TIM4_REMAP;

    // TIM4_CH2 PWM1: 72 MHz / 72 = 1 MHz, ARR = 999 -> 1 kHz PWM
    TIM4->CR1   = 0U;
    TIM4->PSC   = (cfg::board::kSysClkHz / 1'000'000UL) - 1UL;
    TIM4->ARR   = cfg::board::kBacklightArr;
    TIM4->CCR2  = 0U; // 上电完成清屏前先熄灭背光防花屏
    TIM4->CCMR1 = (TIM4->CCMR1 & ~0xFF00U) | (0x68U << 8U); // OC2M=PWM1 (110), OC2PE=1
    TIM4->CCER  = TIM_CCER_CC2E;
    TIM4->CR1   = TIM_CR1_ARPE | TIM_CR1_CEN;
    TIM4->EGR   = TIM_EGR_UG;
}

void St7789::writeCmd(uint8_t cmd) noexcept {
    waitIdle();
    core::reg::LcdCsPin::low();
    core::reg::LcdDcPin::low();
    (void)HAL_SPI_Transmit(&hspi_, &cmd, 1U, 10U);
    core::reg::LcdCsPin::high();
}

void St7789::writeData(const uint8_t* data, uint16_t len) noexcept {
    waitIdle();
    core::reg::LcdCsPin::low();
    core::reg::LcdDcPin::high();
    (void)HAL_SPI_Transmit(&hspi_, const_cast<uint8_t*>(data), len, 20U);
    core::reg::LcdCsPin::high();
}

void St7789::writeDataByte(uint8_t byte) noexcept {
    writeData(&byte, 1U);
}

void St7789::init() noexcept {
    g_st7789_instance = this;
    dma_busy_ = false;
    initControlPinsAndPwm();

    core::reg::delayMsBlocking(20U);
    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::SwReset));
    core::reg::delayMsBlocking(120U);

    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::MadCtl));
    writeDataByte(st7789::reg::kMadCtlNormal);

    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::ColMod));
    writeDataByte(st7789::reg::kColModRgb565);

    static constexpr uint8_t kPorch[] = { 0x0C, 0x0C, 0x00, 0x33, 0x33 };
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
    writeDataByte(0x0FU); // 60 Hz

    static constexpr uint8_t kPwCtrl1[] = { 0xA4, 0xA1 };
    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::PwCtrl1));
    writeData(kPwCtrl1, sizeof(kPwCtrl1));

    static constexpr uint8_t kPvGam[] = {
        0xD0, 0x04, 0x0D, 0x11, 0x13, 0x2B, 0x3F,
        0x54, 0x4C, 0x18, 0x0D, 0x0B, 0x1F, 0x23
    };
    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::PvGamCtrl));
    writeData(kPvGam, sizeof(kPvGam));

    static constexpr uint8_t kNvGam[] = {
        0xD0, 0x04, 0x0C, 0x11, 0x13, 0x2C, 0x3F,
        0x44, 0x51, 0x2F, 0x1F, 0x1F, 0x20, 0x23
    };
    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::NvGamCtrl));
    writeData(kNvGam, sizeof(kNvGam));

    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::InvOn));
    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::SlpOut));
    core::reg::delayMsBlocking(120U);
    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::DispOn));
}

void St7789::setBacklight(uint16_t permille) noexcept {
    core::reg::setBacklightPermille(permille);
}

void St7789::setWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) noexcept {
    const uint8_t col[4] = {
        static_cast<uint8_t>(x0 >> 8U), static_cast<uint8_t>(x0 & 0xFFU),
        static_cast<uint8_t>(x1 >> 8U), static_cast<uint8_t>(x1 & 0xFFU),
    };
    const uint8_t row[4] = {
        static_cast<uint8_t>(y0 >> 8U), static_cast<uint8_t>(y0 & 0xFFU),
        static_cast<uint8_t>(y1 >> 8U), static_cast<uint8_t>(y1 & 0xFFU),
    };
    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::CaSet));
    writeData(col, 4U);
    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::RaSet));
    writeData(row, 4U);
    writeCmd(static_cast<uint8_t>(st7789::reg::Cmd::RamWr));
}

void St7789::pushPixelsDma(const uint16_t* wire_rgb565, size_t pixel_count) noexcept {
    if (pixel_count == 0U) {
        return;
    }
    waitIdle();
    dma_busy_ = true;
    core::reg::LcdCsPin::low();
    core::reg::LcdDcPin::high();
    if (HAL_SPI_Transmit_DMA(&hspi_,
                             const_cast<uint8_t*>(reinterpret_cast<const uint8_t*>(wire_rgb565)),
                             static_cast<uint16_t>(pixel_count * 2U)) != HAL_OK) {
        core::reg::LcdCsPin::high();
        dma_busy_ = false;
    }
}

void St7789::waitIdle() noexcept {
    while (dma_busy_) {
        __NOP();
    }
}

void St7789::onSpiTxCompleteFromIsr() noexcept {
    core::reg::LcdCsPin::high();
    dma_busy_ = false;
}

} // namespace drv

extern "C" void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef* hspi) {
    if (hspi == &hspi3 && drv::g_st7789_instance != nullptr) {
        drv::g_st7789_instance->onSpiTxCompleteFromIsr();
    }
}
