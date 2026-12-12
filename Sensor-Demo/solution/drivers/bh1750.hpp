/**
 *******************************************************************************
 * @file    bh1750.hpp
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
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */
/* Define to prevent recursive inclusion -----------------------------------------------------------------------------*/

#ifndef SENSOR_DEMO_BH1750_HPP
#define SENSOR_DEMO_BH1750_HPP

/*-------- 1. includes and imports -----------------------------------------------------------------------------------*/


/* I. interface */

/* II. OS */

/* III. middlewares */

/* IV. drivers */
#include "drivers/i2c_bus.hpp"
#include "drivers/bh1750_regs.hpp"
/* V. standard lib */
#include <stdint.h>


/*-------- 2. data type ----------------------------------------------------------------------------------------------*/




/*-------- 3. interface ---------------------------------------------------------------------------------------------*/



namespace drv {

class Bh1750 {
public:
    struct Config {
        uint8_t              addr7 = bh1750::reg::kAddrLow;
        bh1750::reg::Opcode  mode  = bh1750::reg::Opcode::ContHRes;
        uint8_t              mtreg = bh1750::reg::kMtregDefault;
    };

    explicit Bh1750(I2cBus& bus) noexcept : bus_(bus) {}

    bool init(const Config& cfg) noexcept;
    bool setMtreg(uint8_t mtreg) noexcept;
    bool readLux(float& out_lux) noexcept;
    bool isOnline() const noexcept { return online_; }

private:
    bool writeOpcode(uint8_t op) noexcept;

    I2cBus&  bus_;
    Config   cfg_{};
    bool     online_ = false;
};

} // namespace drv


/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_BH1750_HPP
