#pragma once

#include <stdint.h>
#include <stddef.h>
#include "spi.h"
#include "stm32f1xx_hal.h"

namespace drv {

// 自研 ST7789 驱动（纯 HAL API）：SPI3 使用 HAL DMA，CS/DC 使用 HAL_GPIO，背光使用 TIM4_CH2 HAL PWM
class St7789 {
public:
    explicit St7789(SPI_HandleTypeDef& hspi) noexcept : hspi_(hspi) {}

    void init() noexcept;
    void setBacklight(uint16_t permille) noexcept;

    void setWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) noexcept;
    void pushPixelsDma(const uint16_t* wire_rgb565, size_t pixel_count) noexcept;
    void waitIdle() noexcept;

    void onSpiTxCompleteFromIsr() noexcept;

private:
    void initControlPinsAndPwm() noexcept;
    void writeCmd(uint8_t cmd) noexcept;
    void writeData(const uint8_t* data, uint16_t len) noexcept;
    void writeDataByte(uint8_t byte) noexcept;

    SPI_HandleTypeDef& hspi_;
    TIM_HandleTypeDef  htim4_{};
    volatile bool      dma_busy_ = false;
};

} // namespace drv
