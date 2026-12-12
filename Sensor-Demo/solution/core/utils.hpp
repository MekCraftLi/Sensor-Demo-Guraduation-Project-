/**
 *******************************************************************************
 * @file    utils.hpp
 * @brief   简要描述
 *******************************************************************************
 * @attention
 *
 * none
 *
 *******************************************************************************
 * @note
 *
 * none
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/12
 * @version 1.0
 *******************************************************************************
 */
/* Define to prevent recursive inclusion -----------------------------------------------------------------------------*/

#ifndef SENSOR_DEMO_UTILS_HPP
#define SENSOR_DEMO_UTILS_HPP

/*-------- 1. includes and imports -----------------------------------------------------------------------------------*/


/* I. interface */

/* II. OS */

/* III. middlewares */

/* IV. drivers */

/* V. standard lib */

#include <stddef.h>
#include <stdint.h>

/*-------- 2. data type ----------------------------------------------------------------------------------------------*/




/*-------- 3. interface ---------------------------------------------------------------------------------------------*/


namespace core {

// 零堆无锁单生产者/单消费者环形缓冲区（N 必须为 2 的幂）
template <typename T, size_t N> class RingBuffer {
    static_assert((N & (N - 1U)) == 0U && N >= 2U, "RingBuffer capacity must be power of 2");

  public:
    bool push(const T& item) noexcept {
        const size_t next = (head_ + 1U) & (N - 1U);
        if (next == tail_) {
            return false;
        }
        buf_[head_] = item;
        head_       = next;
        return true;
    }

    size_t pushBulk(const T* data, size_t len) noexcept {
        size_t written = 0U;
        for (; written < len; ++written) {
            if (!push(data[written])) {
                break;
            }
        }
        return written;
    }

    bool pop(T& out) noexcept {
        if (tail_ == head_) {
            return false;
        }
        out   = buf_[tail_];
        tail_ = (tail_ + 1U) & (N - 1U);
        return true;
    }

    size_t available() const noexcept { return (head_ - tail_) & (N - 1U); }

    void clear() noexcept { tail_ = head_; }

  private:
    T buf_[N]{};
    volatile size_t head_ = 0U;
    volatile size_t tail_ = 0U;
};

// 固定窗口滑动平均滤波器（零堆分配）
template <typename T, size_t N> class MovingAvg {
    static_assert(N >= 1U, "MovingAvg window must be >= 1");

  public:
    T push(T sample) noexcept {
        if (count_ < N) {
            buf_[idx_] = sample;
            sum_ += sample;
            ++count_;
        } else {
            sum_ -= buf_[idx_];
            buf_[idx_] = sample;
            sum_ += sample;
        }
        idx_ = (idx_ + 1U) % N;
        return static_cast<T>(sum_ / static_cast<T>(count_));
    }

    void reset() noexcept {
        sum_   = T{0};
        idx_   = 0U;
        count_ = 0U;
    }

    bool ready() const noexcept { return count_ > 0U; }

  private:
    T buf_[N]{};
    T sum_        = T{0};
    size_t idx_   = 0U;
    size_t count_ = 0U;
};

// 标准 CRC-16/CCITT-FALSE (poly 0x1021, init 0xFFFF) 用于二进制通信校验
inline uint16_t crc16Ccitt(const uint8_t* data, size_t len) noexcept {
    uint16_t crc = 0xFFFFU;
    for (size_t i = 0; i < len; ++i) {
        crc ^= static_cast<uint16_t>(data[i]) << 8U;
        for (uint8_t b = 0; b < 8U; ++b) {
            if (crc & 0x8000U) {
                crc = static_cast<uint16_t>((crc << 1U) ^ 0x1021U);
            } else {
                crc = static_cast<uint16_t>(crc << 1U);
            }
        }
    }
    return crc;
}

} // namespace core



/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_UTILS_HPP
