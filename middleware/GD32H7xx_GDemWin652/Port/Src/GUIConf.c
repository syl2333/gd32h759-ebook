#include "GUI.h"
#include "GUIConf.h"
#include <stdint.h>




/**
 * @brief  emWin 内核启动时会自动调用这个函数来向系统要内存
 */
void GUI_X_Config(void)
{
	uint32_t *emwin_heap_ptr = (uint32_t *)(0xC0000000UL + (1024 * 600 * 3 * 4)); // 避开 4 帧显存

	/* 交付给 emWin 动态引擎 */
	GUI_ALLOC_AssignMemory(emwin_heap_ptr, 8 * 1024 * 1024); // 大方分配 8MB 堆
}
