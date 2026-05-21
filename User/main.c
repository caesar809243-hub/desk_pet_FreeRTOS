#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "BlueTooth.h"
#include "Servo.h"
#include "PetAction.h"
#include "Face_Config.h"
#include "PWM.h"
#include "PowerDetection.h"
#include "Variable.h"
#include "Led_Breathing.h"
#include "FreeRTOS.h"
#include "task.h"

/* 任务句柄 */
static TaskHandle_t ActionTaskHandle  = NULL;
static TaskHandle_t DisplayTaskHandle = NULL;
static TaskHandle_t PowerTaskHandle   = NULL;
static TaskHandle_t LedTaskHandle     = NULL;

/* 任务栈深度（单位：字） */
#define ACTION_TASK_STACK   256
#define DISPLAY_TASK_STACK  256
#define POWER_TASK_STACK    128
#define LED_TASK_STACK      128

/* 任务优先级 */
#define ACTION_TASK_PRIO    2
#define DISPLAY_TASK_PRIO   1
#define POWER_TASK_PRIO     3
#define LED_TASK_PRIO       2

/* 动作执行任务：替代原 main 循环中的 PetAction_Perform */
static void Action_Task(void *pvParameters)
{
	(void)pvParameters;
	for(;;)
	{
		PetAction_Perform();
		vTaskDelay(pdMS_TO_TICKS(5));
	}
}

/* 显示任务：替代原 main 循环中的 Face_Config */
static void Display_Task(void *pvParameters)
{
	(void)pvParameters;
	for(;;)
	{
		Face_Config();
		vTaskDelay(pdMS_TO_TICKS(50));
	}
}

/* 电量检测任务：替代原 TIM3 中断中的 GetCur_Power（每 20ms 一次） */
static void Power_Task(void *pvParameters)
{
	(void)pvParameters;
	TickType_t xLastWake = xTaskGetTickCount();
	for(;;)
	{
		GetCur_Power();
		vTaskDelayUntil(&xLastWake, pdMS_TO_TICKS(20));
	}
}

/* 呼吸灯任务：替代原 TIM3 中断中的 LED_Breathing（每 20ms 一次） */
static void Led_Task(void *pvParameters)
{
	(void)pvParameters;
	TickType_t xLastWake = xTaskGetTickCount();
	for(;;)
	{
		LED_Breathing();
		vTaskDelayUntil(&xLastWake, pdMS_TO_TICKS(20));
	}
}

int main(void)
{
	/* 与 FreeRTOS 相关：使用 4-bit 抢占优先级，无子优先级，
	 * 与 BlueTooth_Init 中 NVIC_PriorityGroup_2 兼容 */
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

	/* 外设初始化（顺序与原工程一致） */
	GetBattery_Init();   // 电量检测初始化
	Servo_Init();        // 舵机初始化
	OLED_Init();         // OLED 初始化
	BlueTooth_Init();    // 蓝牙 / 语音初始化

	OLED_ShowImage(0,0,128,64,Face_eyes);
	OLED_Update();

	/* 创建任务 */
	xTaskCreate(Action_Task,  "Action",  ACTION_TASK_STACK,  NULL, ACTION_TASK_PRIO,  &ActionTaskHandle);
	xTaskCreate(Display_Task, "Display", DISPLAY_TASK_STACK, NULL, DISPLAY_TASK_PRIO, &DisplayTaskHandle);
	xTaskCreate(Power_Task,   "Power",   POWER_TASK_STACK,   NULL, POWER_TASK_PRIO,   &PowerTaskHandle);
	xTaskCreate(Led_Task,     "Led",     LED_TASK_STACK,     NULL, LED_TASK_PRIO,     &LedTaskHandle);

	/* 启动调度器 */
	vTaskStartScheduler();

	/* 调度器正常运行不会执行到这里 */
	while(1);
}
