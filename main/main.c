#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "esp_http_client.h"
#include "esp_https_ota.h"
#include "esp_ota_ops.h"
#include "driver/i2c.h"
#include <math.h>
#define PIN_LED1 2 
#define PIN_ECHO 18
#define PIN_TRIGGER 5
#define PIN_SCL 22
#define PIN_SDA 21

#define I2C_MASTER_NUM I2C_NUM_0
#define I2C_MASTER_FREQ 100000

#define MPU6050_ADDR                0x68   
#define MPU6050_PWR_MGMT_1          0x6B

#define WIFI_SSID "Quang"
#define WIFI_PASS "!MyFamily<3"

#define MQTT_BROKER_URL "mqtt://mqtt3.thingspeak.com"
#define THINGSPEAK_CHANNEL_ID "3048761"
#define THINGSPEAK_API_KEY    "R2TRX2TRPJL21TVP"
#define THINGSPEAK_CLIENT_ID  "CSo3Dg00CCQxMTEVGi4NAjU"
#define THINGSPEAK_PASS "0BJTm/sd/xbkneiFgp/Nbsdo"

esp_err_t mpu6050_init(){
    i2c_config_t config = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = PIN_SDA,
        .scl_io_num = PIN_SCL,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ
    };
    i2c_param_config(I2C_MASTER_NUM,&config);
    i2c_driver_install(I2C_MASTER_NUM,config.mode,0,0,0);

    uint8_t data[] = {MPU6050_PWR_MGMT_1,0x00};
    return i2c_master_write_to_device(I2C_MASTER_NUM, MPU6050_ADDR, data, sizeof(data), 1000 / portTICK_PERIOD_MS);
}


void wifi_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) {
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        esp_wifi_connect(); 
        printf("Dang ket noi lai Wi-Fi...\n");
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        printf("Da ket noi Wi-Fi! IP: " IPSTR "\n", IP2STR(&((ip_event_got_ip_t*)event_data)->ip_info.ip));
    }
}

void wifi_init() {
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL, NULL);
    esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL, NULL);

    wifi_config_t wifi_config = {
        .sta = { .ssid = WIFI_SSID, .password = WIFI_PASS },
    };
    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
    esp_wifi_start();
}
void trigger_camera_capture() {
    esp_http_client_config_t config = {
        .url = "http://192.168.1.8/capture", // IP của ESP32-CAM
        .method = HTTP_METHOD_GET,
    };
    esp_http_client_handle_t client = esp_http_client_init(&config);
    esp_err_t err = esp_http_client_perform(client);
    if (err == ESP_OK) {
        printf("Da kich hoat camera chup anh vi hang bi nghieng/gan!\n");
    }
    esp_http_client_cleanup(client);
}
void write_thingspeak(float distance){
    char data[200];
    snprintf(data,sizeof(data),"http://api.thingspeak.com/update?api_key=%s&field1=%.2f",THINGSPEAK_API_KEY,distance);
    esp_http_client_config_t config ={
        .url = data,
        .method = HTTP_METHOD_GET,
        .timeout_ms = 5000,
    };
    esp_http_client_handle_t client = esp_http_client_init(&config);
    esp_err_t err = esp_http_client_perform(client);
    if (err == ESP_OK) {
        printf("Da gui len ThingSpeak! Khoang cach: %.2f cm\n", distance);
    } else {
        printf("Loi gui du lieu: %s\n", esp_err_to_name(err));
    }

    esp_http_client_cleanup(client);
}

void read_mpu6065(void *pvParameter){
    if (mpu6050_init() != ESP_OK){
        printf("Loi khong nhan duoc MPU6050\n");
    }
    while (1)
    {
        uint8_t reg_addr = 0x3B;
        uint8_t data[14];
        i2c_master_write_read_device(I2C_MASTER_NUM, MPU6050_ADDR, &reg_addr, 1, data, 14, 1000 / portTICK_PERIOD_MS);

        int16_t ax = (data[0] << 8 | data[1]);
        int16_t ay = (data[2] << 8 | data[3]);
        int16_t az = (data[4] << 8 | data[5]);
        int16_t gx = (data[8] << 8 | data[9]);
        int16_t gy = (data[10] << 8 | data[11]);
        int16_t gz = (data[12] << 8 | data[13]);

        float accel_x = ax / 16384.0; // đơn vị g
        float gyro_x  = gx / 131.0;   // đơn vị độ/giây
        if (fabs(accel_x) > 0.5 || fabs(ay/16384.0) > 0.5) { 
            printf("Canh bao: Hang bi nghieng!\n");
            trigger_camera_capture();
            vTaskDelay(pdMS_TO_TICKS(5000)); // Chờ 5s mới chụp tiếp để tránh rác bộ nhớ
        }
        printf("Accel: %.2f, %.2f, %.2f | Gyro: %.2f, %.2f, %.2f\n", accel_x, ay/16384.0, az/16384.0, gyro_x, gy/131.0, gz/131.0);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
    

}

void read_ultra_sensor(void *PvParameter){
    gpio_reset_pin(PIN_ECHO);
    gpio_reset_pin(PIN_TRIGGER);

    gpio_set_direction(PIN_ECHO,GPIO_MODE_INPUT);
    gpio_set_direction(PIN_TRIGGER, GPIO_MODE_OUTPUT);
    gpio_set_direction(PIN_LED1, GPIO_MODE_OUTPUT);
    int64_t last_send = -21000000;
    while(1){
        gpio_set_level(PIN_TRIGGER,0);
        esp_rom_delay_us(2);
        gpio_set_level(PIN_TRIGGER,1);
        esp_rom_delay_us(10);
        gpio_set_level(PIN_TRIGGER,0);

        uint32_t start_time = 0;
        uint32_t end_time = 0;

        while(gpio_get_level(PIN_ECHO) ==0);
        start_time = esp_timer_get_time();
        
        while(gpio_get_level(PIN_ECHO) == 1);
        end_time = esp_timer_get_time();
        

        float distance =  (float) (end_time - start_time) *  0.0343 / 2;
        if (distance < 10){
            printf("Khoang cach: %.2f cm \n", distance);
            gpio_set_level(PIN_LED1, 1);
            trigger_camera_capture();
            int64_t now = esp_timer_get_time();
            if (now - last_send > 20000000){
                write_thingspeak(distance);

                last_send = now;
            }
            
        }
        else{
            gpio_set_level(PIN_LED1, 0);
        }
        vTaskDelay(pdMS_TO_TICKS(500));

    }
}


void app_main() {
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    printf("Dang khoi tao Wi-Fi...\n");
    wifi_init();

    xTaskCreate(read_mpu6065,"Read MPU6050",4098,NULL,5,NULL);
    xTaskCreate(read_ultra_sensor, "Read Sensor", 4096, NULL,5,NULL);
}