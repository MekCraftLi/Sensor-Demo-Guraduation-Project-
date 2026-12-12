/**
 *******************************************************************************
 * @file    bh1750.hpp
 * @brief   BH1750FVI 数字光照传感器驱动（I2C 接口，连续高分辨率模式）
 *******************************************************************************
 * @attention
 *
 * 器件 7-bit 地址由 ADDR 引脚决定：ADDR=L -> 0x23，ADDR=H -> 0x5C。
 *
 *******************************************************************************
 * @note
 *
 * 所有接口均无阻塞等待；连续测量模式下两次读取间隔需大于 120 ms。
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
#include "drivers/bh1750_regs.hpp"
#include "drivers/i2c_bus.hpp"
/* V. standard lib */
#include <stdint.h>


/*-------- 2. data type ----------------------------------------------------------------------------------------------*/




/*-------- 3. interface ---------------------------------------------------------------------------------------------*/



namespace drv {

/**
 * @brief BH1750FVI 光照传感器驱动类
 *
 * 通过外部 I2cBus 完成上电、量程配置与照度读取，驱动内部不持有总线所有权。
 */
class Bh1750 {
  public:
    /**
     * @brief 传感器初始化参数
     */
    struct Config {
        uint8_t addr7            = bh1750::reg::kAddrLow;         // 7-bit I2C 从机地址
        bh1750::reg::Opcode mode = bh1750::reg::Opcode::ContHRes; // 测量模式
        uint8_t mtreg            = bh1750::reg::kMtregDefault;    // 测量时间寄存器值
    };

    /**
     * @brief 构造函数，绑定已初始化的 I2C 总线
     * @param bus I2C 总线引用
     */
    explicit Bh1750(I2cBus& bus) noexcept : bus_(bus) {}

    /**
     * @brief 按配置完成传感器上电与测量模式设置
     * @param cfg 初始化参数
     * @retval true 初始化成功
     * @retval false I2C 通信失败
     */
    bool init(const Config& cfg) noexcept;

    /**
     * @brief 设置测量时间寄存器 MTreg（灵敏度调节）
     * @param mtreg MTreg 值，内部钳位到 31..254
     * @retval true 写入成功
     * @retval false I2C 通信失败
     */
    bool setMtreg(uint8_t mtreg) noexcept;

    /**
     * @brief 读取一次照度值
     * @param out_lux 输出照度，单位 lx
     * @retval true 读取成功
     * @retval false I2C 通信失败
     */
    bool readLux(float& out_lux) noexcept;

    /**
     * @brief 查询传感器在线状态
     * @return true 表示最近一次通信成功
     */
    bool isOnline() const noexcept { return online_; }

  private:
    /**
     * @brief 写入单字节指令（指令后产生 STOP 条件）
     * @param op 指令码
     * @retval true 写入成功
     * @retval false I2C 通信失败
     */
    bool writeOpcode(uint8_t op) noexcept;

    I2cBus& bus_;         // 外部 I2C 总线
    Config cfg_{};        // 当前运行配置
    bool online_ = false; // 在线标志
};

} // namespace drv


/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_BH1750_HPP
