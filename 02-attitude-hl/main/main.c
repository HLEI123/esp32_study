#include <stdio.h>
#include <esp32_s3_szp.h>
#include <esp_log.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "main";

t_QMI8658 QMI8658;

void app_main(void)
{
    ESP_ERROR_CHECK(i2c_master_init()); // i2c_master_init()返回nok则结束程序并答应对应错误信息
    ESP_LOGI(TAG, "i2c initialized successfully");
    qmi8658_init(); // 初始化qmi8658芯片

    while(1){
        qmi8658_read_accAndGry(&QMI8658); // 读取qmi8658原始数据
        qmi8658_get_angle_from_acc(&QMI8658); // 计算位姿
        ESP_LOGI(TAG, "angleX = %.1f, angleY = %.1f", QMI8658.AngleX, QMI8658.AngleY);
        vTaskDelay(1000/portTICK_PERIOD_MS); // 延时1000ms进行下一次计算
    }
}
