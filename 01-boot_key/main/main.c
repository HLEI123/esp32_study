#include <stdio.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/gpio.h"

static QueueHandle_t gpio_evt_queue = NULL;  // 定义队列句柄

// GPIO中断服务函数
static void IRAM_ATTR gpio_isr_handler(void* arg) 
{
    uint32_t gpio_num = (uint32_t) arg;  // 获取入口参数
    xQueueSendFromISR(gpio_evt_queue, &gpio_num, NULL); // 把入口参数gpio_num值发送到队列钟，NULL表示队列满时返回错误结束
}

// GPIO任务函数，获取队列gpio_evt_queue最老的数据，并输出，队列为空时一直等待
static void gpio_task_example(void* arg)
{
    uint32_t io_num; // 定义变量 表示哪个GPIO
    for(;;) {
        if(xQueueReceive(gpio_evt_queue, &io_num, portMAX_DELAY)) {  // 获取队列的值放到io_num变量中，portMAX_DELAY表示为空时一直等待
            printf("GPIO[%"PRIu32"] intr, val: %d\n", io_num, gpio_get_level(io_num)); // 打印相关内容
        }
    }
}

void app_main(void)
{
    // 1.GPIO参数配置
    gpio_config_t io0_conf = {
        .intr_type = GPIO_INTR_NEGEDGE, // 下降沿中断
        .mode = GPIO_MODE_INPUT, // 输入模式
        .pin_bit_mask = 1<<GPIO_NUM_0, // 选择GPIO0
        .pull_down_en = 0, // 禁能内部下拉
        .pull_up_en = 1 // 使能内部上拉
    };
    gpio_config(&io0_conf);

    // 2.创建一个队列记录按键信息，队列大小为10，存放数据大小为uint32_t大小
    gpio_evt_queue = xQueueCreate(10, sizeof(uint32_t));
    // 3.开启一个开启GPIO任务，运行gpio_task_example函数，栈空间大小为2048，没有参数（只允许使用一个指针进行参数传递，多参数时可以封装为一个结构体），任务优先级为10,不接收任务句柄
    xTaskCreate(gpio_task_example, "gpio_task_example", 2048, NULL, 10, NULL);
    // 4.创建GPIO0中断服务，stm32中的中断使能
    gpio_install_isr_service(0);
    // 5.给GPIO0添加中断处理函数为gpio_isr_handler
    gpio_isr_handler_add(GPIO_NUM_0, gpio_isr_handler, (void*) GPIO_NUM_0);
}
