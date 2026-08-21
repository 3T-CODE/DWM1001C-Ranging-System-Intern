#include <zephyr/kernel.h> 
#include <zephyr/drivers/gpio.h> 
#include <zephyr/drivers/uart.h> 
#include <zephyr/sys/printk.h> 

/* Include thư viện tùy chỉnh của bạn */
#include "../lib/test.h"

#define SLEEP_TIME_MS   200 

/* Lấy cấu hình chân P0.12 từ Devicetree alias "led0" */
#define LED0_NODE DT_ALIAS(led0)
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED0_NODE, gpios);

/* Lấy cấu hình thiết bị UART0 */
const struct device *const uart_dev = DEVICE_DT_GET(DT_NODELABEL(uart0));


int main(void) 
{
    
	int ret;
	uint32_t count = 0;

	/* Kiểm tra thiết bị UART trước để in log lỗi nếu có */
	if (!device_is_ready(uart_dev)) {
		/* Không dùng return 0; hãy giữ vòng lặp để quan sát */
		while (1) {
			k_msleep(1000);
		}
	}

	/* Kiểm tra thiết bị GPIO */
	if (!gpio_is_ready_dt(&led)) {
		printk("Error: GPIO device for LED is not ready!\r\n");
		while (1) {
			k_msleep(1000);
		}
	}

	/* Khởi tạo chân GPIO làm Output */
	ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE);
	if (ret < 0) {
		printk("Error %d: Failed to configure LED pin!\r\n", ret);
		while (1) {
			k_msleep(1000);
		}
	}

    printk("\r\n--- DWM1001C UART & Blinky Started (Baudrate 115200) ---\r\n"); 

    while (1) { 
        /* Gọi hàm từ thư viện của bạn */
        print_custom_message();

        ret = gpio_pin_toggle_dt(&led); 
        if (ret < 0) { 
            printk("Error toggling LED pin!\r\n"); 
        } 

        printk("DWM1001C UWB Node - Count: %d\r\n", count++); 
        k_msleep(SLEEP_TIME_MS); 
    }

    return 0; 
}