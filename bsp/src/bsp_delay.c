#include "bsp_delay.h"
#include "gd32h7xx.h"

//使用基础定时器51实现微秒延时函数
void delay_init()
{
	timer_parameter_struct timer_initpara;
	uint32_t timer51_clk;
	/* 1. 开启 TIMER51 的外设时钟 */
	rcu_periph_clock_enable(RCU_TIMER51);

	/* 2. 复位定时器，确保寄存器处于初始状态 */
	timer_deinit(TIMER51);
	timer_struct_para_init(&timer_initpara);
	/* 3. 配置预分频系数 (Prescaler)
		  为了让计数器每 1微秒 递增 1，必须将输入时钟分频到 1MHz。
		  计算公式：PSC = (TIMER_CLK / 1,000,000) - 1
		  在 300MHz 输入下，PSC = 300 - 1 = 299 */
	//获取apb1时钟频率
	uint32_t apb1_clk = rcu_clock_freq_get(CK_APB1);
	uint32_t ahb_clk = rcu_clock_freq_get(CK_AHB);
	uint32_t apb1_psc = (RCU_CFG0 & RCU_CFG0_APB1PSC) >> 10;
	uint32_t timer_sel = (RCU_CFG1 & RCU_CFG1_TIMERSEL);
	// 读取 RCU 配置寄存器，判断 APB1 的分频系数是否为 1
	//判断倍频策略
	//两倍频
	if(timer_sel == 0)
	{
		//等于0b0xx或0b100
		if(apb1_psc <= 4)
		{
			timer51_clk = ahb_clk;
		}
		else
		{
			timer51_clk = apb1_clk * 2;
		}
	}
	//四倍频
	else
	{
		//等于0b0xx或0b100
		if(apb1_psc <= 4)
		{
			timer51_clk = ahb_clk;
		}
		else
		{
			timer51_clk = apb1_clk * 4;
		}
	}
	timer_initpara.prescaler = timer51_clk / 1000000 - 1;

	/* 4. 配置自动重装载值 (Period)
		  基础定时器是 16 位的，最大只能数到 65535。
		  我们直接让它拉满到 65535，让它在 0~65535 之间自由疯狂跑圈，不开启任何中断 */
	timer_initpara.period = 65535;
	timer_initpara.alignedmode       = TIMER_COUNTER_EDGE;
	timer_initpara.counterdirection  = TIMER_COUNTER_UP;
	timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
	timer_init(TIMER51,&timer_initpara);

	timer_enable(TIMER51);
};

void delay_us(uint32_t us)
{
	// 防御性防呆：由于 16位 计数器上限是 65535，如果用户传了个超大数（如 100000us）
	// 必须进行分段裁剪，否则单次轮询会陷入逻辑死循环。
	while (us > 60000)
	{
		delay_us(60000);
		us -= 60000;
	}

	/* 1. 记录刚进入函数时的当前计数值 (强制截断为 16位 寄存器大小) */
	uint16_t start_cnt = (uint16_t)TIMER_CNT(TIMER51);

	/* 2. 持续读取并比对差值
		  原理：在 C 语言中，两个 uint16_t 相减，即使发生下溢出（比如 5 - 65530），
		  其结果依然是正数（6），刚好等于跨越 0 之后流逝的真实节拍数！ */
	while ((uint16_t)(TIMER_CNT(TIMER51) - start_cnt) < (uint16_t)us);
};

void delay_ms(uint32_t ms)
{
	while (ms--)
	{
		delay_us(1000);
	}
};
