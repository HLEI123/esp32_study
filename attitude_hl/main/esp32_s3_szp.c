#include "esp32_s3_szp.h"
#include "esp_err.h"

esp_err_t i2c_master_init(void)
{

    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = BSP_I2C_SDA,
        .scl_io_num = BSP_I2C_SCL,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = BSP_I2C_FREQ_HZ,
    };

    i2c_param_config(ESP_I2C_NUM, &conf);

    return i2c_driver_install(ESP_I2C_NUM, conf.mode, 0, 0, 0);
}

esp_err_t qmi8658_register_read(uint8_t reg_addr, uint8_t *data, size_t len)
{
    return i2c_master_write_read_device(ESP_I2C_NUM, QMI8658_SENSOR_ADDR, &reg_addr, 1, data, len, 1000 / portTICK_PERIOD_MS);
}

esp_err_t qmi8658_register_write_byte(uint8_t reg_addr, uint8_t data)
{
    uint8_t write_buf[2] = {reg_addr, data};
    return i2c_master_write_to_device(ESP_I2C_NUM, QMI8658_SENSOR_ADDR, write_buf, sizeof(write_buf), 1000 / portTICK_PERIOD_MS);
}

void qmi8658_init(){
    uint8_t id;

    qmi8658_register_read(0x00, &id, 1);//读取芯片id号是否为0x50

    while(id != 0x05){
        vTaskDelay(1000 / portTICK_PERIOD_MS); //延时一秒
        qmi8658_register_read(0x00, &id, 1);
    }
    ESP_LOGI(TAG, "QMI8658 OK!");
}