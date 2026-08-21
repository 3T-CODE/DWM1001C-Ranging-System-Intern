#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/sys/printk.h>
#include "../lib/DWM1000.h"

#define SLEEP_TIME_MS   500

/* Lấy cấu hình chân P0.12 từ Devicetree alias "led0" */
#define LED0_NODE DT_ALIAS(led0)
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED0_NODE, gpios);

/* Lấy cấu hình thiết bị UART0 */
const struct device *const uart_dev = DEVICE_DT_GET(DT_NODELABEL(uart0));

int main(void)
{
	int ret;
	uint32_t count = 0;

	/* Kiểm tra thiết bị GPIO */
	if (!gpio_is_ready_dt(&led)) {
		return 0;
	}

	/* Kiểm tra thiết bị UART */
	if (!device_is_ready(uart_dev)) {
		return 0;
	}

	/* Khởi tạo chân GPIO làm Output */
	ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE);
	if (ret < 0) {
		return 0;
	}

	// Trong file main.c
	if (dwm1000_init() != 0) {
		printk("Lỗi: Không thể khởi tạo DW1000!\n");
		return 0;
	}
	printk("\r\n--- DWM1001C UART & Blinky Started (Baudrate 115200) ---\r\n");

	while (1) {
		/* Đảo trạng thái LED */
		ret = gpio_pin_toggle_dt(&led);
		if (ret < 0) {
			return 0;
		}

		/* Gửi chuỗi ký tự qua UART mỗi khi LED đảo trạng thái */
		printk("DWM1001C UWB Node - Count: %d\r\n", count++);

		k_msleep(SLEEP_TIME_MS);
	}

	return 0;
}