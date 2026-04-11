#include <stdio.h>
#include <inttypes.h>
#include <driver/gpio.h>
#include <hal/gpio_types.h>
#include <esp_attr.h>
#include "freertos/FreeRTOS.h" // 要使用队列queue，必须先includeFreeRTOS.h
#include <freertos/queue.h>

/*
错误点总结：
①gpio_isr_handler函数中不能直接将arg参数传递给xQueueSendFromISR，因为主函数中添加中断函数时传递的GPIO_NUM_0是一个枚举值，地址中内容为0
*/

QueueHandle_t gpio_evt_queue = NULL;

void IRAM_ATTR gpio_isr_handler(void* arg){
    uint32_t gpio_num = (uint32_t)arg; // 将传入参数GPIO_NUM_0从void*转回实际数据类型uint32_t
    // xQueueSendFromISR(gpio_evt_queue, arg, NULL); // arg是一个指针，其保存的地址为GPIO_NUM_0（即地址0），解析的时候会被当做空指针处理
    xQueueSendFromISR(gpio_evt_queue, &gpio_num, NULL); // 将端口号保存到队列中

}

void gpio_task_example(void* arg){
    uint32_t gpio_num;
    while(1){
        xQueueReceive(gpio_evt_queue, &gpio_num, portMAX_DELAY); // 获取队列的值放到io_num变量中，portMAX_DELAY表示为空时一直等待
        printf("GPIO[%lu] intr, val: %d\n", gpio_num, gpio_get_level(gpio_num)); // 无符号整数占位使用lu
    }
}


void app_main(void)
{
    // 1.配置gpio
    gpio_config_t key_config = {
        .intr_type = GPIO_INTR_NEGEDGE,
        .mode = GPIO_MODE_INPUT,
        .pin_bit_mask = 1 << GPIO_NUM_0,
        .pull_down_en = 1,
        .pull_up_en = 0,

    };

    // 2.初始化GPIO配置
    gpio_config(&key_config);

    // 3.初始化消息队列，容量为10个int32_t数据类型
    gpio_evt_queue = xQueueCreate(10, sizeof(uint32_t));

    // 4.创建线程输出队列内容
    xTaskCreate(gpio_task_example, "gpio_task_example", 2048, NULL, 10, NULL);

    // 5.使能定时器中断
    gpio_install_isr_service(0);

    // 6.指定IO口，配置定时器中断函数
    gpio_isr_handler_add(GPIO_NUM_0, gpio_isr_handler, (void *)GPIO_NUM_0);
}
