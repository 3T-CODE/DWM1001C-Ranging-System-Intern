#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>

#define SLEEP_TIME_MS   1000

/* Lấy cấu hình 4 LED từ Devicetree */
static const struct gpio_dt_spec leds[] = {
	GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios),
	GPIO_DT_SPEC_GET(DT_ALIAS(led1), gpios),
	GPIO_DT_SPEC_GET(DT_ALIAS(led2), gpios),
	GPIO_DT_SPEC_GET(DT_ALIAS(led3), gpios),
};

#define NUM_LEDS ARRAY_SIZE(leds)

int main(void)
{
	int ret;

	/* Khởi tạo cấu hình OUTPUT cho tất cả 4 LED và tắt chúng lúc ban đầu */
	for (int i = 0; i < NUM_LEDS; i++) {
		if (!gpio_is_ready_dt(&leds[i])) {
			return 0;
		}
		ret = gpio_pin_configure_dt(&leds[i], GPIO_OUTPUT_INACTIVE);
		if (ret < 0) {
			return 0;
		}
	}

	int current_led = 0;

	while (1) {
		/* Bật LED hiện tại */
		gpio_pin_set_dt(&leds[current_led], 1);

		/* Chờ 1 giây (1000 ms) */
		k_msleep(SLEEP_TIME_MS);

		/* Tắt LED hiện tại */
		gpio_pin_set_dt(&leds[current_led], 0);

		/* Chuyển sang LED tiếp theo (chạy vòng lặp từ 0 -> 3) */
		current_led = (current_led + 1) % NUM_LEDS;
	}

	return 0;
}