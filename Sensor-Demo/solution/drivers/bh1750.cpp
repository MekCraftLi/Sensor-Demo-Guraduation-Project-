/**
 *******************************************************************************
 * @file    bh1750.cpp
 * @brief   BH1750FVI 光照传感器驱动实现：指令封装与照度换算
 *******************************************************************************
 * @attention
 *
 * none
 *
 *******************************************************************************
 * @note
 *
 * 照度换算系数按手册 P6 的 1.2 lx/count 基准，并按 MTreg 与量程比例修正。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */


/* ------- define ----------------------------------------------------------------------------------------------------*/




/* ------- include ---------------------------------------------------------------------------------------------------*/

#include "drivers/bh1750.hpp"




/* ------- class prototypes-------------------------------------------------------------------------------------------*/





/* ------- macro -----------------------------------------------------------------------------------------------------*/





/* ------- variables -------------------------------------------------------------------------------------------------*/





/* ------- function implement ----------------------------------------------------------------------------------------*/


namespace drv {

/**
 * @brief 写入单字节指令
 * @param op 指令码
 * @return 总线写入结果
 */
bool Bh1750::writeOpcode(uint8_t op) noexcept { return bus_.writeRaw(cfg_.addr7, &op, 1U); }

/**
 * @brief 完成传感器上电与测量模式配置
 * @param cfg 初始化参数
 * @return 是否初始化成功
 */
bool Bh1750::init(const Config& cfg) noexcept {
    cfg_    = cfg;
    online_ = false;

    if (!writeOpcode(static_cast<uint8_t>(bh1750::reg::Opcode::PowerOn))) {
        return false;
    }
    if (cfg_.mtreg != bh1750::reg::kMtregDefault) {
        if (!setMtreg(cfg_.mtreg)) {
            return false;
        }
    }
    if (!writeOpcode(static_cast<uint8_t>(cfg_.mode))) {
        return false;
    }

    online_ = true;
    return true;
}

/**
 * @brief 设置测量时间寄存器（灵敏度调节）
 * @param mtreg MTreg 值，越界时钳位
 * @return 是否写入成功
 */
bool Bh1750::setMtreg(uint8_t mtreg) noexcept {
    if (mtreg < bh1750::reg::kMtregMin)
        mtreg = bh1750::reg::kMtregMin;
    if (mtreg > bh1750::reg::kMtregMax)
        mtreg = bh1750::reg::kMtregMax;
    cfg_.mtreg = mtreg;
    return writeOpcode(bh1750::reg::packMtregHigh(mtreg)) && writeOpcode(bh1750::reg::packMtregLow(mtreg));
}

/**
 * @brief 读取一次照度值
 * @param out_lux 输出照度（lx）
 * @return 是否读取成功
 */
bool Bh1750::readLux(float& out_lux) noexcept {
    uint8_t buf[2]{};
    if (!bus_.readRaw(cfg_.addr7, buf, 2U)) {
        online_ = false;
        return false;
    }
    const uint16_t raw = (static_cast<uint16_t>(buf[0]) << 8U) | buf[1];
    float scale = (1.0f / 1.2f) * (static_cast<float>(bh1750::reg::kMtregDefault) / static_cast<float>(cfg_.mtreg));
    if (cfg_.mode == bh1750::reg::Opcode::ContHRes2 || cfg_.mode == bh1750::reg::Opcode::OneTimeHRes2) {
        scale *= 0.5f;
    }
    out_lux = static_cast<float>(raw) * scale;
    online_ = true;
    return true;
}

} // namespace drv
