#pragma once

#include <stdint.h>
#include "drivers/i2c1_ll.hpp"
#include "drivers/bh1750_regs.hpp"

namespace drv {

class Bh1750 {
public:
    struct Config {
        uint8_t              addr7 = bh1750::reg::kAddrLow;
        bh1750::reg::Opcode  mode  = bh1750::reg::Opcode::ContHRes;
        uint8_t              mtreg = bh1750::reg::kMtregDefault;
    };

    explicit Bh1750(I2c1Bus& bus) noexcept : bus_(bus) {}

    bool init(const Config& cfg) noexcept;
    bool setMtreg(uint8_t mtreg) noexcept;
    bool readLux(float& out_lux) noexcept;
    bool isOnline() const noexcept { return online_; }

private:
    bool writeOpcode(uint8_t op) noexcept;

    I2c1Bus& bus_;
    Config   cfg_{};
    bool     online_ = false;
};

} // namespace drv
