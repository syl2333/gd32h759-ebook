/*!
    \file    main.c
    \brief   led spark with systick, USART print and key example

    \version 2026-02-04, V1.5.0, firmware for GD32H7xx
*/

/*
    Copyright (c) 2026, GigaDevice Semiconductor Inc.

    Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

    1. Redistributions of source code must retain the above copyright notice, this
       list of conditions and the following disclaimer.
    2. Redistributions in binary form must reproduce the above copyright notice,
       this list of conditions and the following disclaimer in the documentation
       and/or other materials provided with the distribution.
    3. Neither the name of the copyright holder nor the names of its contributors
       may be used to endorse or promote products derived from this software without
       specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
OF SUCH DAMAGE.
*/

#include "gd32h759i_eval.h"
#include "bsp_mpu.h"
#include "bsp_delay.h"
#include "bsp_sdram.h"
#include "bsp_lcd.h"
#include "gd32h7xx.h"
#include "systick.h"
#include <stdio.h>
#include "tx_api.h"
#include "GUI.h"
#include "WM.h"
void cache_enable(void);
void mpu_config(void);
#define TRACE_BUFFER_SIZE  (64 * 1024)
__attribute__((aligned(4))) uint8_t my_trace_buffer[TRACE_BUFFER_SIZE]; // 确保4字节对齐
/* 定义线程控制块和栈空间 */
#define MY_THREAD_STACK_SIZE  2048
TX_THREAD my_thread;
TX_THREAD emwin_gui_thread;
uint8_t my_thread_stack[MY_THREAD_STACK_SIZE];
uint8_t emwin_gui_thread_stack[64 * 1024];

/* 你的第一个 ThreadX 线程实体 */
void my_thread_entry(ULONG thread_input)
{
    while(1)
    {
        /* 这里写你手写的驱动或者测试逻辑，比如闪烁 LED */
        gpio_bit_toggle(GPIOJ, GPIO_PIN_8);
        /* ThreadX 的延时函数（单位是时钟节拍，前面配了1000Hz则500代表500ms） */
        tx_thread_sleep(500);
    }
}

void emwin_gui_thread_entry(ULONG thread_input)
{
    /* 1. 底层总初始化 */
    GUI_Init();
    // WM_MULTIBUF_Enable(1); /* 暂不开启多缓冲，先测试多层 */

    /* ==================== 🛠️ 操作 LAYER 0：绘制背景层 ==================== */
    GUI_SelectLayer(0);
    GUI_SetBkColor(GUI_MAKE_COLOR(0x221100)); // 深褐色背景（适合电子书夜间模式）
    GUI_Clear(); // 用背景色清空 Layer 0

    GUI_SetColor(GUI_MAKE_COLOR(0xCCFFFF)); // 仿纸张文字颜色
    GUI_SetFont(&GUI_Font24_1);
    GUI_DispStringAt("Chapter 1: The Great Gathering of Algorithms", 50, 60);
    GUI_DispStringAt("Granular Ball Computing (GBC) is an efficient and robust approach...", 50, 110);
    GUI_DispStringAt("This text lies on Layer 0 and NEVER needs to be redrawn when menus pop up!", 50, 150);

    /* ==================== 🛠️ 操作 LAYER 1：绘制上层悬浮菜单 ==================== */
    GUI_SelectLayer(1);
    
    /* 极其重要：Layer 1 初始化时，必须先把整层刷成【全透明黑色】！
       RGB888 模式下，emWin 的透明色宏是 GUI_TRANSPARENT。
       只有清成透明，底层的 Layer 0 文本才能透过玻璃显现出来。 */
    GUI_SetBkColor(GUI_TRANSPARENT);
    GUI_Clear(); // 用透明色清空 Layer 1

    // 在右上角画一个精致的悬浮状态小弹窗
    GUI_SetColor(GUI_MAKE_COLOR(0x00A5FF)); // 琥珀橙提示框
    GUI_FillRoundedRect(750, 20, 1000, 120, 10);

    GUI_SetColor(GUI_WHITE);
    GUI_SetTextMode(GUI_TM_TRANS); // 文本背景透明
    GUI_SetFont(&GUI_Font16_1);
    GUI_DispStringAt("BATTERY: 98%", 770, 40);
    GUI_DispStringAt("WiFi: Connected", 770, 70);

    // 回到 Layer 0，证明我们的操作是独立的
    GUI_SelectLayer(0);
    GUI_DispStringAt("Returned to Layer 0 to draw this line.", 50, 200);

    while(1)
    {
        /* 必须高频调用此函数，用来刷新 emWin 的界面和动画事件 */
        GUI_Exec();
        
        /* 测试动态更新 Layer 1 */
        static int counter = 0;
        char buf[32];
        sprintf(buf, "Time: %d s", counter++);
        
        GUI_SelectLayer(1);
        GUI_SetColor(GUI_MAKE_COLOR(0x00A5FF)); // 覆盖之前的文字区域
        GUI_FillRect(770, 95, 990, 115);
        GUI_SetColor(GUI_WHITE);
        GUI_DispStringAt(buf, 770, 95);

        tx_thread_sleep(1000); // 延时 1 秒
    }
}

/* 补上这个缺失的函数：内核初始化完毕后会自动调用这里 */
void tx_application_define(void *first_unused_memory)
{
    /* 在这里创建你的线程 */
	UINT status = tx_trace_enable(&my_trace_buffer[0], TRACE_BUFFER_SIZE, 30);
	if (status == TX_SUCCESS)
	{
		/* 追踪开启成功，内核开始自动往 my_trace_buffer 里写二进制数据 */
		printf("\r\nTraceX启动成功！\r\n");
	}
    tx_thread_create(&my_thread,
                     "My First Thread",
                     my_thread_entry,
                     0,
                     my_thread_stack,
                     MY_THREAD_STACK_SIZE,
                     15, /* 优先级：数字越小优先级越高（0-31） */
                     15, /* 抢占阈值 */
                     TX_NO_TIME_SLICE,
                     TX_AUTO_START); /* 自动启动 */
    tx_thread_create(&emwin_gui_thread,
                     "emWin Thread",
					 emwin_gui_thread_entry,
                     0,
					 emwin_gui_thread_stack,
                     64 * 1024,
                     31, /* 优先级：数字越小优先级越高（0-31） */
                     31, /* 抢占阈值 */
                     TX_NO_TIME_SLICE,
                     TX_AUTO_START); /* 自动启动 */

}
/*!
    \brief      main function
    \param[in]  none
    \param[out] none
    \retval     none
*/
int main(void)
{
	pmu_smps_ldo_supply_config(PMU_BYPASS);
	/* 🔥 铁律一：无条件第一时间开启 Cortex-M7 的硬件 FPU 协处理器 */
	SCB->CPACR |= ((3UL << 10*2) | (3UL << 11*2));  /* 开启 CP10 和 CP11 */

#ifdef __FIRMWARE_VERSION_DEFINE
    uint32_t fw_ver = 0;
#endif /* __FIRMWARE_VERSION_DEFINE */
    /* enable the CPU cache */
    cache_enable();
    mpu_config();
    delay_init();
    /* configure systick */
    //systick_config();
    /* initialize the LEDs, USART and key */
    gd_eval_led_init(LED1);
    gd_eval_led_init(LED2);
    gd_eval_com_init(EVAL_COM);
    gd_eval_key_init(KEY_USER, KEY_MODE_GPIO);

    sdram_init(EXMC_SDRAM_DEVICE0);
//    lcd_init();
//    lcd_clear(BLUE);
    //sdram_haardware_test();
#ifdef __FIRMWARE_VERSION_DEFINE
    fw_ver = gd32h7xx_firmware_version_get();
    /* print firmware version */
    printf("\r\nGD32H7XX series firmware version: V%d.%d.%d", (uint8_t)(fw_ver >> 24), (uint8_t)(fw_ver >> 16), (uint8_t)(fw_ver >> 8));
#endif /* __FIRMWARE_VERSION_DEFINE */

    /* print out the clock frequency of system, AHB, APB1 and APB2 */
    printf("\r\nCK_SYS is %d", rcu_clock_freq_get(CK_SYS));
    printf("\r\nCK_AHB is %d", rcu_clock_freq_get(CK_AHB));
    printf("\r\nCK_APB1 is %d", rcu_clock_freq_get(CK_APB1));
    printf("\r\nCK_APB2 is %d", rcu_clock_freq_get(CK_APB2));

    tx_kernel_enter();
    while(1) {
        gpio_bit_toggle(GPIOJ, GPIO_PIN_8);
    	delay_ms(1000);
    }
}

/*!
    \brief      toggle the led every 500ms
    \param[in]  none
    \param[out] none
    \retval     none
*/
void led_spark(void)
{
    static __IO uint32_t timingdelaylocal = 0U;

    if(timingdelaylocal) {

        if(timingdelaylocal < 500U) {
            gd_eval_led_on(LED1);
        } else {
            gd_eval_led_off(LED1);
        }

        timingdelaylocal--;
    } else {
        timingdelaylocal = 1000U;
    }
}

/*!
    \brief      enable the CPU cache
    \param[in]  none
    \param[out] none
    \retval     none
*/
void cache_enable(void)
{
    /* enable i-cache */
    SCB_EnableICache();
    /* enable d-cache */
    SCB_EnableDCache();
    SCB->CACR |= 1 << 2;
}
