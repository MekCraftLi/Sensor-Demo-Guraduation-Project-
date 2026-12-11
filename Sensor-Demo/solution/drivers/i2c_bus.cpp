#include "drivers/i2c_bus.hpp"
#include "config/board_pins.hpp"
#include "core/hal_io.hpp"

namespace drv {

namespace {
constexpr uint32_t kHalfPeriodUs = 5U; // ~100 kHz
}

void I2cBus::scl(bool high) noexcept {
    core::hal::writePin(cfg::board::kI2cPort, cfg::board::kI2cSclPin, high);
}

void I2cBus::sda(bool high) noexcept {
    core::hal::writePin(cfg::board::kI2cPort, cfg::board::kI2cSdaPin, high);
}

bool I2cBus::readSda() const noexcept {
    return core::hal::readPin(cfg::board::kI2cPort, cfg::board::kI2cSdaPin);
}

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

void I2cBus::startCond() noexcept {
    sda(true);
    scl(true);
    core::hal::delayUs(kHalfPeriodUs);
    sda(false);
    core::hal::delayUs(kHalfPeriodUs);
    scl(false);
    core::hal::delayUs(kHalfPeriodUs);
}

void I2cBus::stopCond() noexcept {
    sda(false);
    core::hal::delayUs(kHalfPeriodUs);
    scl(true);
    core::hal::delayUs(kHalfPeriodUs);
    sda(true);
    core::hal::delayUs(kHalfPeriodUs);
}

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

bool I2cBus::writeReg(uint8_t addr7, uint8_t reg, uint8_t val) noexcept {
    const uint8_t buf[2] = { reg, val };
    return writeRaw(addr7, buf, 2U);
}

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
