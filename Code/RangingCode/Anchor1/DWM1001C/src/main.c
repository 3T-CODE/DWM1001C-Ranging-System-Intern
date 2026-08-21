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



        /* [LƯU Ý] Nếu nạp cho Board 2, hãy sửa thành CẤU HÌNH ANCHOR[cite: 51] */
        if (dw1000_configure_as_anchor(DW1000_PAN_ID, DW1000_ANCHOR_ADDR) < 0) {
            printk("[APP ERR] Failed to set Anchor Mode!\r\n");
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


/* Global variables */
uint8_t rx_buf[128] = {0}; /* Khai báo buffer tạm đủ lớn để chứa chuỗi */
int ret;
uint16_t rx_len = 0;
int err;
uint8_t sys_status[5] = {0};

int main(void) 
{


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

 /* BƯỚC KHỞI TẠO BỔ SUNG: Bật chế độ lắng nghe (RX) TRƯỚC khi vào vòng lặp vô tận */
    printk("Starting RX mode to listen for 'Hello' messages...\r\n");
    dw1000_enable_rx();


    while (1) { 
        /* Gọi hàm từ thư viện cũ của bạn */
        //print_custom_message();

        // /* Nháy LED */
        // ret = gpio_pin_toggle_dt(&led); 
        // if (ret < 0) { 
        //     printk("Error toggling LED pin!\r\n"); 
        // } 

        /* ========================================================
           GỌI HÀM KIỂM TRA DỮ LIỆU NHẬN ĐƯỢC
           ======================================================== */



        /* Hỏi xem có dữ liệu không */
        err = dw1000_receive_data_polling(rx_buf, &rx_len);
        
        if (err == 0) {
            /* In trực tiếp dữ liệu (mảng byte) ra Terminal dưới dạng chuỗi (String) */
            printk("\n[APP RX SUCCESS] Received %d bytes: %s\n", rx_len, rx_buf);
            
            /* Chú ý quan trọng: Sau khi đọc xong một gói tin, mạch thu sẽ tự tắt.
            Ta cần phải gọi lại hàm bật RX để lắng nghe tiếp! */
            dw1000_enable_rx(); 
        }
        /* ======================================================== */

        /* Giảm k_msleep xuống để vòng lặp quét (poll) thanh ghi nhanh hơn, 
           tránh việc bỏ lỡ (miss) gói tin do chip ngủ quá lâu. */
        
        
 

    }

    return 0; 
}