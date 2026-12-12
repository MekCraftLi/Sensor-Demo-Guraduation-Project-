/**
 *******************************************************************************
 * @file    dht22.cpp
 * @brief   DHT22/AM2302 驱动实现：TIM2 输入捕获 + DMA 非阻塞采样状态机
 *******************************************************************************
 * @attention
 *
 * 依赖 CubeMX 已配置 DMA1_Channel7 中断向量，ISR 通过全局实例指针转发。
 *
 *******************************************************************************
 * @note
 *
 * 采样过程不使用任何阻塞延时，主循环轮询 poll() 即可获得最终结果。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */


/* ------- define ----------------------------------------------------------------------------------------------------*/




/* ------- include ---------------------------------------------------------------------------------------------------*/

#include "drivers/dht22.hpp"
#include "config/board_pins.hpp"
#include "core/hal_io.hpp"




/* ------- class prototypes-------------------------------------------------------------------------------------------*/





/* ------- macro -----------------------------------------------------------------------------------------------------*/





/* ------- variables -------------------------------------------------------------------------------------------------*/



namespace drv {

namespace {
Dht22* g_dht22_instance = nullptr; // ISR 转发用的唯一实例
}

} // namespace drv


/* ------- function implement ----------------------------------------------------------------------------------------*/


namespace drv {

/**
 * @brief 初始化 TIM2 输入捕获、DMA1_Channel7 与中断
 */
void Dht22::init() noexcept {
    g_dht22_instance = this;

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_TIM2_CLK_ENABLE();
    __HAL_RCC_DMA1_CLK_ENABLE();

    setPinInputPullUp();

    // TIM2: 72 MHz / 72 = 1 MHz (1 us/tick)
    htim2_.Instance               = TIM2;
    htim2_.Init.Prescaler         = static_cast<uint32_t>((cfg::board::kSysClkHz / 1'000'000UL) - 1UL);
    htim2_.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim2_.Init.Period            = 0xFFFFU;
    htim2_.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim2_.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    (void)HAL_TIM_IC_Init(&htim2_);

    TIM_IC_InitTypeDef ic{};
    ic.ICPolarity  = TIM_INPUTCHANNELPOLARITY_FALLING;
    ic.ICSelection = TIM_ICSELECTION_DIRECTTI;
    ic.ICPrescaler = TIM_ICPSC_DIV1;
    ic.ICFilter    = 0x03U; // 8-sample glitch filter
    (void)HAL_TIM_IC_ConfigChannel(&htim2_, &ic, TIM_CHANNEL_2);

    // DMA1_Channel7 映射到 TIM2_CH2
    hdma_tim2_ch2_.Instance                 = DMA1_Channel7;
    hdma_tim2_ch2_.Init.Direction           = DMA_PERIPH_TO_MEMORY;
    hdma_tim2_ch2_.Init.PeriphInc           = DMA_PINC_DISABLE;
    hdma_tim2_ch2_.Init.MemInc              = DMA_MINC_ENABLE;
    hdma_tim2_ch2_.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
    hdma_tim2_ch2_.Init.MemDataAlignment    = DMA_MDATAALIGN_HALFWORD;
    hdma_tim2_ch2_.Init.Mode                = DMA_NORMAL;
    hdma_tim2_ch2_.Init.Priority            = DMA_PRIORITY_HIGH;
    (void)HAL_DMA_Init(&hdma_tim2_ch2_);

    __HAL_LINKDMA(&htim2_, hdma[TIM_DMA_ID_CC2], hdma_tim2_ch2_);

    HAL_NVIC_SetPriority(DMA1_Channel7_IRQn, 2U, 0U);
    HAL_NVIC_EnableIRQ(DMA1_Channel7_IRQn);

    state_  = State::Idle;
    online_ = false;
}

/**
 * @brief 将数据线切换为开漏输出并拉低，产生起始信号
 */
void Dht22::setPinOutputLow() noexcept {
    GPIO_InitTypeDef gpio{};
    gpio.Pin   = cfg::board::kDhtPin;
    gpio.Mode  = GPIO_MODE_OUTPUT_OD;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(cfg::board::kDhtPort, &gpio);
    core::hal::writePin(cfg::board::kDhtPort, cfg::board::kDhtPin, false);
}

/**
 * @brief 将数据线切换为输入上拉，释放总线
 */
void Dht22::setPinInputPullUp() noexcept {
    GPIO_InitTypeDef gpio{};
    gpio.Pin  = cfg::board::kDhtPin;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(cfg::board::kDhtPort, &gpio);
}

/**
 * @brief 清零计数器并启动输入捕获 DMA
 */
void Dht22::armCaptureDma() noexcept {
    dma_done_ = false;
    __HAL_TIM_SET_COUNTER(&htim2_, 0U);
    (void)HAL_TIM_IC_Start_DMA(&htim2_, TIM_CHANNEL_2, reinterpret_cast<uint32_t*>(cap_buf_), dht22::reg::kEdgeCount);
}

/**
 * @brief 停止输入捕获 DMA
 */
void Dht22::stopCaptureDma() noexcept { (void)HAL_TIM_IC_Stop_DMA(&htim2_, TIM_CHANNEL_2); }

/**
 * @brief 启动一次采样
 * @return 是否成功进入起始低电平阶段
 */
bool Dht22::startSample() noexcept {
    if (state_ != State::Idle) {
        return false;
    }
    setPinOutputLow();
    start_us_       = core::hal::nowUs();
    state_start_ms_ = core::hal::nowMs();
    state_          = State::StartPulseLow;
    return true;
}

/**
 * @brief DMA1_Channel7 中断转发入口
 */
void Dht22::onDmaIrq() noexcept { HAL_DMA_IRQHandler(&hdma_tim2_ch2_); }

/**
 * @brief 输入捕获 DMA 完成回调转发入口
 */
void Dht22::onCaptureComplete() noexcept {
    stopCaptureDma();
    dma_done_ = true;
}

/**
 * @brief 推进采样状态机
 * @param out 采样成功时输出温湿度
 * @return 当前采样状态
 */
Dht22::PollState Dht22::poll(Reading& out) noexcept {
    if (state_ == State::Idle) {
        return PollState::Idle;
    }

    if (state_ == State::StartPulseLow) {
        const uint16_t elapsed_us = static_cast<uint16_t>(core::hal::nowUs() - start_us_);
        if (elapsed_us >= dht22::reg::kStartLowUs) {
            setPinInputPullUp();
            armCaptureDma();
            state_start_ms_ = core::hal::nowMs();
            state_          = State::Capturing;
        }
        return PollState::Busy;
    }

    if (dma_done_) {
        state_ = State::Idle;
        if (decodeFrame(out)) {
            online_ = true;
            return PollState::Ready;
        }
        online_ = false;
        return PollState::Error;
    }

    if ((core::hal::nowMs() - state_start_ms_) >= dht22::reg::kCaptureTimeoutMs) {
        stopCaptureDma();
        setPinInputPullUp();
        state_  = State::Idle;
        online_ = false;
        return PollState::Error;
    }

    return PollState::Busy;
}

/**
 * @brief 解析边沿时间戳并校验温湿度帧
 * @param out 校验通过时输出温湿度
 * @return 帧是否有效
 */
bool Dht22::decodeFrame(Reading& out) noexcept {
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
        bytes[i >> 3U] =
            static_cast<uint8_t>((bytes[i >> 3U] << 1U) | ((dt > dht22::reg::kBitOneThresholdUs) ? 1U : 0U));
    }

    const uint8_t sum = static_cast<uint8_t>(bytes[0] + bytes[1] + bytes[2] + bytes[3]);
    if (sum != bytes[4]) {
        return false;
    }

    const uint16_t raw_h = (static_cast<uint16_t>(bytes[0]) << 8U) | bytes[1];
    const uint16_t raw_t = (static_cast<uint16_t>(bytes[2]) << 8U) | bytes[3];

    out.humi_rh          = static_cast<float>(raw_h) * 0.1f;
    if ((raw_t & 0x8000U) != 0U) {
        out.temp_c = -static_cast<float>(raw_t & 0x7FFFU) * 0.1f;
    } else {
        out.temp_c = static_cast<float>(raw_t) * 0.1f;
    }
    return true;
}

} // namespace drv

/**
 * @brief DMA1_Channel7 中断服务函数，转发至 Dht22 实例
 */
extern "C" void DMA1_Channel7_IRQHandler(void) {
    if (drv::g_dht22_instance != nullptr) {
        drv::g_dht22_instance->onDmaIrq();
    }
}

/**
 * @brief TIM 输入捕获完成回调，转发至 Dht22 实例
 * @param htim 触发回调的定时器句柄
 */
extern "C" void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef* htim) {
    if (htim->Instance == TIM2 && drv::g_dht22_instance != nullptr) {
        drv::g_dht22_instance->onCaptureComplete();
    }
}
