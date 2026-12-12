/**
 *******************************************************************************
 * @file    bh1750_regs.hpp
 * @brief   BH1750FVI 指令集与测量参数常量（源自 BH1750FVI.pdf P5）
 *******************************************************************************
 * @attention
 *
 * 每条指令写入后必须产生 STOP 条件，否则器件不会锁存本次指令。
 *
 *******************************************************************************
 * @note
 *
 * 本文件仅包含编译期常量与零开销内联函数，可被任意模块安全包含。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */
/* Define to prevent recursive inclusion -----------------------------------------------------------------------------*/

#ifndef SENSOR_DEMO_BH1750_REGS_HPP
#define SENSOR_DEMO_BH1750_REGS_HPP

/*-------- 1. includes and imports -----------------------------------------------------------------------------------*/


/* I. interface */

/* II. OS */

/* III. middlewares */

/* IV. drivers */

/* V. standard lib */
#include <stdint.h>


/*-------- 2. data type ----------------------------------------------------------------------------------------------*/



namespace drv::bh1750::reg {

/**
 * @brief 7-bit I2C 地址（ADDR=L -> 0x23, ADDR=H -> 0x5C）
 */
constexpr uint8_t kAddrLow  = 0x23U;
constexpr uint8_t kAddrHigh = 0x5CU;

/**
 * @brief 器件工作指令集
 */
enum class Opcode : uint8_t {
    PowerDown    = 0x00U, // 断电（等待模式）
    PowerOn      = 0x01U, // 上电
    Reset        = 0x07U, // 复位数据寄存器（不清除 MTreg）
    ContHRes     = 0x10U, // 连续测量，1 lx 分辨率，典型 120 ms (最大 180 ms)，抑制 50/60 Hz 闪烁
    ContHRes2    = 0x11U, // 连续测量，0.5 lx 分辨率，典型 120 ms
    ContLRes     = 0x13U, // 连续测量，4 lx 分辨率，典型 16 ms
    OneTimeHRes  = 0x20U, // 单次测量，1 lx 分辨率（测量后自动转等待模式）
    OneTimeHRes2 = 0x21U, // 单次测量，0.5 lx 分辨率
    OneTimeLRes  = 0x23U, // 单次测量，4 lx 分辨率
};

/**
 * @brief MTreg 有效范围（手册 P6：31 最小，254 最大）
 */
constexpr uint8_t kMtregMin     = 31U;
constexpr uint8_t kMtregDefault = 69U;
constexpr uint8_t kMtregMax     = 254U;

/**
 * @brief 打包 MTreg 高 3 位指令（0b01000_MT[7:5]）
 * @param mtreg MTreg 原始值
 * @return 带有 0x40 指令前缀的字节
 */
constexpr uint8_t packMtregHigh(uint8_t mtreg) noexcept {
    return static_cast<uint8_t>(0x40U | ((mtreg >> 5U) & 0x07U));
}

/**
 * @brief 打包 MTreg 低 5 位指令（0b011_MT[4:0]）
 * @param mtreg MTreg 原始值
 * @return 带有 0x60 指令前缀的字节
 */
constexpr uint8_t packMtregLow(uint8_t mtreg) noexcept { return static_cast<uint8_t>(0x60U | (mtreg & 0x1FU)); }

} // namespace drv::bh1750::reg


/*-------- 3. interface ---------------------------------------------------------------------------------------------*/




/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_BH1750_REGS_HPP
