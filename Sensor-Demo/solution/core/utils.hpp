/**
 *******************************************************************************
 * @file    utils.hpp
 * @brief   通用工具：无锁环形缓冲、滑动平均滤波与 CRC-16 校验
 *******************************************************************************
 * @attention
 *
 * none
 *
 *******************************************************************************
 * @note
 *
 * 全部为头文件内联模板/函数，零堆分配，可安全用于裸机主循环。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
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

/**
 * @brief 零堆无锁单生产者/单消费者环形缓冲区
 * @tparam T 元素类型
 * @tparam N 容量，必须为 2 的幂且不小于 2
 */
template <typename T, size_t N> class RingBuffer {
    static_assert((N & (N - 1U)) == 0U && N >= 2U, "RingBuffer capacity must be power of 2");

  public:
    /**
     * @brief 压入单个元素
     * @param item 待入队元素
     * @retval true 入队成功
     * @retval false 缓冲区已满
     */
    bool push(const T& item) noexcept {
        const size_t next = (head_ + 1U) & (N - 1U);
        if (next == tail_) {
            return false;
        }
        buf_[head_] = item;
        head_       = next;
        return true;
    }

    /**
     * @brief 批量压入元素
     * @param data 数据指针
     * @param len 元素个数
     * @return 实际写入的个数
     */
    size_t pushBulk(const T* data, size_t len) noexcept {
        size_t written = 0U;
        for (; written < len; ++written) {
            if (!push(data[written])) {
                break;
            }
        }
        return written;
    }

    /**
     * @brief 弹出一个元素
     * @param out 出队元素
     * @retval true 出队成功
     * @retval false 缓冲区为空
     */
    bool pop(T& out) noexcept {
        if (tail_ == head_) {
            return false;
        }
        out   = buf_[tail_];
        tail_ = (tail_ + 1U) & (N - 1U);
        return true;
    }

    /**
     * @brief 查询当前可读元素个数
     * @return 元素个数
     */
    size_t available() const noexcept { return (head_ - tail_) & (N - 1U); }

    /**
     * @brief 清空缓冲区
     */
    void clear() noexcept { tail_ = head_; }

  private:
    T buf_[N]{};                // 元素存储区
    volatile size_t head_ = 0U; // 写入位置（生产者维护）
    volatile size_t tail_ = 0U; // 读取位置（消费者维护）
};

/**
 * @brief 固定窗口滑动平均滤波器（零堆分配）
 * @tparam T 数值类型
 * @tparam N 窗口长度
 */
template <typename T, size_t N> class MovingAvg {
    static_assert(N >= 1U, "MovingAvg window must be >= 1");

  public:
    /**
     * @brief 压入新样本并返回当前平均值
     * @param sample 新样本
     * @return 当前窗口平均值
     */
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

    /**
     * @brief 清空窗口与累加器
     */
    void reset() noexcept {
        sum_   = T{0};
        idx_   = 0U;
        count_ = 0U;
    }

    /**
     * @brief 查询窗口是否已有有效样本
     * @return true 表示至少压入过一个样本
     */
    bool ready() const noexcept { return count_ > 0U; }

  private:
    T buf_[N]{};          // 样本环形窗口
    T sum_        = T{0}; // 窗口累加和
    size_t idx_   = 0U;   // 下一写入位置
    size_t count_ = 0U;   // 有效样本数
};

/**
 * @brief 标准 CRC-16/CCITT-FALSE 校验
 * @param data 数据指针
 * @param len 字节数
 * @return CRC 值（poly 0x1021, init 0xFFFF）
 */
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
