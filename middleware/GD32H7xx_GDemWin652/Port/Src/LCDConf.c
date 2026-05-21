/*********************************************************************
*                        SEGGER Software GmbH                        *
*        Solutions for real time microcontroller applications        *
**********************************************************************
*                                                                    *
*               (c) 1996 - 2023  SEGGER Software GmbH                *
*                                                                    *
*        Internet: www.segger.com    Support:  support@segger.com    *
*                                                                    *
**********************************************************************

** emWin V6.52 - Graphical user interface for embedded applications **
All  Intellectual Property rights  in the Software belongs to  SEGGER.
emWin is protected by  international copyright laws.  Knowledge of the
source code may not be used to write a similar product.  This file may
only be used in accordance with the following terms:

The software has been licensed to  GigaDevice Semiconductor Inc. whose
registered office is situated at  Building No.8, IC Park, No.9 Fenghao
East Road, Haidian, Beijing, China solely for the purposes of creating
libraries  for  ARM Cortex-M processor-based  devices, sublicensed and
distributed  under  the  terms  and conditions of the End User License
Agreement supplied by GigaDevice Semiconductor Inc.
Full source code is available at: www.segger.com

We appreciate your understanding and fairness.
----------------------------------------------------------------------
Licensing information
Licensor:                 SEGGER Software GmbH
Licensed to:              GigaDevice Semiconductor Inc., Building No.8, IC Park, No.9 Fenghao East Road, Beijing Haidian, , CHINA
Licensed SEGGER software: emWin
License number:           GUI-00918
License model:            Buyout SRC [Buyout Source Code License], according to Buyout Agreement signed Sep. 12th 2023 by Ivo Geilenbruegge and Aug. 31th 2023 by Guangyi Jin
Licensed product:         Any
Licensed platform:        Cortex-M
Licensed number of seats: -
----------------------------------------------------------------------
Support and Update Agreement (SUA)
SUA period:               2023-08-11 - 2026-08-26
Contact to extend SUA:    sales@segger.com
----------------------------------------------------------------------
File        : LCDConf.c
Purpose     : Display controller configuration (single layer)
---------------------------END-OF-HEADER------------------------------
*/

#include "GUI.h"

#include "GUIDRV_Lin.h"

#include "bsp_lcd.h"

/*********************************************************************
*
*       Layer configuration (to be modified)
*
**********************************************************************
*/
//
// Physical display size
//
static uint32_t _xSize = 1024;       /* 动态保存屏幕宽度 */
static uint32_t _ySize = 600;        /* 动态保存屏幕高度 */
static uint32_t _BytesPerPixel = 3;  /* 动态保存色深字节数 (RGB888 默认为 3 字节) */

extern uint32_t *g_tli_framebuf[2];
extern uint32_t *g_tli_framebuf1[2];
/* ==================== 1. 根据 tli.h 的色彩格式动态匹配 emWin 驱动 ==================== */
#if TLI_PIXFORMAT == TLI_PIXFORMAT_ARGB8888
    #define DISPLAY_DRIVER    GUIDRV_LIN_32     /* 32位 线性流驱动 */
    #define COLOR_CONVERSION  GUICC_M8888I      /* ARGB8888 颜色转换 */
#elif TLI_PIXFORMAT == TLI_PIXFORMAT_RGB888
    #define DISPLAY_DRIVER    GUIDRV_LIN_24     /* 24位 线性流驱动 */
    #define COLOR_CONVERSION  GUICC_M888        /* RGB888 颜色转换 */
#else
    #define DISPLAY_DRIVER    GUIDRV_LIN_16     /* 16位 线性流驱动 (RGB565) */
    #define COLOR_CONVERSION  GUICC_M565        /* RGB565 颜色转换 */
#endif

/* 默认物理显存基地址 */
#define VRAM_ADDR             0xC0000000UL



#ifndef   COLOR_CONVERSION
  #error Color conversion not defined!
#endif
#ifndef   DISPLAY_DRIVER
  #error No display driver defined!
#endif

/*********************************************************************
*
*       Static code
*
**********************************************************************
*/
/*********************************************************************
*
*       _InitController
*
* Purpose:
*   Should initialize the display controller
*/
static void _InitController(void) {
  /* TBD by customer */
}

/*********************************************************************
*
*       _SetVRAMAddr
*
* Purpose:
*   Should set the frame buffer base address
*/
static void _SetVRAMAddr(void * pVRAM) {
  /* TBD by customer */
}

/*********************************************************************
*
*       _SetOrg
*
* Purpose:
*   Should set the origin of the display typically by modifying the
*   frame buffer base address register
*/
static void _SetOrg(int xPos, int yPos) {
  /* TBD by customer */
}

/*********************************************************************
*
*       _SetLUTEntry
*
* Purpose:
*   Should set the desired LUT entry
*/
static void _SetLUTEntry(LCD_COLOR Color, U8 Pos) {
  /* TBD by customer */
}
/*********************************************************************
*
*       Public code
*
**********************************************************************
*/
/*********************************************************************
*
*       LCD_X_Config
*
* Purpose:
*   Called during the initialization process in order to set up the
*   display driver configuration.
*   
*/
void LCD_X_Config(void)
{
    uint32_t xsize_phys = 800; /* 默认保底分辨率 */
    uint32_t ysize_phys = 480;
    uint16_t lcd_id = 0;

    /* 💡 核心工程策略：直接调用引脚读取函数，提前知晓外部插的是什么规格的“玻璃” */
    lcd_id = tli_panelid_read();

    switch (lcd_id)
    {
        case 0X4342: xsize_phys = 480;  ysize_phys = 272;  break; /* 4.3寸 */
        case 0X7084: xsize_phys = 800;  ysize_phys = 480;  break; /* 7寸标准 */
        case 0X7016: xsize_phys = 1024; ysize_phys = 600;  break; /* 7寸高分 (你的屏幕) */
        case 0X7018: xsize_phys = 1280; ysize_phys = 800;  break; /* 7寸超高分 */
        case 0X4384: xsize_phys = 800;  ysize_phys = 480;  break; /* 4.3寸高分 */
        case 0X8081: xsize_phys = 800;  ysize_phys = 1280; break; /* 竖屏面板 */
        case 0X1018: xsize_phys = 1280; ysize_phys = 800;  break; /* 10.1寸 */
        default:     xsize_phys = 1024; ysize_phys = 600;  break; /* 未知面板默认用你的1024x600保底 */
    }

    /* 🔥 将动态识别出的物理分辨率存入静态变量，供下方的刷屏驱动使用 */
    if (LCD_GetSwapXY()) {
        _xSize = ysize_phys;
        _ySize = xsize_phys;
    } else {
        _xSize = xsize_phys;
        _ySize = ysize_phys;
    }

    /* 🔥 根据 TLI 驱动里的色彩格式，动态锁定制导的像素色深字节数 */
    #if TLI_PIXFORMAT == TLI_PIXFORMAT_ARGB8888
        _BytesPerPixel = 4; /* 32位色占 4 字节 */
    #elif TLI_PIXFORMAT == TLI_PIXFORMAT_RGB888
        _BytesPerPixel = 3; /* 24位色(RGB888)占 3 字节 */
    #else
        _BytesPerPixel = 2; /* 16位色(RGB565)占 2 字节 */
    #endif

        GUI_DEVICE_CreateAndLink(GUIDRV_LIN_24, GUICC_M888, 0, 0);
		LCD_SetSizeEx(0, _xSize, _ySize);
		LCD_SetVSizeEx(0, _xSize, _ySize);
		LCD_SetVRAMAddrEx(0, (void *)0xC0000000UL); /* Layer 0 的物理显存起点 */
		GUI_MULTIBUF_ConfigEx(0, 2);


		GUI_DEVICE_CreateAndLink(GUIDRV_LIN_24, GUICC_M888, 0, 1);
		LCD_SetSizeEx(1, _xSize, _ySize);
		LCD_SetVSizeEx(1, _xSize, _ySize);
		/* Layer 1 的显存起点精准设在 SDRAM 的 1024*600*3*2 偏移位置 (即 0xC0384000) */
		LCD_SetVRAMAddrEx(1, (void *)(0xC0000000UL + (1024 * 600 * 3 * 2)));
		GUI_MULTIBUF_ConfigEx(1, 2);                /* 激活 Layer 1 的双缓冲 */

    #if defined(PALETTE)
    LCD_SetLUTEx(0, PALETTE);
    #endif
}

int LCD_X_DisplayDriver(unsigned LayerIndex, unsigned Cmd, void * pData)
{

    switch (Cmd)
    {
        case LCD_X_INITCONTROLLER:
            tli_config();
            return 0;

        case LCD_X_SHOWBUFFER:
                {
                    LCD_X_SHOWBUFFER_INFO * pInfo = (LCD_X_SHOWBUFFER_INFO *)pData;
                    uint32_t frame_bytes = _xSize * _ySize * _BytesPerPixel;
                    uint32_t current_vram_addr = 0;

                    /* 1. 🔥 核心路由：根据 emWin 当前刷新的图层索引，定向清刷 Cache 并改写对应寄存器 */
                    if (LayerIndex == 0)
                    {
                        /* 当前正在刷新底层 Layer 0 */
                        current_vram_addr = (uint32_t)g_tli_framebuf[pInfo->Index];
                        //SCB_CleanDCache_by_Addr((uint32_t *)current_vram_addr, frame_bytes);
                        TLI_LXFBADDR(LAYER0) = current_vram_addr; /* 闪击 LAYER 0 寄存器 */
                    }
                    else if (LayerIndex == 1)
                    {
                        /* 当前正在刷新上层 Layer 1 */
                        current_vram_addr = (uint32_t)g_tli_framebuf1[pInfo->Index];
                        //SCB_CleanDCache_by_Addr((uint32_t *)current_vram_addr, frame_bytes);
                        TLI_LXFBADDR(LAYER1) = current_vram_addr; /* 闪击 LAYER 1 寄存器 */
                    }

                    /* 2. 让 TLI 硬件在下一个 VSYNC 信号到来时，同时或独立重载两层的显存指针 */
                    tli_reload_config(TLI_REQUEST_RELOAD_EN);

                    /* 3. ⚠️ 修正：多图层环境下，必须使用 ConfirmEx 向上汇报具体是哪个图层翻页成功 */
                    GUI_MULTIBUF_ConfirmEx(LayerIndex, pInfo->Index);

                    return 0;
                }
        default:
            return -1;
    }
}

/*************************** End of file ****************************/
