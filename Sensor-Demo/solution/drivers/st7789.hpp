/**
 *******************************************************************************
 * @file    st7789.hpp
 * @brief   ST7789 240x240 SPI 彩屏驱动（HAL SPI3 DMA 刷屏 + TIM4_CH2 PWM 背光）
 *******************************************************************************
 * @attention
 *
 * CS=PD11、DC=PD12、BL=PD13（TIM4_CH2 Remap）；SPI3 句柄需由 CubeMX 预先初始化。
 *
 *******************************************************************************
 * @note
 *
 * 像素数据以高位在前的 RGB565 大端字节流发送，行条带缓冲由上层渲染器提供。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */
/* Define to prevent recursive inclusion -----------------------------------------------------------------------------*/

#ifndef SENSOR_DEMO_ST7789_HPP
#define SENSOR_DEMO_ST7789_HPP

/*-------- 1. includes and imports -----------------------------------------------------------------------------------*/


/* I. interface */

/* II. OS */

/* III. middlewares */

/* IV. drivers */
#include "spi.h"
#include "stm32f1xx_hal.h"
/* V. standard lib */
#include <stddef.h>
#include <stdint.h>


/*-------- 2. data type ----------------------------------------------------------------------------------------------*/




/*-------- 3. interface ---------------------------------------------------------------------------------------------*/



namespace drv {

/**
 * @brief ST7789 彩屏驱动类
 *
 * 提供窗口设置、DMA 像素推送与背光 PWM 调节，不做任何像素混合运算。
 */
class St7789 {
  public:
    /**
     * @brief 构造函数，绑定已初始化的 SPI 外设
     * @param hspi SPI 句柄（本板为 SPI3，8-bit 主机模式）
     */
    explicit St7789(SPI_HandleTypeDef& hspi) noexcept : hspi_(hspi) {}

    /**
     * @brief 配置控制引脚、背光 PWM 并写入面板初始化序列
     */
    void init() noexcept;

    /**
     * @brief 设置背光占空比
     * @param permille 亮度千分比，0..999
     */
    void setBacklight(uint16_t permille) noexcept;

    /**
     * @brief 设置矩形显存窗口
     * @param x0 左起像素
     * @param y0 上起像素
     * @param x1 右闭区间像素
     * @param y1 下闭区间像素
     */
    void setWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) noexcept;

    /**
     * @brief 通过 SPI DMA 推送像素数据
     * @param wire_rgb565 已转换为大端字节序的 RGB565 数据
     * @param pixel_count 像素个数
     */
    void pushPixelsDma(const uint16_t* wire_rgb565, size_t pixel_count) noexcept;

    /**
     * @brief 忙等直到当前 DMA 传输结束
     */
    void waitIdle() noexcept;

    /**
     * @brief SPI 发送完成回调转发入口（ISR 上下文）
     */
    void onSpiTxCompleteFromIsr() noexcept;

  private:
    /**
     * @brief 配置 PD11/PD12 推挽输出与 PD13 复用 PWM
     */
    void initControlPinsAndPwm() noexcept;

    /**
     * @brief 发送单字节命令
     * @param cmd 命令码
     */
    void writeCmd(uint8_t cmd) noexcept;

    /**
     * @brief 发送命令参数数据
     * @param data 数据缓冲
     * @param len 数据长度
     */
    void writeData(const uint8_t* data, uint16_t len) noexcept;

    /**
     * @brief 发送单字节数据
     * @param byte 数据
     */
    void writeDataByte(uint8_t byte) noexcept;

    SPI_HandleTypeDef& hspi_;        // 外部 SPI 句柄
    TIM_HandleTypeDef htim4_{};      // 背光 PWM 定时器句柄
    volatile bool dma_busy_ = false; // DMA 传输忙标志
};

} // namespace drv


/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_ST7789_HPP
