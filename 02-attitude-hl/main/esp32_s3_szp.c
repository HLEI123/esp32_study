#include <math.h>
#include "esp_err.h"
#include "driver/i2c.h"
#include "esp32_s3_szp.h"
#include "esp_log.h"

static const char *TAG = "esp_s3_szp";


// 初始化配置硬件iic
esp_err_t i2c_master_init(){
    // 1.配置i2c参数
    i2c_config_t i2c_config = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = ESP_I2C_SDA,
        .scl_io_num = ESP_I2C_SCL,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = ESP_I2C_FREQ_HZ,
    };

    // 2.初始化i2c引脚配置
    i2c_param_config(ESP_I2C_NUM, &i2c_config);

    // 3.安装i2c驱动
    return i2c_driver_install(ESP_I2C_NUM, i2c_config.mode, 0 , 0, 0);
}

// 读取qmi8658数据
esp_err_t qmi8658_read(uint8_t reg_addr, uint8_t *data, size_t len){
    return i2c_master_write_read_device(ESP_I2C_NUM, QMI8658_DEVICE_ADDR, &reg_addr, 1, data, len, 1000/portTICK_PERIOD_MS);
}

// qmi8658写数据
esp_err_t qmi8658_write(uint8_t reg_addr, uint8_t data){
    uint8_t write_addr[2] = {reg_addr, data};
    return i2c_master_write_to_device(ESP_I2C_NUM, QMI8658_DEVICE_ADDR, write_addr, sizeof(write_addr), 1000/portTICK_PERIOD_MS);
}

// qmi8658初始化
void qmi8658_init(){
    uint8_t id = 0;
    qmi8658_read(QMI8658_WHO_AM_I, &id, 1); // 读取芯片id号
    while(id != 0x05) { // 判断芯片id是否为0x05
        ESP_LOGI(TAG, "qmi8658 id error");
        vTaskDelay(1000/portTICK_PERIOD_MS); // 等待1s重新读取
        qmi8658_read(QMI8658_WHO_AM_I, &id, 1);
    }
    ESP_LOGI(TAG, "qmi8658 id ok");

    qmi8658_write(QMI8658_RESET, 0xB0); // 复位qmi8658
    vTaskDelay(10/portTICK_PERIOD_MS); // 等待10ms复位生效
    qmi8658_write(QMI8658_CTRL1, 0x40); // CTRL1 设置地址自动增加
    qmi8658_write(QMI8658_CTRL7, 0x03); // CTRL7 允许加速度和陀螺仪
    qmi8658_write(QMI8658_CTRL2, 0x95); // CTRL2 设置ACC 4g 250Hz
    qmi8658_write(QMI8658_CTRL3, 0xd5); // CTRL3 设置GRY 512dps 250Hz 
}

void qmi8658_read_accAndGry(t_QMI8658 *p){
    uint8_t status;
    uint8_t buff[12];
    qmi8658_read(QMI8658_STATUS0, &status, 1);
    if((status & 0x03) == 0x03){ // 判断加速度和陀螺仪数据是否都准备好了
        qmi8658_read(QMI8658_AX_L, buff, 12); // buff需要强转为uint8 *
        p->acc_x = (int16_t)((buff[1] << 8) | buff[0]);
        p->acc_y = (int16_t)((buff[3] << 8) | buff[2]);
        p->acc_z = (int16_t)((buff[5] << 8) | buff[4]);
        p->gyr_x = (int16_t)((buff[7] << 8) | buff[6]);
        p->gyr_y = (int16_t)((buff[9] << 8) | buff[8]);
        p->gyr_z = (int16_t)((buff[11] << 8) | buff[10]);
    }
}

void qmi8658_get_angle_from_acc(t_QMI8658 *p){
    p->AngleX = atan2(p->acc_x, sqrt(p->acc_y*p->acc_y + p->acc_z*p->acc_z)) * 57.29578f;
    p->AngleY = atan2(p->acc_y, sqrt(p->acc_x*p->acc_x + p->acc_z*p->acc_z)) * 57.29578f;
}