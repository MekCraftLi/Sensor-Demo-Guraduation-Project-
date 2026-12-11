#pragma once

#include <stdint.h>
#include "stm32f1xx_hal.h"
#include "drivers/dht22_regs.hpp"

namespace drv {

// DHT22 无阻塞驱动（纯 HAL API）：PA1 (TIM2_CH2) 下降沿输入捕获 + DMA1_Channel7
class Dht22 {
public:
    struct Reading {
        float temp_c  = 0.0f;
        float humi_rh = 0.0f;
    };

    enum class PollState : uint8_t {
        Idle,
        Busy,
        Ready,
        Error,
    };

    void      init() noexcept;
    bool      startSample() noexcept;
    PollState poll(Reading& out) noexcept;
    bool      isOnline() const noexcept { return online_; }

    void onDmaIrq() noexcept;
    void onCaptureComplete() noexcept;

private:
    enum class State : uint8_t {
        Idle,
        StartPulseLow,
        Capturing,
    };

    void setPinOutputLow() noexcept;
    void setPinInputPullUp() noexcept;
    void armCaptureDma() noexcept;
    void stopCaptureDma() noexcept;
    bool decodeFrame(Reading& out) noexcept;

    TIM_HandleTypeDef htim2_{};
    DMA_HandleTypeDef hdma_tim2_ch2_{};
    uint16_t          cap_buf_[dht22::reg::kEdgeCount]{};
    volatile bool     dma_done_       = false;
    State             state_          = State::Idle;
    uint32_t          state_start_ms_ = 0U;
    uint16_t          start_us_       = 0U;
    bool              online_         = false;
};

} // namespace drv
