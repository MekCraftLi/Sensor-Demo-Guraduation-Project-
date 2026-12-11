#pragma once

#include <stdint.h>
#include <stddef.h>

namespace drv {

// 纯 HAL GPIO 开漏 I2C 总线（PB6=SCL, PB7=SDA, ~100 kHz, 无需依赖未生成的 hal_i2c.c）
class I2cBus {
public:
    void init() noexcept;
    void recoverBus() noexcept;

    bool writeRaw(uint8_t addr7, const uint8_t* data, size_t len) noexcept;
    bool readRaw(uint8_t addr7, uint8_t* data, size_t len) noexcept;
    bool writeReg(uint8_t addr7, uint8_t reg, uint8_t val) noexcept;
    bool readRegs(uint8_t addr7, uint8_t start_reg, uint8_t* data, size_t len) noexcept;

private:
    void    scl(bool high) noexcept;
    void    sda(bool high) noexcept;
    bool    readSda() const noexcept;
    void    startCond() noexcept;
    void    stopCond() noexcept;
    bool    writeByte(uint8_t byte) noexcept;
    uint8_t readByte(bool send_ack) noexcept;
};

} // namespace drv
