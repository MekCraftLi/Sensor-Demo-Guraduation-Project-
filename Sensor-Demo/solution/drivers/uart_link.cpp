#include "drivers/uart_link.hpp"
#include <string.h>

namespace drv {

namespace {
UartLink* g_uart_link = nullptr;

inline int16_t clampI16(float v) noexcept {
    if (v > 32767.0f) return 32767;
    if (v < -32768.0f) return -32768;
    return static_cast<int16_t>(v >= 0.0f ? (v + 0.5f) : (v - 0.5f));
}
}

void UartLink::init() noexcept {
    g_uart_link  = this;
    tx_busy_     = false;
    parse_state_ = ParseState::Sof0;
    rx_ring_.clear();
    restartRxDma();
}

void UartLink::restartRxDma() noexcept {
    HAL_UARTEx_ReceiveToIdle_DMA(&huart_, rx_dma_buf_, sizeof(rx_dma_buf_));
    // 关闭 DMA 半传输中断，只在 IDLE 或满缓冲时触发回调
    if (huart_.hdmarx != nullptr) {
        __HAL_DMA_DISABLE_IT(huart_.hdmarx, DMA_IT_HT);
    }
}

void UartLink::onRxEventFromIsr(uint16_t size) noexcept {
    if (size > 0U && size <= sizeof(rx_dma_buf_)) {
        rx_ring_.pushBulk(rx_dma_buf_, size);
    }
    restartRxDma();
}

bool UartLink::sendFrame(proto::MsgType type, const void* payload, uint8_t len) noexcept {
    if (tx_busy_ || (static_cast<size_t>(len) + 7U) > sizeof(tx_dma_buf_)) {
        return false;
    }

    tx_dma_buf_[0] = proto::kSof0;
    tx_dma_buf_[1] = proto::kSof1;
    tx_dma_buf_[2] = static_cast<uint8_t>(type);
    tx_dma_buf_[3] = len;
    tx_dma_buf_[4] = tx_seq_++;
    if (len > 0U && payload != nullptr) {
        memcpy(&tx_dma_buf_[5], payload, len);
    }

    // CRC16 覆盖 TYPE + LEN + SEQ + PAYLOAD
    const uint16_t crc = core::crc16Ccitt(&tx_dma_buf_[2], static_cast<size_t>(len) + 3U);
    tx_dma_buf_[5U + len] = static_cast<uint8_t>(crc & 0xFFU);
    tx_dma_buf_[6U + len] = static_cast<uint8_t>((crc >> 8U) & 0xFFU);

    tx_busy_ = true;
    if (HAL_UART_Transmit_DMA(&huart_, tx_dma_buf_, static_cast<uint16_t>(len + 7U)) != HAL_OK) {
        tx_busy_ = false;
        return false;
    }
    return true;
}

bool UartLink::sendTelemetry(const core::EnvData& d) noexcept {
    proto::TelemetryPayload p{};
    p.temp_c_x100    = clampI16(d.temp_c * 100.0f);
    p.bmp_temp_x100  = clampI16(d.bmp_temp_c * 100.0f);
    p.humi_x100      = static_cast<uint16_t>(d.humi_rh < 0.0f ? 0.0f : (d.humi_rh * 100.0f + 0.5f));
    p.lux_x10        = static_cast<uint32_t>(d.lux < 0.0f ? 0.0f : (d.lux * 10.0f + 0.5f));
    p.pressure_pa    = static_cast<uint32_t>(d.pressure_hpa < 0.0f ? 0.0f : (d.pressure_hpa * 100.0f + 0.5f));
    p.dew_point_x100 = clampI16(d.dew_point_c * 100.0f);
    p.altitude_m     = d.altitude_m;
    p.comfort        = static_cast<uint8_t>(d.comfort);
    p.alarm_bits     = d.alarm_bits;
    p.online_bits    = d.online_bits;
    p.reserved       = 0U;

    return sendFrame(proto::MsgType::Telemetry, &p, sizeof(p));
}

bool UartLink::pollThresholdUpdate(core::ThresholdConfig& out_cfg) noexcept {
    uint8_t b = 0U;
    while (rx_ring_.pop(b)) {
        switch (parse_state_) {
        case ParseState::Sof0:
            if (b == proto::kSof0) parse_state_ = ParseState::Sof1;
            break;
        case ParseState::Sof1:
            if (b == proto::kSof1) parse_state_ = ParseState::Type;
            else parse_state_ = (b == proto::kSof0) ? ParseState::Sof1 : ParseState::Sof0;
            break;
        case ParseState::Type:
            frame_type_  = b;
            frame_buf_[0] = b;
            parse_state_ = ParseState::Len;
            break;
        case ParseState::Len:
            frame_len_   = b;
            frame_buf_[1] = b;
            if (frame_len_ > 24U) {
                parse_state_ = ParseState::Sof0;
            } else {
                parse_state_ = ParseState::Seq;
            }
            break;
        case ParseState::Seq:
            frame_seq_   = b;
            frame_buf_[2] = b;
            frame_pos_   = 0U;
            parse_state_ = (frame_len_ == 0U) ? ParseState::CrcL : ParseState::Payload;
            break;
        case ParseState::Payload:
            frame_buf_[3U + frame_pos_++] = b;
            if (frame_pos_ >= frame_len_) {
                parse_state_ = ParseState::CrcL;
            }
            break;
        case ParseState::CrcL:
            frame_crc_   = b;
            parse_state_ = ParseState::CrcH;
            break;
        case ParseState::CrcH: {
            frame_crc_ |= static_cast<uint16_t>(b) << 8U;
            parse_state_ = ParseState::Sof0;

            const uint16_t calc = core::crc16Ccitt(frame_buf_, static_cast<size_t>(frame_len_) + 3U);
            if (calc == frame_crc_ &&
                frame_type_ == static_cast<uint8_t>(proto::MsgType::SetThresholds) &&
                frame_len_ == sizeof(proto::ThresholdPayload)) {
                proto::ThresholdPayload tp{};
                memcpy(&tp, &frame_buf_[3], sizeof(tp));
                out_cfg.temp_max_c     = static_cast<float>(tp.temp_max_x100) * 0.01f;
                out_cfg.temp_min_c     = static_cast<float>(tp.temp_min_x100) * 0.01f;
                out_cfg.humi_max_rh    = static_cast<float>(tp.humi_max_x100) * 0.01f;
                out_cfg.lux_max        = static_cast<float>(tp.lux_max);
                out_cfg.p0_hpa         = static_cast<float>(tp.p0_pa) * 0.01f;
                out_cfg.auto_backlight = (tp.flags & 0x01U) != 0U;
                const uint8_t ack[2] = { frame_seq_, 0x00U };
                (void)sendFrame(proto::MsgType::Ack, ack, sizeof(ack));
                return true;
            }
            break;
        }
        }
    }
    return false;
}

} // namespace drv

extern "C" void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef* huart, uint16_t Size) {
    if (huart == &huart1 && drv::g_uart_link != nullptr) {
        drv::g_uart_link->onRxEventFromIsr(Size);
    }
}

extern "C" void HAL_UART_TxCpltCallback(UART_HandleTypeDef* huart) {
    if (huart == &huart1 && drv::g_uart_link != nullptr) {
        drv::g_uart_link->onTxCompleteFromIsr();
    }
}
