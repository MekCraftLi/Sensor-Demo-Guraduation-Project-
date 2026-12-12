/**
 *******************************************************************************
 * @file    st7789_regs.hpp
 * @brief   ST7789 指令集与面板显示参数常量
 *******************************************************************************
 * @attention
 *
 * 1.54" IPS 面板为常黑型，必须开启反显（InvOn），否则显示颜色整体反相。
 *
 *******************************************************************************
 * @note
 *
 * 仅收录本驱动实际使用的指令，其余面板参数硬编码在初始化序列中。
 *
 *******************************************************************************
 * @author  MekLi
 * @date    2026/12/13
 * @version 1.0
 *******************************************************************************
 */
/* Define to prevent recursive inclusion -----------------------------------------------------------------------------*/

#ifndef SENSOR_DEMO_ST7789_REGS_HPP
#define SENSOR_DEMO_ST7789_REGS_HPP

/*-------- 1. includes and imports -----------------------------------------------------------------------------------*/


/* I. interface */

/* II. OS */

/* III. middlewares */

/* IV. drivers */

/* V. standard lib */
#include <stdint.h>


/*-------- 2. data type ----------------------------------------------------------------------------------------------*/



namespace drv::st7789::reg {

/**
 * @brief ST7789 指令码
 */
enum class Cmd : uint8_t {
    SwReset   = 0x01U, // 软复位
    SlpOut    = 0x11U, // 退出睡眠
    InvOn     = 0x21U, // 开启反显（1.54" IPS 常黑屏必需）
    DispOff   = 0x28U, // 关闭显示
    DispOn    = 0x29U, // 开启显示
    CaSet     = 0x2AU, // 列地址窗口 X
    RaSet     = 0x2BU, // 行地址窗口 Y
    RamWr     = 0x2CU, // 写显存
    MadCtl    = 0x36U, // 显存方向与 RGB 顺序
    ColMod    = 0x3AU, // 像素色深格式
    PorCtrl   = 0xB2U, // Porch 设置
    GCtrl     = 0xB7U, // 栅极电压控制
    VcomS     = 0xBBU, // VCOM 设置
    LcmCtrl   = 0xC0U, // LCM 控制
    VdvVrhEn  = 0xC2U, // VDV/VRH 使能
    VrhS      = 0xC3U, // VRH 电压设置
    VdvS      = 0xC4U, // VDV 电压设置
    FrCtrl2   = 0xC6U, // 帧率控制
    PwCtrl1   = 0xD0U, // 电源控制 1
    PvGamCtrl = 0xE0U, // 正极性 Gamma 校正
    NvGamCtrl = 0xE1U, // 负极性 Gamma 校正
};

constexpr uint8_t kMadCtlNormal = 0x00U; // 竖屏正常方向, X/Y 偏移 0
constexpr uint8_t kColModRgb565 = 0x05U; // 16-bit RGB565

} // namespace drv::st7789::reg


/*-------- 3. interface ---------------------------------------------------------------------------------------------*/




/* C Interface */

/*-------- 4. decorator ----------------------------------------------------------------------------------------------*/




/*-------- 5. factories ----------------------------------------------------------------------------------------------*/





#endif // SENSOR_DEMO_ST7789_REGS_HPP
