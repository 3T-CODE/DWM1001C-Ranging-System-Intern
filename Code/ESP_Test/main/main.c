#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_log.h"

// --- Định nghĩa cho LED ---
#define LED_PIN            GPIO_NUM_8 

// --- Định nghĩa cho UART ---
#define TXD_PIN            GPIO_NUM_21
#define RXD_PIN            GPIO_NUM_20
#define UART_PORT_NUM      UART_NUM_1
#define UART_BAUD_RATE     115200
#define BUF_SIZE           1024

static const char *TAG = "APP_MAIN";

// Task chuyên biệt để xử lý đọc UART liên tục
void uart_task(void *arg)
{
    // Cấu hình UART
    uart_config_t uart_config = {
        .baud_rate = UART_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    uart_param_config(UART_PORT_NUM, &uart_config);
    uart_set_pin(UART_PORT_NUM, TXD_PIN, RXD_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    uart_driver_install(UART_PORT_NUM, BUF_SIZE * 2, 0, 0, NULL, 0);

    uint8_t *data = (uint8_t *) malloc(BUF_SIZE);

    ESP_LOGI(TAG, "Đã khởi tạo UART1 ở chân RX=%d, TX=%d", RXD_PIN, TXD_PIN);

    while (1) {
        // Chờ và đọc dữ liệu từ UART
        int len = uart_read_bytes(UART_PORT_NUM, data, BUF_SIZE - 1, 20 / portTICK_PERIOD_MS);
        
        if (len > 0) {
            data[len] = '\0'; // Thêm ký tự kết thúc chuỗi
            ESP_LOGI(TAG, "UART Nhận (%d bytes): %s", len, (char *)data);
        }
    }
}

void app_main(void)
{
    // 1. Tạo task chạy ngầm cho UART để không chặn luồng chính
    // Thông số: Tên hàm, Tên task, Kích thước RAM (4096), Tham số truyền, Mức độ ưu tiên (10), Handle
    xTaskCreate(uart_task, "uart_task", 4096, NULL, 10, NULL);

    // 2. Cấu hình chân LED
    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);
    
    ESP_LOGI(TAG, "Bắt đầu nháy LED ở chân %d...", LED_PIN);

    // 3. Vòng lặp chính dùng để nháy LED
    while (1) {
        gpio_set_level(LED_PIN, 1);
        vTaskDelay(pdMS_TO_TICKS(300));

        gpio_set_level(LED_PIN, 0);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}