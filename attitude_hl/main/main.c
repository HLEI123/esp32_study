#include <stdio.h>
#include "esp32_s3_szp.h"   

void app_main(void)
{
    ESP_ERROR_CHECK(i2c_master_init()); // 返回值为nok则打印错误信息并终止程序
    ESP_LOGI(TAG, "I2C initialized successfully");

    qmi8658_init();
}
