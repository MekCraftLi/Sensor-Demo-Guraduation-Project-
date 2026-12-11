#pragma once

#include <stdint.h>
#include <stddef.h>

namespace drv {

// 极简 I2C1 寄存器驱动（PB6=SCL, PB7=SDA, 100 kHz, 带超时与 9 脉冲总线恢复）
class I2c1Bus {
public:
    void init() noexcept;
    void recoverBus() noexcept;

    bool writeRaw(uint8_t addr7, const uint8_t* data, size_t len) noexcept;
    bool readRaw(uint8_t addr7, uint8_t* data, size_t len) noexcept;
    bool writeReg(uint8_t addr7, uint8_t reg, uint8_t val) noexcept;
    bool readRegs(uint8_t addr7, uint8_t start_reg, uint8_t* data, size_t len) noexcept;

private:
    bool waitFlag(volatile uint32_t* reg, uint32_t mask, bool set, uint32_t timeout_ms) noexcept;
    bool sendStartAndAddr(uint8_t addr8) noexcept;
    void configureHardware() noexcept;
};

} // namespace drv
