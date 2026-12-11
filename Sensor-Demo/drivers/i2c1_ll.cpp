#include "drivers/i2c1_ll.hpp"
#include "config/board_pins.hpp"
#include "core/reg_io.hpp"
#include "stm32f1xx.h"

namespace drv {

namespace {
constexpr uint32_t kI2cTimeoutMs = 15U;
}

void I2c1Bus::init() noexcept {
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN | RCC_APB2ENR_AFIOEN;
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;
    recoverBus();
    configureHardware();
}

void I2c1Bus::recoverBus() noexcept {
    // 关闭 I2C1，将 PB6/PB7 切回通用开漏输出发送 9 个时钟脉冲释放可能卡死的从机
    I2C1->CR1 &= ~I2C_CR1_PE;

    // PB6, PB7: General purpose output open-drain 50 MHz (MODE=11, CNF=01 -> 0x7)
    GPIOB->CRL = (GPIOB->CRL & ~(0xFFUL << 24U)) | (0x77UL << 24U);
    GPIOB->BSRR = (1U << 6) | (1U << 7);
    core::reg::delayUs(10);

    for (uint8_t i = 0; i < 9U; ++i) {
        GPIOB->BRR = (1U << 6);
        core::reg::delayUs(5);
        GPIOB->BSRR = (1U << 6);
        core::reg::delayUs(5);
    }
    // 发送手动 STOP 条件 (SCL 高时 SDA 拉高)
    GPIOB->BRR = (1U << 7);
    core::reg::delayUs(5);
    GPIOB->BSRR = (1U << 6);
    core::reg::delayUs(5);
    GPIOB->BSRR = (1U << 7);
    core::reg::delayUs(5);

    // 切回复用开漏 50 MHz (MODE=11, CNF=11 -> 0xF)
    GPIOB->CRL = (GPIOB->CRL & ~(0xFFUL << 24U)) | (0xFFUL << 24U);
}

void I2c1Bus::configureHardware() noexcept {
    I2C1->CR1 = I2C_CR1_SWRST;
    core::reg::delayUs(5);
    I2C1->CR1 = 0U;

    const uint32_t pclk1_mhz = cfg::board::kApb1ClkHz / 1'000'000UL; // 36 MHz
    I2C1->CR2   = pclk1_mhz & I2C_CR2_FREQ_Msk;
    I2C1->CCR   = cfg::board::kApb1ClkHz / (2UL * cfg::board::kI2c1ClockHz); // 180 -> 100kHz
    I2C1->TRISE = pclk1_mhz + 1UL;
    I2C1->CR1   = I2C_CR1_PE | I2C_CR1_ACK;
}

bool I2c1Bus::waitFlag(volatile uint32_t* reg, uint32_t mask, bool set, uint32_t timeout_ms) noexcept {
    const uint32_t start = core::reg::nowMs();
    while (true) {
        const bool state = ((*reg) & mask) != 0U;
        if (state == set) {
            return true;
        }
        if ((I2C1->SR1 & (I2C_SR1_AF | I2C_SR1_BERR | I2C_SR1_ARLO)) != 0U) {
            I2C1->SR1 &= ~(I2C_SR1_AF | I2C_SR1_BERR | I2C_SR1_ARLO);
            I2C1->CR1 |= I2C_CR1_STOP;
            return false;
        }
        if ((core::reg::nowMs() - start) >= timeout_ms) {
            recoverBus();
            configureHardware();
            return false;
        }
    }
}

bool I2c1Bus::sendStartAndAddr(uint8_t addr8) noexcept {
    I2C1->CR1 &= ~I2C_CR1_POS;
    I2C1->CR1 |= I2C_CR1_ACK | I2C_CR1_START;
    if (!waitFlag(&I2C1->SR1, I2C_SR1_SB, true, kI2cTimeoutMs)) {
        return false;
    }
    I2C1->DR = addr8;
    if (!waitFlag(&I2C1->SR1, I2C_SR1_ADDR, true, kI2cTimeoutMs)) {
        return false;
    }
    return true;
}

bool I2c1Bus::writeRaw(uint8_t addr7, const uint8_t* data, size_t len) noexcept {
    if (!waitFlag(&I2C1->SR2, I2C_SR2_BUSY, false, kI2cTimeoutMs)) {
        return false;
    }
    if (!sendStartAndAddr(static_cast<uint8_t>(addr7 << 1U))) {
        return false;
    }
    (void)I2C1->SR1;
    (void)I2C1->SR2;

    for (size_t i = 0; i < len; ++i) {
        if (!waitFlag(&I2C1->SR1, I2C_SR1_TXE, true, kI2cTimeoutMs)) {
            return false;
        }
        I2C1->DR = data[i];
    }
    if (!waitFlag(&I2C1->SR1, I2C_SR1_BTF, true, kI2cTimeoutMs)) {
        return false;
    }
    I2C1->CR1 |= I2C_CR1_STOP;
    return true;
}

bool I2c1Bus::readRaw(uint8_t addr7, uint8_t* data, size_t len) noexcept {
    if (len == 0U) {
        return true;
    }
    if (!waitFlag(&I2C1->SR2, I2C_SR2_BUSY, false, kI2cTimeoutMs)) {
        return false;
    }
    if (!sendStartAndAddr(static_cast<uint8_t>((addr7 << 1U) | 1U))) {
        return false;
    }

    if (len == 1U) {
        I2C1->CR1 &= ~I2C_CR1_ACK;
        (void)I2C1->SR1;
        (void)I2C1->SR2;
        I2C1->CR1 |= I2C_CR1_STOP;
        if (!waitFlag(&I2C1->SR1, I2C_SR1_RXNE, true, kI2cTimeoutMs)) {
            return false;
        }
        data[0] = static_cast<uint8_t>(I2C1->DR);
        return true;
    }

    if (len == 2U) {
        // RM0008 / AN2824 标准 2 字节读取序列
        I2C1->CR1 |= I2C_CR1_POS;
        (void)I2C1->SR1;
        (void)I2C1->SR2;
        I2C1->CR1 &= ~I2C_CR1_ACK;
        if (!waitFlag(&I2C1->SR1, I2C_SR1_BTF, true, kI2cTimeoutMs)) {
            return false;
        }
        I2C1->CR1 |= I2C_CR1_STOP;
        data[0] = static_cast<uint8_t>(I2C1->DR);
        data[1] = static_cast<uint8_t>(I2C1->DR);
        I2C1->CR1 &= ~I2C_CR1_POS;
        return true;
    }

    // N >= 3 字节连续读
    (void)I2C1->SR1;
    (void)I2C1->SR2;
    size_t idx = 0U;
    while ((len - idx) > 3U) {
        if (!waitFlag(&I2C1->SR1, I2C_SR1_RXNE, true, kI2cTimeoutMs)) {
            return false;
        }
        data[idx++] = static_cast<uint8_t>(I2C1->DR);
    }
    if (!waitFlag(&I2C1->SR1, I2C_SR1_BTF, true, kI2cTimeoutMs)) {
        return false;
    }
    I2C1->CR1 &= ~I2C_CR1_ACK;
    data[idx++] = static_cast<uint8_t>(I2C1->DR);
    if (!waitFlag(&I2C1->SR1, I2C_SR1_BTF, true, kI2cTimeoutMs)) {
        return false;
    }
    I2C1->CR1 |= I2C_CR1_STOP;
    data[idx++] = static_cast<uint8_t>(I2C1->DR);
    data[idx]   = static_cast<uint8_t>(I2C1->DR);
    return true;
}

bool I2c1Bus::writeReg(uint8_t addr7, uint8_t reg, uint8_t val) noexcept {
    const uint8_t buf[2] = { reg, val };
    return writeRaw(addr7, buf, 2U);
}

bool I2c1Bus::readRegs(uint8_t addr7, uint8_t start_reg, uint8_t* data, size_t len) noexcept {
    if (!writeRaw(addr7, &start_reg, 1U)) {
        return false;
    }
    return readRaw(addr7, data, len);
}

} // namespace drv
