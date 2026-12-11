#pragma once

#include <stdint.h>
#include "drivers/i2c1_ll.hpp"
#include "drivers/bmp280_regs.hpp"

namespace drv {

class Bmp280 {
public:
    struct Config {
        uint8_t              addr7   = bmp280::reg::kAddrSdoLow;
        bmp280::reg::Oversampling osrs_t  = bmp280::reg::Oversampling::X2;
        bmp280::reg::Oversampling osrs_p  = bmp280::reg::Oversampling::X16;
        bmp280::reg::PowerMode    mode    = bmp280::reg::PowerMode::Normal;
        bmp280::reg::IirFilter    filter  = bmp280::reg::IirFilter::X16;
        bmp280::reg::StandbyTime  standby = bmp280::reg::StandbyTime::Ms250;
    };

    struct Reading {
        float pressure_hpa = 1013.25f;
        float temp_c       = 0.0f;
    };

    explicit Bmp280(I2c1Bus& bus) noexcept : bus_(bus) {}

    bool init(const Config& cfg) noexcept;
    bool softReset() noexcept;
    bool read(Reading& out) noexcept;
    bool isOnline() const noexcept { return online_; }

private:
    struct CalibData {
        uint16_t dig_T1;
        int16_t  dig_T2;
        int16_t  dig_T3;
        uint16_t dig_P1;
        int16_t  dig_P2;
        int16_t  dig_P3;
        int16_t  dig_P4;
        int16_t  dig_P5;
        int16_t  dig_P6;
        int16_t  dig_P7;
        int16_t  dig_P8;
        int16_t  dig_P9;
    };

    int32_t  compensateTempInt32(int32_t adc_T) noexcept;
    uint32_t compensatePressInt64(int32_t adc_P) const noexcept;

    I2c1Bus&  bus_;
    Config    cfg_{};
    CalibData calib_{};
    int32_t   t_fine_ = 0;
    bool      online_ = false;
};

} // namespace drv
