/**
 *******************************************************************************
 * @file    i2c_bus.cpp
 * @brief   软件 I2C 主机实现：GPIO 位翻转时序、ACK 采样与总线恢复
 *******************************************************************************
 * @attention
 *
 * none
 *
 *******************************************************************************
 * @note
 *
 * 半周期固定为 5 us，对应约 100 kHz 标准速率；时序精度依赖 TIM6 微秒计时。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */


/* ------- define ----------------------------------------------------------------------------------------------------*/




/* ------- include ---------------------------------------------------------------------------------------------------*/

#include "drivers/i2c_bus.hpp"
#include "config/board_pins.hpp"
#include "core/hal_io.hpp"




/* ------- class prototypes-------------------------------------------------------------------------------------------*/





/* ------- macro -----------------------------------------------------------------------------------------------------*/





/* ------- variables -------------------------------------------------------------------------------------------------*/



namespace drv {

namespace {
constexpr uint32_t kHalfPeriodUs = 5U; // ~100 kHz
}

} // namespace drv


/* ------- function implement ----------------------------------------------------------------------------------------*/


namespace drv {

/**
 * @brief 驱动 SCL 电平
 * @param high 是否输出高电平
 */
void I2cBus::scl(bool high) noexcept { core::hal::writePin(cfg::board::kI2cPort, cfg::board::kI2cSclPin, high); }

/**
 * @brief 驱动 SDA 电平
 * @param high 是否输出高电平
 */
void I2cBus::sda(bool high) noexcept { core::hal::writePin(cfg::board::kI2cPort, cfg::board::kI2cSdaPin, high); }

/**
 * @brief 采样 SDA 当前电平
 * @return true 表示 SDA 为高
 */
bool I2cBus::readSda() const noexcept { return core::hal::readPin(cfg::board::kI2cPort, cfg::board::kI2cSdaPin); }

/**
 * @brief 配置 GPIO 并恢复总线空闲状态
 */
void I2cBus::init() noexcept {
    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitTypeDef gpio{};
    gpio.Pin   = cfg::board::kI2cSclPin | cfg::board::kI2cSdaPin;
    gpio.Mode  = GPIO_MODE_OUTPUT_OD;
    gpio.Pull  = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(cfg::board::kI2cPort, &gpio);

    scl(true);
    sda(true);
    recoverBus();
}

/**
 * @brief 发送 9 个时钟脉冲并产生 STOP，解除从机总线死锁
 */
void I2cBus::recoverBus() noexcept {
    sda(true);
    scl(true);
    core::hal::delayUs(kHalfPeriodUs);
    for (uint8_t i = 0U; i < 9U; ++i) {
        scl(false);
        core::hal::delayUs(kHalfPeriodUs);
        scl(true);
        core::hal::delayUs(kHalfPeriodUs);
    }
    stopCond();
}

/**
 * @brief 产生 I2C START 条件
 */
void I2cBus::startCond() noexcept {
    sda(true);
    scl(true);
    core::hal::delayUs(kHalfPeriodUs);
    sda(false);
    core::hal::delayUs(kHalfPeriodUs);
    scl(false);
    core::hal::delayUs(kHalfPeriodUs);
}

/**
 * @brief 产生 I2C STOP 条件
 */
void I2cBus::stopCond() noexcept {
    sda(false);
    core::hal::delayUs(kHalfPeriodUs);
    scl(true);
    core::hal::delayUs(kHalfPeriodUs);
    sda(true);
    core::hal::delayUs(kHalfPeriodUs);
}

/**
 * @brief 发送一个字节并读取 ACK
 * @param byte 待发送字节（MSB 优先）
 * @return 从机是否返回 ACK
 */
bool I2cBus::writeByte(uint8_t byte) noexcept {
    for (uint8_t bit = 0x80U; bit != 0U; bit >>= 1U) {
        sda((byte & bit) != 0U);
        core::hal::delayUs(kHalfPeriodUs);
        scl(true);
        core::hal::delayUs(kHalfPeriodUs);
        scl(false);
    }
    // 释放 SDA 读取 ACK (低电平有效)
    sda(true);
    core::hal::delayUs(kHalfPeriodUs);
    scl(true);
    core::hal::delayUs(kHalfPeriodUs);
    const bool ack = !readSda();
    scl(false);
    core::hal::delayUs(kHalfPeriodUs);
    return ack;
}

/**
 * @brief 接收一个字节并发送 ACK/NACK
 * @param send_ack true 发送 ACK，false 发送 NACK
 * @return 接收到的字节（MSB 优先）
 */
uint8_t I2cBus::readByte(bool send_ack) noexcept {
    uint8_t val = 0U;
    sda(true);
    for (uint8_t i = 0U; i < 8U; ++i) {
        val <<= 1U;
        core::hal::delayUs(kHalfPeriodUs);
        scl(true);
        core::hal::delayUs(kHalfPeriodUs);
        if (readSda()) {
            val |= 1U;
        }
        scl(false);
    }
    // 主机输出 ACK (0) 或 NACK (1)
    sda(!send_ack);
    core::hal::delayUs(kHalfPeriodUs);
    scl(true);
    core::hal::delayUs(kHalfPeriodUs);
    scl(false);
    sda(true);
    core::hal::delayUs(kHalfPeriodUs);
    return val;
}

/**
 * @brief 向从机连续写入原始字节
 * @param addr7 7-bit 从机地址
 * @param data 待写数据
 * @param len 数据长度
 * @return 是否全部应答成功
 */
bool I2cBus::writeRaw(uint8_t addr7, const uint8_t* data, size_t len) noexcept {
    startCond();
    if (!writeByte(static_cast<uint8_t>(addr7 << 1U))) {
        stopCond();
        return false;
    }
    for (size_t i = 0U; i < len; ++i) {
        if (!writeByte(data[i])) {
            stopCond();
            return false;
        }
    }
    stopCond();
    return true;
}

/**
 * @brief 从从机连续读取原始字节
 * @param addr7 7-bit 从机地址
 * @param data 接收缓冲
 * @param len 读取长度
 * @return 是否读取完成
 */
bool I2cBus::readRaw(uint8_t addr7, uint8_t* data, size_t len) noexcept {
    if (len == 0U) {
        return true;
    }
    startCond();
    if (!writeByte(static_cast<uint8_t>((addr7 << 1U) | 1U))) {
        stopCond();
        return false;
    }
    for (size_t i = 0U; i < len; ++i) {
        data[i] = readByte((i + 1U) < len);
    }
    stopCond();
    return true;
}

/**
 * @brief 写入单个寄存器
 * @param addr7 7-bit 从机地址
 * @param reg 寄存器地址
 * @param val 写入值
 * @return 是否写入成功
 */
bool I2cBus::writeReg(uint8_t addr7, uint8_t reg, uint8_t val) noexcept {
    const uint8_t buf[2] = {reg, val};
    return writeRaw(addr7, buf, 2U);
}

/**
 * @brief 从指定寄存器起始地址连续读取（Repeated START）
 * @param addr7 7-bit 从机地址
 * @param start_reg 起始寄存器地址
 * @param data 接收缓冲
 * @param len 读取长度
 * @return 是否读取成功
 */
bool I2cBus::readRegs(uint8_t addr7, uint8_t start_reg, uint8_t* data, size_t len) noexcept {
    if (len == 0U) {
        return true;
    }
    startCond();
    if (!writeByte(static_cast<uint8_t>(addr7 << 1U)) || !writeByte(start_reg)) {
        stopCond();
        return false;
    }
    // Repeated START 读取寄存器数据
    startCond();
    if (!writeByte(static_cast<uint8_t>((addr7 << 1U) | 1U))) {
        stopCond();
        return false;
    }
    for (size_t i = 0U; i < len; ++i) {
        data[i] = readByte((i + 1U) < len);
    }
    stopCond();
    return true;
}

} // namespace drv
