/**
 *******************************************************************************
 * @file    dht22.hpp
 * @brief   DHT22/AM2302 单总线温湿度驱动（TIM2_CH2 输入捕获 + DMA1_Channel7）
 *******************************************************************************
 * @attention
 *
 * PA1 需外部 4.7 kΩ 上拉电阻，且首次采样前必须上电稳定 2 s 以上。
 *
 *******************************************************************************
 * @note
 *
 * 采样流程为非阻塞状态机：startSample() 启动，poll() 由主循环推进直至 Ready/Error。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */
/* Define to prevent recursive inclusion -----------------------------------------------------------------------------*/

#ifndef SENSOR_DEMO_DHT22_HPP
#define SENSOR_DEMO_DHT22_HPP

/*-------- 1. includes and imports -----------------------------------------------------------------------------------*/


/* I. interface */

/* II. OS */

/* III. middlewares */

/* IV. drivers */
#include "drivers/dht22_regs.hpp"
#include "stm32f1xx_hal.h"
/* V. standard lib */
#include <stdint.h>


/*-------- 2. data type ----------------------------------------------------------------------------------------------*/




/*-------- 3. interface ---------------------------------------------------------------------------------------------*/



namespace drv {

/**
 * @brief DHT22 无阻塞温湿度驱动
 *
 * 使用 TIM2_CH2 下降沿输入捕获记录 42 个边沿，并由 DMA1_Channel7 直接搬运到内存。
 */
class Dht22 {
  public:
    /**
     * @brief 一次采样结果
     */
    struct Reading {
        float temp_c  = 0.0f; // 温度（°C）
        float humi_rh = 0.0f; // 相对湿度（%RH）
    };

    /**
     * @brief 采样状态机返回值
     */
    enum class PollState : uint8_t {
        Idle,  // 空闲，可启动下一次采样
        Busy,  // 采样进行中
        Ready, // 采样完成且校验通过
        Error, // 超时或校验失败
    };

    /**
     * @brief 初始化 TIM2 输入捕获、DMA 通道与中断
     */
    void init() noexcept;

    /**
     * @brief 启动一次采样（主机拉低数据线 >= 1 ms）
     * @retval true 已启动
     * @retval false 当前采样未结束
     */
    bool startSample() noexcept;

    /**
     * @brief 推进采样状态机并取出结果
     * @param out 采样成功时输出温湿度
     * @return 当前采样状态
     */
    PollState poll(Reading& out) noexcept;

    /**
     * @brief 查询传感器在线状态
     * @return true 表示最近一次采样成功
     */
    bool isOnline() const noexcept { return online_; }

    /**
     * @brief DMA1_Channel7 中断转发入口
     */
    void onDmaIrq() noexcept;

    /**
     * @brief TIM 输入捕获完成回调转发入口
     */
    void onCaptureComplete() noexcept;

  private:
    /**
     * @brief 采样内部状态
     */
    enum class State : uint8_t {
        Idle,          // 空闲
        StartPulseLow, // 主机起始低电平阶段
        Capturing,     // 等待 40-bit 数据捕获完成
    };

    /**
     * @brief 将数据线切换为开漏输出并拉低
     */
    void setPinOutputLow() noexcept;

    /**
     * @brief 将数据线切换为输入上拉，释放总线
     */
    void setPinInputPullUp() noexcept;

    /**
     * @brief 清零计数器并启动输入捕获 DMA
     */
    void armCaptureDma() noexcept;

    /**
     * @brief 停止输入捕获 DMA
     */
    void stopCaptureDma() noexcept;

    /**
     * @brief 解析 42 个边沿并校验温湿度帧
     * @param out 校验通过时输出温湿度
     * @retval true 帧有效
     * @retval false 应答/位宽/校验和异常
     */
    bool decodeFrame(Reading& out) noexcept;

    TIM_HandleTypeDef htim2_{};                  // TIM2 输入捕获句柄
    DMA_HandleTypeDef hdma_tim2_ch2_{};          // TIM2_CH2 对应 DMA 句柄
    uint16_t cap_buf_[dht22::reg::kEdgeCount]{}; // 边沿时间戳缓冲
    volatile bool dma_done_  = false;            // DMA 传输完成标志
    State state_             = State::Idle;      // 采样状态
    uint32_t state_start_ms_ = 0U;               // 当前状态启动时刻（ms）
    uint16_t start_us_       = 0U;               // 起始低电平时刻（us）
    bool online_             = false;            // 在线标志
};

} // namespace drv


/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_DHT22_HPP
