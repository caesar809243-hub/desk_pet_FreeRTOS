#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"

/*
 * 由于 SysTick 已被 FreeRTOS 内核占用 (xPortSysTickHandler)，
 * 这里 Delay_us 改为基于 72MHz 主频的 CPU 空循环实现，
 * Delay_ms / Delay_s 在调度器启动后使用 vTaskDelay 让出 CPU，
 * 在调度器启动前(初始化阶段)则回退为忙等。
 */

/**
  * @brief  微秒级延时（CPU 忙等，不依赖 SysTick）
  * @param  xus 延时时长，单位 us
  */
void Delay_us(uint32_t xus)
{
	/* 72MHz 下，单条 NOP 大约占 1 个时钟周期；空循环按经验值校准 */
	volatile uint32_t i;
	while(xus--)
	{
		for(i = 0; i < 8; i++)
		{
			__NOP();
		}
	}
}

/**
  * @brief  毫秒级延时
  * @param  xms 延时时长，单位 ms
  * @note   调度器启动后使用 vTaskDelay 让出 CPU；
  *         启动前(如外设初始化阶段)使用忙等保证可用
  */
void Delay_ms(uint32_t xms)
{
	if(xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED)
	{
		vTaskDelay(pdMS_TO_TICKS(xms));
	}
	else
	{
		while(xms--)
		{
			Delay_us(1000);
		}
	}
}

/**
  * @brief  秒级延时
  */
void Delay_s(uint32_t xs)
{
	while(xs--)
	{
		Delay_ms(1000);
	}
}
