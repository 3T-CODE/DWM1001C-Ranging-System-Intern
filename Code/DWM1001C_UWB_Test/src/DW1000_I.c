#include "../lib/DW1000_I.h"
#include <zephyr/sys/printk.h>

/* Lấy cấu hình thiết bị SPI và chân Reset từ DeviceTree */
#define DW1000_SPI_NODE DT_NODELABEL(dw1000)
static const struct spi_dt_spec dw1000_spi_dev = SPI_DT_SPEC_GET(DW1000_SPI_NODE, SPI_WORD_SET(8) | SPI_TRANSFER_MSB, 0);

#define DW1000_RST_NODE DT_ALIAS(dw_rst)
static const struct gpio_dt_spec dw1000_rst_pin = GPIO_DT_SPEC_GET(DW1000_RST_NODE, gpios);

/* =========================================================================
 * BƯỚC 1: KHỞI TẠO VÀ RESET PHẦN CỨNG (Tham khảo phần Power-Up & Init)
 * ========================================================================= */
int dw1000_hardware_init(void)
{
    int error_code;

    /* 1.1 Kiểm tra thiết bị SPI đã sẵn sàng chưa */
    if (!spi_is_ready_dt(&dw1000_spi_dev)) {
        printk("[ERR] SPI device is not ready! Check app.overlay.\n");
        /* DEBUG: Nếu lỗi ở đây, kiểm tra lại syntax trong app.overlay có đúng spi1 không */
        return -1;
    }

    /* 1.2 Kiểm tra cấu hình chân Reset */
    if (!gpio_is_ready_dt(&dw1000_rst_pin)) {
        printk("[ERR] Reset GPIO is not ready!\n");
        return -2;
    }

    /* 1.3 Cấu hình chân Reset làm Output (Kéo xuống LOW để reset chip) */
    error_code = gpio_pin_configure_dt(&dw1000_rst_pin, GPIO_OUTPUT_ACTIVE);
    if (error_code < 0) {
        printk("[ERR] Failed to configure Reset pin!\n");
        return error_code;
    }

    /* 1.4 Thực hiện Hardware Reset 
       Datasheet quy định: Kéo RSTn xuống mức thấp, sau đó thả ra (trở kháng cao) 
       để chip đi vào trạng thái INIT. 
    */
    printk("[INFO] Resetting DW1000...\n");
    gpio_pin_set_dt(&dw1000_rst_pin, 1); /* Active Low -> Kéo xuống 0V */
    k_msleep(5);                         /* Giữ reset vài ms để đảm bảo */
    
    /* Chuyển pin thành Input (Trở kháng cao) để Release Reset, tránh tranh chấp logic */
    gpio_pin_configure_dt(&dw1000_rst_pin, GPIO_INPUT);
    
    /* Chờ dao động thạch anh 38.4 MHz ổn định (khoảng 2-3ms theo datasheet) */
    k_msleep(5); 
    
    printk("[INFO] DW1000 Hardware Init Completed (Chip is in INIT state).\n");
    return 0;
}

/* =========================================================================
 * BƯỚC 2: KIỂM TRA KẾT NỐI BẰNG CÁCH ĐỌC DEVICE ID (Thanh ghi 0x00)
 * ========================================================================= */
int dw1000_verify_device_id(void)
{
    int error_code;
    uint32_t device_id_read = 0;
    
    /* SPI Header cho lệnh đọc Register 0x00: 
       Bit 7 = 0 (Read), Bit 6 = 0 (No sub-index), Bit 5-0 = 0x00 */
    uint8_t tx_header[1] = { DW1000_REG_DEV_ID };
    uint8_t rx_buffer[4] = { 0, 0, 0, 0 };

    struct spi_buf tx_buffers[] = { { .buf = tx_header, .len = sizeof(tx_header) } };
    struct spi_buf rx_buffers[] = { 
        { .buf = NULL, .len = sizeof(tx_header) }, /* Bỏ qua byte đầu tiên vì DW1000 đang nhận Header */
        { .buf = rx_buffer, .len = sizeof(rx_buffer) } /* Đọc 4 bytes dữ liệu ID */
    };

    struct spi_buf_set tx_set = { .buffers = tx_buffers, .count = 1 };
    struct spi_buf_set rx_set = { .buffers = rx_buffers, .count = 2 };

    /* Thực hiện giao dịch SPI */
    error_code = spi_transceive_dt(&dw1000_spi_dev, &tx_set, &rx_set);
    
    if (error_code < 0) {
        printk("[ERR] SPI transaction failed during Device ID read! Error: %d\n", error_code);
        /* DEBUG: Dùng máy hiện sóng/Logic Analyzer kẹp vào chân P0.17 (CS) và P0.16 (SCK) xem có xung không */
        return error_code;
    }

    /* Ghép 4 bytes nhận được thành số 32-bit (DW1000 truyền theo Little-Endian) */
    device_id_read = (rx_buffer[3] << 24) | (rx_buffer[2] << 16) | (rx_buffer[1] << 8) | rx_buffer[0];

    printk("[INFO] DW1000 Device ID read: 0x%08X\n", device_id_read);

    if (device_id_read == DW1000_EXPECTED_ID) {
        printk("[SUCCESS] DW1000 connection verified!\n");
        return 0;
    } else {
        printk("[ERR] Unknown Device ID! Check wiring or SPI mode.\n");
        /* DEBUG: Nếu ra 0xFFFFFFFF hoặc 0x00000000, kiểm tra lại dây MISO (P0.18) hoặc chân hàn chip */
        return -3;
    }
}

/* =========================================================================
 * BƯỚC 3: ĐỌC TIMESTAMP HỆ THỐNG (Thanh ghi 0x06 - 40 bit)
 * Chú ý: Đây là thanh ghi đếm thời gian nội bộ, dùng để test đọc dữ liệu dài.
 * ========================================================================= */
int dw1000_read_system_timestamp(uint8_t *buffer_40bit)
{
    int error_code;
    
    /* SPI Header: Đọc Register 0x06. Bit 7 = 0, Bit 6 = 0, Bits 5-0 = 0x06 */
    uint8_t tx_header[1] = { DW1000_REG_SYS_TIME };

    struct spi_buf tx_buffers[] = { { .buf = tx_header, .len = sizeof(tx_header) } };
    struct spi_buf rx_buffers[] = { 
        { .buf = NULL, .len = sizeof(tx_header) }, /* Bỏ qua 1 byte lúc gửi Header */
        { .buf = buffer_40bit, .len = 5 }          /* Nhận 5 bytes (40-bit) */
    };

    struct spi_buf_set tx_set = { .buffers = tx_buffers, .count = 1 };
    struct spi_buf_set rx_set = { .buffers = rx_buffers, .count = 2 };

    /* Giao dịch SPI (Clock mặc định đang ở 2MHz theo cấu hình DeviceTree) */
    error_code = spi_transceive_dt(&dw1000_spi_dev, &tx_set, &rx_set);

    if (error_code < 0) {
        printk("[ERR] Failed to read System Timestamp! Error: %d\n", error_code);
        return error_code;
    }

    return 0; /* Thành công, dữ liệu đã được nạp vào buffer_40bit */
}