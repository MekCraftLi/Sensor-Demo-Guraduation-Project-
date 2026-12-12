/**
 *******************************************************************************
 * @file    uart_link.hpp
 * @brief   上位机二进制帧通信链路（USART1 DMA + ReceiveToIdle）
 *******************************************************************************
 * @attention
 *
 * 帧格式：SOF(2B) + TYPE(1B) + LEN(1B) + SEQ(1B) + PAYLOAD(N) + CRC16(2B)，多字节字段为小端。
 *
 *******************************************************************************
 * @note
 *
 * 接收端由 DMA 半满/IDLE 事件写入 256 B 无锁环形缓冲，主循环调用 pollThresholdUpdate() 解析。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */
/* Define to prevent recursive inclusion -----------------------------------------------------------------------------*/

#ifndef SENSOR_DEMO_UART_LINK_HPP
#define SENSOR_DEMO_UART_LINK_HPP

/*-------- 1. includes and imports -----------------------------------------------------------------------------------*/


/* I. interface */
#include "config/sys_params.hpp"
#include "core/types.hpp"
#include "core/utils.hpp"
/* II. OS */

/* III. middlewares */

/* IV. drivers */
#include "usart.h"
/* V. standard lib */
#include <stddef.h>
#include <stdint.h>


/*-------- 2. data type ----------------------------------------------------------------------------------------------*/



namespace drv {

/**
 * @brief 上位机通信协议定义
 *
 * 采用紧凑二进制帧，遥测与阈值下发分别对应固定长度的 packed 结构体。
 */
namespace proto {
constexpr uint8_t kSof0 = 0xAAU; // 帧头首字节
constexpr uint8_t kSof1 = 0x55U; // 帧头次字节

/**
 * @brief 帧类型
 */
enum class MsgType : uint8_t {
    Telemetry     = 0x01U, // 下位机 -> 上位机：周期遥测
    SetThresholds = 0x02U, // 上位机 -> 下位机：阈值下发
    Ack           = 0x82U, // 下位机 -> 上位机：阈值设置应答
};

/**
 * @brief 遥测帧负载（22 字节）
 */
struct __attribute__((packed)) TelemetryPayload {
    int16_t temp_c_x100;    // 温度，0.01 °C
    int16_t bmp_temp_x100;  // BMP280 副温度，0.01 °C
    uint16_t humi_x100;     // 相对湿度，0.01 %RH
    uint32_t lux_x10;       // 照度，0.1 lx
    uint32_t pressure_pa;   // 气压，Pa
    int16_t dew_point_x100; // 露点，0.01 °C
    int16_t altitude_m;     // 相对海拔，m
    uint8_t comfort;        // 舒适度枚举值
    uint8_t alarm_bits;     // 报警位组合
    uint8_t online_bits;    // 传感器在线位组合
    uint8_t reserved;       // 对齐保留
};
static_assert(sizeof(TelemetryPayload) == 22U, "Unexpected TelemetryPayload size");

/**
 * @brief 阈值下发帧负载（16 字节）
 */
struct __attribute__((packed)) ThresholdPayload {
    int16_t temp_max_x100;  // 温度上限，0.01 °C
    int16_t temp_min_x100;  // 温度下限，0.01 °C
    uint16_t humi_max_x100; // 湿度上限，0.01 %RH
    uint32_t lux_max;       // 照度上限，lx
    uint32_t p0_pa;         // 海平面参考气压，Pa
    uint8_t flags;          // bit0: auto_backlight
    uint8_t reserved;       // 对齐保留
};
static_assert(sizeof(ThresholdPayload) == 16U, "Unexpected ThresholdPayload size");
} // namespace proto

/**
 * @brief 基于 HAL USART1 DMA + ReceiveToIdle 的二进制双向通信类
 */
class UartLink {
  public:
    /**
     * @brief 构造函数，绑定已初始化的串口句柄
     * @param huart UART 句柄（本板为 USART1）
     */
    explicit UartLink(UART_HandleTypeDef& huart) noexcept : huart_(huart) {}

    /**
     * @brief 清空接收状态并启动 ReceiveToIdle DMA
     */
    void init() noexcept;

    /**
     * @brief 组帧并发送一次遥测数据
     * @param data 当前环境数据快照
     * @retval true 已启动 DMA 发送
     * @retval false 上一帧未发完或帧长超限
     */
    bool sendTelemetry(const core::EnvData& data) noexcept;

    /**
     * @brief 解析接收缓冲中的阈值下发行
     * @param out_cfg 收到有效阈值帧时输出新配置
     * @retval true 解析到一帧有效阈值配置
     * @retval false 暂无完整有效帧
     */
    bool pollThresholdUpdate(core::ThresholdConfig& out_cfg) noexcept;

    /**
     * @brief 串口接收事件转发入口（ISR 上下文）
     * @param size 本次 ReceiveToIdle 接收到的字节数
     */
    void onRxEventFromIsr(uint16_t size) noexcept;

    /**
     * @brief 串口发送完成回调转发入口（ISR 上下文）
     */
    void onTxCompleteFromIsr() noexcept { tx_busy_ = false; }

  private:
    /**
     * @brief 组帧并启动 DMA 发送
     * @param type 帧类型
     * @param payload 负载指针，可为空
     * @param len 负载长度
     * @retval true 已启动发送
     * @retval false 发送忙或帧长超限
     */
    bool sendFrame(proto::MsgType type, const void* payload, uint8_t len) noexcept;

    /**
     * @brief 重新启动 ReceiveToIdle DMA 并关闭半传输中断
     */
    void restartRxDma() noexcept;

    UART_HandleTypeDef& huart_;                                     // 外部串口句柄
    uint8_t rx_dma_buf_[cfg::sys::kUartRxDmaSize]{};                // DMA 接收缓冲
    uint8_t tx_dma_buf_[cfg::sys::kUartTxBufSize]{};                // DMA 发送缓冲
    core::RingBuffer<uint8_t, cfg::sys::kUartRxRingCap> rx_ring_{}; // 无锁接收环形缓冲

    /**
     * @brief 流式帧解析状态
     */
    enum class ParseState : uint8_t { Sof0, Sof1, Type, Len, Seq, Payload, CrcL, CrcH };
    ParseState parse_state_ = ParseState::Sof0; // 当前解析状态
    uint8_t frame_buf_[32]{};                   // 待校验帧缓存
    uint8_t frame_type_    = 0U;                // 当前帧类型
    uint8_t frame_len_     = 0U;                // 当前帧负载长度
    uint8_t frame_seq_     = 0U;                // 当前帧序号
    uint8_t frame_pos_     = 0U;                // 负载接收位置
    uint16_t frame_crc_    = 0U;                // 当前帧 CRC

    uint8_t tx_seq_        = 0U;    // 发送序号
    volatile bool tx_busy_ = false; // DMA 发送忙标志
};

} // namespace drv


/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_UART_LINK_HPP
