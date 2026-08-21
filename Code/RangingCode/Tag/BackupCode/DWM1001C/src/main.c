#include <zephyr/kernel.h> 
#include <zephyr/drivers/gpio.h> 
#include <zephyr/drivers/uart.h> 
#include <zephyr/sys/printk.h> 
#include <stdbool.h>

/* Include thư viện tùy chỉnh của bạn */
#include "../lib/test.h"
#include "../lib/DW1000_I.h"

#define SLEEP_TIME_MS   100 

/* Lấy cấu hình chân P0.12 từ Devicetree alias "led0" */
#define LED0_NODE DT_ALIAS(led0)
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED0_NODE, gpios);

/* Lấy cấu hình thiết bị UART0 */
const struct device *const uart_dev = DEVICE_DT_GET(DT_NODELABEL(uart0));

/* =========================================================================
 * HÀM RIÊNG GỌI CÁC HÀM TỪ THƯ VIỆN DW1000 VÀ TRẢ VỀ TIMESTAMP 40-BIT
 * ========================================================================= */
uint64_t get_and_init_dw1000_timestamp(void)
{
    /* Cờ tĩnh (static) giúp ghi nhớ trạng thái khởi tạo giữa các lần gọi hàm.
       Đảm bảo chỉ reset và verify ID ở lần gọi đầu tiên. */
    static bool is_initialized = false;
    
    if (!is_initialized) {
        printk("\r\n--- Initializing DW1000 ---\r\n");
        /* Gọi hàm khởi tạo phần cứng (Reset chip) */
        if (dw1000_hardware_init() < 0) {
            printk("[APP ERR] Failed to init DW1000 hardware!\r\n");
            return 0;
        }
        
        /* Gọi hàm kiểm tra Device ID */
        if (dw1000_verify_device_id() < 0) {
            printk("[APP ERR] Failed to verify DW1000 Device ID!\r\n");
            return 0;
        }



		/* [CODE MỚI] CẤU HÌNH TAG DỰA TRÊN HẰNG SỐ TRONG THƯ VIỆN */
        if (dw1000_configure_as_tag(DW1000_PAN_ID, DW1000_TAG_ADDR) < 0) {
            printk("[APP ERR] Failed to set Tag Mode!\r\n");
            return 0;
        }
        
        /* [CODE MỚI] ĐỌC LẠI CHIP VÀ IN TRẠNG THÁI RA TERMINAL */
        dw1000_print_status();   


        is_initialized = true; /* Đánh dấu đã khởi tạo thành công */
    }

    /* Khai báo mảng 5 byte để hứng dữ liệu System Time 40-bit */
    uint8_t ts_buffer[5] = {0};
    
    /* Gọi hàm đọc timestamp */
    if (dw1000_read_system_timestamp(ts_buffer) == 0) {
        /* Chuyển mảng 5 byte (Little-Endian) thành số nguyên 64-bit để dễ tính toán/in ấn */
        uint64_t timestamp = 0;
        timestamp |= ((uint64_t)ts_buffer[4] << 32);
        timestamp |= ((uint64_t)ts_buffer[3] << 24);
        timestamp |= ((uint64_t)ts_buffer[2] << 16);
        timestamp |= ((uint64_t)ts_buffer[1] << 8);
        timestamp |= ((uint64_t)ts_buffer[0]);
        
        return timestamp;
    }

    /* Trả về 0 nếu việc đọc qua SPI thất bại */
    return 0;
}


int main(void) 
{

	int ret;
	uint64_t timestamp = 0;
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
        /* Gọi hàm từ thư viện cũ của bạn */
        print_custom_message();

        /* Nháy LED */
        ret = gpio_pin_toggle_dt(&led); 
        if (ret < 0) { 
            printk("Error toggling LED pin!\r\n"); 
        } 

        /* Lấy System Time từ DW1000 và in ra Terminal */
        uint64_t sys_time = get_and_init_dw1000_timestamp();
        
        /* Dùng %llu (unsigned long long) để in số nguyên 64-bit bằng printk */
        printk("DW1000 System Timestamp: %llu\r\n", (unsigned long long)sys_time);

        /* ========================================================
           [CHỖ CẦN THÊM] GỌI HÀM PHÁT CHỮ "HELLO" QUA UWB
           ======================================================== */
        if (dw1000_send_hello_message() < 0) {
            printk("-> UWB TX Failed at count %d\r\n", count);
        }
        /* ======================================================== */

        printk("DWM1001C UWB Node - Count: %d\r\n", count++); 
        printk("--------------------------------------------------\r\n");
        
        k_msleep(SLEEP_TIME_MS); 

    }

    return 0; 
}