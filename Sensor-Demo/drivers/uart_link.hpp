#pragma once

#include <stdint.h>
#include <stddef.h>
#include "usart.h"
#include "core/types.hpp"
#include "core/utils.hpp"
#include "config/sys_params.hpp"

namespace drv {

// 紧凑二进制帧协议常量：SOF(2B) + TYPE(1B) + LEN(1B) + SEQ(1B) + PAYLOAD(N) + CRC16(2B)
namespace proto {
constexpr uint8_t kSof0 = 0xAAU;
constexpr uint8_t kSof1 = 0x55U;

enum class MsgType : uint8_t {
    Telemetry      = 0x01U, // 下位机 -> 上位机
    SetThresholds  = 0x02U, // 上位机 -> 下位机
    Ack            = 0x82U, // 下位机 -> 上位机 应答
};

struct __attribute__((packed)) TelemetryPayload {
    int16_t  temp_c_x100;     // 0.01 °C
    int16_t  bmp_temp_x100;   // 0.01 °C
    uint16_t humi_x100;       // 0.01 %RH
    uint32_t lux_x10;         // 0.1 lx
    uint32_t pressure_pa;     // Pa
    int16_t  dew_point_x100;  // 0.01 °C
    int16_t  altitude_m;      // m
    uint8_t  comfort;
    uint8_t  alarm_bits;
    uint8_t  online_bits;
    uint8_t  reserved;
};
static_assert(sizeof(TelemetryPayload) == 22U, "Unexpected TelemetryPayload size");

struct __attribute__((packed)) ThresholdPayload {
    int16_t  temp_max_x100;
    int16_t  temp_min_x100;
    uint16_t humi_max_x100;
    uint32_t lux_max;
    uint32_t p0_pa;
    uint8_t  flags;           // bit0: auto_backlight
    uint8_t  reserved;
};
static_assert(sizeof(ThresholdPayload) == 16U, "Unexpected ThresholdPayload size");
} // namespace proto

// 基于 HAL USART1 DMA + ReceiveToIdle 的二进制双向通信类
class UartLink {
public:
    explicit UartLink(UART_HandleTypeDef& huart) noexcept : huart_(huart) {}

    void init() noexcept;
    bool sendTelemetry(const core::EnvData& data) noexcept;
    bool pollThresholdUpdate(core::ThresholdConfig& out_cfg) noexcept;

    void onRxEventFromIsr(uint16_t size) noexcept;
    void onTxCompleteFromIsr() noexcept { tx_busy_ = false; }

private:
    bool sendFrame(proto::MsgType type, const void* payload, uint8_t len) noexcept;
    void restartRxDma() noexcept;

    UART_HandleTypeDef&                        huart_;
    uint8_t                                    rx_dma_buf_[cfg::sys::kUartRxDmaSize]{};
    uint8_t                                    tx_dma_buf_[cfg::sys::kUartTxBufSize]{};
    core::RingBuffer<uint8_t, cfg::sys::kUartRxRingCap> rx_ring_{};

    // 流式二进制解包状态机
    enum class ParseState : uint8_t { Sof0, Sof1, Type, Len, Seq, Payload, CrcL, CrcH };
    ParseState parse_state_ = ParseState::Sof0;
    uint8_t    frame_buf_[32]{};
    uint8_t    frame_type_  = 0U;
    uint8_t    frame_len_   = 0U;
    uint8_t    frame_seq_   = 0U;
    uint8_t    frame_pos_   = 0U;
    uint16_t   frame_crc_   = 0U;

    uint8_t       tx_seq_  = 0U;
    volatile bool tx_busy_ = false;
};

} // namespace drv
