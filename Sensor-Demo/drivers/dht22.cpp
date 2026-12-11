#include "drivers/dht22.hpp"
#include "config/board_pins.hpp"
#include "core/reg_io.hpp"
#include "stm32f1xx.h"

namespace drv {

namespace {
Dht22* g_dht22_instance = nullptr;
}

void Dht22::init() noexcept {
    g_dht22_instance = this;

    // 使能 GPIOA、TIM2、DMA1 时钟
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    RCC->AHBENR  |= RCC_AHBENR_DMA1EN;

    setPinInputPullUp();

    // TIM2: APB1=36MHz (分频!=1) -> 定时器时钟 = 72 MHz, PSC=71 -> 1 MHz (1 us/tick)
    TIM2->CR1  = 0U;
    TIM2->PSC  = (cfg::board::kSysClkHz / 1'000'000UL) - 1UL;
    TIM2->ARR  = 0xFFFFU;
    TIM2->CCER = 0U;
    // CH2 映射到 TI2 (CC2S=01), 输入滤波 IC2F=0011 (8 个采样点防毛刺)
    TIM2->CCMR1 = (TIM2->CCMR1 & ~0xFF00U) | (0x31U << 8U);
    TIM2->EGR   = TIM_EGR_UG;

    // 启用 DMA1_Channel7 中断（TIM2_CH2 对应 DMA1_Channel7）
    NVIC_SetPriority(DMA1_Channel7_IRQn, 2U);
    NVIC_EnableIRQ(DMA1_Channel7_IRQn);

    state_  = State::Idle;
    online_ = false;
}

void Dht22::setPinOutputLow() noexcept {
    // PA1: 通用开漏输出 2 MHz (MODE1=10, CNF1=01 -> 0x6) 并拉低
    GPIOA->BRR = cfg::board::kDhtPinMask;
    GPIOA->CRL = (GPIOA->CRL & ~(0xFUL << 4U)) | (0x6UL << 4U);
}

void Dht22::setPinInputPullUp() noexcept {
    // PA1: 上拉输入 (MODE1=00, CNF1=10 -> 0x8, ODR1=1)
    GPIOA->CRL  = (GPIOA->CRL & ~(0xFUL << 4U)) | (0x8UL << 4U);
    GPIOA->BSRR = cfg::board::kDhtPinMask;
}

void Dht22::armCaptureDma() noexcept {
    dma_done_ = false;

    DMA1_Channel7->CCR  = 0U;
    DMA1->IFCR          = DMA_IFCR_CGIF7 | DMA_IFCR_CTCIF7 | DMA_IFCR_CHTIF7 | DMA_IFCR_CTEIF7;
    DMA1_Channel7->CPAR = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&TIM2->CCR2));
    DMA1_Channel7->CMAR = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(cap_buf_));
    DMA1_Channel7->CNDTR = dht22::reg::kEdgeCount;
    // 外设->内存, 16-bit->16-bit, 内存自增, 传输完成中断, 高优先级
    DMA1_Channel7->CCR  = DMA_CCR_MINC | DMA_CCR_PSIZE_0 | DMA_CCR_MSIZE_0 |
                          DMA_CCR_PL_1 | DMA_CCR_TCIE | DMA_CCR_EN;

    // TIM2 CH2 下降沿捕获 (CC2P=1, CC2E=1) + 开启 CC2 DMA 请求
    TIM2->CR1  &= ~TIM_CR1_CEN;
    TIM2->CNT   = 0U;
    TIM2->SR    = 0U;
    TIM2->DIER |= TIM_DIER_CC2DE;
    TIM2->CCER |= (TIM_CCER_CC2P | TIM_CCER_CC2E);
    TIM2->CR1  |= TIM_CR1_CEN;
}

void Dht22::stopCaptureDma() noexcept {
    TIM2->CR1  &= ~TIM_CR1_CEN;
    TIM2->DIER &= ~TIM_DIER_CC2DE;
    TIM2->CCER &= ~(TIM_CCER_CC2P | TIM_CCER_CC2E);
    DMA1_Channel7->CCR &= ~DMA_CCR_EN;
}

bool Dht22::startSample() noexcept {
    if (state_ != State::Idle) {
        return false;
    }
    setPinOutputLow();
    start_cycles_   = core::reg::cycles();
    state_start_ms_ = core::reg::nowMs();
    state_          = State::StartPulseLow;
    return true;
}

void Dht22::onDmaCompleteFromIsr() noexcept {
    stopCaptureDma();
    dma_done_ = true;
}

Dht22::PollState Dht22::poll(Reading& out) noexcept {
    if (state_ == State::Idle) {
        return PollState::Idle;
    }

    if (state_ == State::StartPulseLow) {
        const uint32_t elapsed_cycles = core::reg::cycles() - start_cycles_;
        constexpr uint32_t kNeedCycles = dht22::reg::kStartLowUs * (cfg::board::kSysClkHz / 1'000'000UL);
        if (elapsed_cycles >= kNeedCycles) {
            // 释放总线并立即启动 TIM2_CH2 + DMA 捕获
            setPinInputPullUp();
            armCaptureDma();
            state_start_ms_ = core::reg::nowMs();
            state_          = State::Capturing;
        }
        return PollState::Busy;
    }

    // State::Capturing
    if (dma_done_) {
        state_ = State::Idle;
        if (decodeFrame(out)) {
            online_ = true;
            return PollState::Ready;
        }
        online_ = false;
        return PollState::Error;
    }

    if ((core::reg::nowMs() - state_start_ms_) >= dht22::reg::kCaptureTimeoutMs) {
        stopCaptureDma();
        setPinInputPullUp();
        state_  = State::Idle;
        online_ = false;
        return PollState::Error;
    }

    return PollState::Busy;
}

bool Dht22::decodeFrame(Reading& out) noexcept {
    // 验证应答周期 (cap[1] - cap[0] ≈ 160 us)
    const uint16_t resp_us = static_cast<uint16_t>(cap_buf_[1] - cap_buf_[0]);
    if (resp_us < dht22::reg::kRespMinUs || resp_us > dht22::reg::kRespMaxUs) {
        return false;
    }

    uint8_t bytes[5]{};
    for (uint8_t i = 0U; i < 40U; ++i) {
        const uint16_t dt = static_cast<uint16_t>(cap_buf_[i + 2U] - cap_buf_[i + 1U]);
        if (dt < dht22::reg::kBitZeroMinUs || dt > dht22::reg::kBitOneMaxUs) {
            return false;
        }
        bytes[i >> 3U] = static_cast<uint8_t>((bytes[i >> 3U] << 1U) |
                                              ((dt > dht22::reg::kBitOneThresholdUs) ? 1U : 0U));
    }

    const uint8_t sum = static_cast<uint8_t>(bytes[0] + bytes[1] + bytes[2] + bytes[3]);
    if (sum != bytes[4]) {
        return false;
    }

    const uint16_t raw_h = (static_cast<uint16_t>(bytes[0]) << 8U) | bytes[1];
    const uint16_t raw_t = (static_cast<uint16_t>(bytes[2]) << 8U) | bytes[3];

    out.humi_rh = static_cast<float>(raw_h) * 0.1f;
    if ((raw_t & 0x8000U) != 0U) {
        out.temp_c = -static_cast<float>(raw_t & 0x7FFFU) * 0.1f;
    } else {
        out.temp_c = static_cast<float>(raw_t) * 0.1f;
    }
    return true;
}

} // namespace drv

extern "C" void DMA1_Channel7_IRQHandler(void) {
    if ((DMA1->ISR & DMA_ISR_TCIF7) != 0U) {
        DMA1->IFCR = DMA_IFCR_CTCIF7 | DMA_IFCR_CGIF7;
        if (drv::g_dht22_instance != nullptr) {
            drv::g_dht22_instance->onDmaCompleteFromIsr();
        }
    } else {
        DMA1->IFCR = DMA_IFCR_CGIF7;
    }
}
