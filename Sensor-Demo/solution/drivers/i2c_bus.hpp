/**
 *******************************************************************************
 * @file    i2c_bus.hpp
 * @brief   软件 I2C 主机总线（GPIO 开漏，约 100 kHz，不依赖 hal_i2c.c）
 *******************************************************************************
 * @attention
 *
 * PB6=SCL、PB7=SDA 需外部上拉；总线被从机拉死时调用 recoverBus() 发送 9 个时钟恢复。
 *
 *******************************************************************************
 * @note
 *
 * 时序由微秒级忙等产生，仅允许在主循环上下文调用，禁止在中断内使用。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */
/* Define to prevent recursive inclusion -----------------------------------------------------------------------------*/

#ifndef SENSOR_DEMO_I2C_BUS_HPP
#define SENSOR_DEMO_I2C_BUS_HPP

/*-------- 1. includes and imports -----------------------------------------------------------------------------------*/


/* I. interface */

/* II. OS */

/* III. middlewares */

/* IV. drivers */

/* V. standard lib */
#include <stddef.h>
#include <stdint.h>


/*-------- 2. data type ----------------------------------------------------------------------------------------------*/




/*-------- 3. interface ---------------------------------------------------------------------------------------------*/



namespace drv {

/**
 * @brief 纯 HAL GPIO 开漏 I2C 总线
 *
 * 支持 7-bit 地址读写、寄存器读写与总线恢复，多个传感器可共享同一实例。
 */
class I2cBus {
  public:
    /**
     * @brief 配置 GPIO 并将总线恢复为空闲状态
     */
    void init() noexcept;

    /**
     * @brief 发送 9 个 SCL 时钟并产生 STOP，释放被从机拉低的总线
     */
    void recoverBus() noexcept;

    /**
     * @brief 向从机连续写入原始字节
     * @param addr7 7-bit 从机地址
     * @param data 待写数据
     * @param len 数据长度
     * @retval true 从机对每个字节均返回 ACK
     * @retval false 地址或数据阶段收到 NACK
     */
    bool writeRaw(uint8_t addr7, const uint8_t* data, size_t len) noexcept;

    /**
     * @brief 从从机连续读取原始字节
     * @param addr7 7-bit 从机地址
     * @param data 接收缓冲
     * @param len 读取长度
     * @retval true 读取完成
     * @retval false 地址阶段收到 NACK
     */
    bool readRaw(uint8_t addr7, uint8_t* data, size_t len) noexcept;

    /**
     * @brief 写入单个寄存器
     * @param addr7 7-bit 从机地址
     * @param reg 寄存器地址
     * @param val 写入值
     * @return 总线写入结果
     */
    bool writeReg(uint8_t addr7, uint8_t reg, uint8_t val) noexcept;

    /**
     * @brief 从指定寄存器起始地址连续读取
     * @param addr7 7-bit 从机地址
     * @param start_reg 起始寄存器地址
     * @param data 接收缓冲
     * @param len 读取长度
     * @return 总线读取结果
     */
    bool readRegs(uint8_t addr7, uint8_t start_reg, uint8_t* data, size_t len) noexcept;

  private:
    /**
     * @brief 驱动 SCL 电平
     * @param high true 输出高电平（释放），false 输出低电平
     */
    void scl(bool high) noexcept;

    /**
     * @brief 驱动 SDA 电平
     * @param high true 输出高电平（释放），false 输出低电平
     */
    void sda(bool high) noexcept;

    /**
     * @brief 采样 SDA 当前电平
     * @return true 表示 SDA 为高
     */
    bool readSda() const noexcept;

    /**
     * @brief 产生 I2C START 条件
     */
    void startCond() noexcept;

    /**
     * @brief 产生 I2C STOP 条件
     */
    void stopCond() noexcept;

    /**
     * @brief 发送一个字节并读取 ACK
     * @param byte 待发送字节
     * @retval true 从机返回 ACK
     * @retval false 从机返回 NACK
     */
    bool writeByte(uint8_t byte) noexcept;

    /**
     * @brief 接收一个字节并发送 ACK/NACK
     * @param send_ack true 发送 ACK，false 发送 NACK
     * @return 接收到的字节
     */
    uint8_t readByte(bool send_ack) noexcept;
};

} // namespace drv


/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_I2C_BUS_HPP
