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

/* =========================================================================
 * BƯỚC 4 (MỚI): CÁC HÀM ĐỌC/GHI SPI TỔNG QUÁT 
 * (Dùng cho các thanh ghi cơ bản < 0x3F, không dùng sub-index)
 * ========================================================================= */

int dw1000_write_register(uint8_t reg_addr, const uint8_t *buffer, uint16_t length)
{
    /* Bit 7 = 1 để ra lệnh Ghi (Write), Bit 6 = 0 (Không dùng sub-index) */
    uint8_t tx_header[1];
    tx_header[0] = (reg_addr & 0x3F) | 0x80; 

    /* Bộ đệm gửi gồm 2 phần: Header (1 byte) và Dữ liệu (length byte) */
    struct spi_buf tx_buffers[] = { 
        { .buf = tx_header, .len = sizeof(tx_header) },
        { .buf = (void *)buffer, .len = length } 
    };
    struct spi_buf_set tx_set = { .buffers = tx_buffers, .count = 2 };

    /* Gọi hàm SPI Write của Zephyr */
    return spi_write_dt(&dw1000_spi_dev, &tx_set);
}

int dw1000_read_register(uint8_t reg_addr, uint8_t *buffer, uint16_t length)
{
    /* Bit 7 = 0 để ra lệnh Đọc (Read), Bit 6 = 0 (Không dùng sub-index) */
    uint8_t tx_header[1];
    tx_header[0] = (reg_addr & 0x3F);

    struct spi_buf tx_buffers[] = { { .buf = tx_header, .len = sizeof(tx_header) } };
    
    /* Bộ đệm nhận: Byte đầu tiên rỗng (vì DW1000 đang nhận Header), sau đó mới là dữ liệu */
    struct spi_buf rx_buffers[] = { 
        { .buf = NULL, .len = sizeof(tx_header) }, 
        { .buf = buffer, .len = length } 
    };

    struct spi_buf_set tx_set = { .buffers = tx_buffers, .count = 1 };
    struct spi_buf_set rx_set = { .buffers = rx_buffers, .count = 2 };

    /* Gọi hàm SPI Transceive (Vừa gửi vừa nhận) */
    return spi_transceive_dt(&dw1000_spi_dev, &tx_set, &rx_set);
}

/* =========================================================================
 * BƯỚC 5 (MỚI): CẤU HÌNH VÀ KIỂM TRA TRẠNG THÁI ANCHOR/TAG
 * ========================================================================= */

int dw1000_configure_as_anchor(uint16_t pan_id, uint16_t anchor_addr)
{
    int error_code;
    uint8_t panadr_buffer[4];
    
    /* DW1000 lưu dữ liệu theo chuẩn Little-Endian (Byte thấp truyền/lưu trước).
       Thanh ghi PANADR (0x03) gồm 4 bytes: 
       - Byte 0, 1: Short Address
       - Byte 2, 3: PAN ID 
    */
    panadr_buffer[0] = (uint8_t)(anchor_addr & 0xFF);         /* Byte thấp của Address */
    panadr_buffer[1] = (uint8_t)((anchor_addr >> 8) & 0xFF);  /* Byte cao của Address */
    
    panadr_buffer[2] = (uint8_t)(pan_id & 0xFF);              /* Byte thấp của PAN ID */
    panadr_buffer[3] = (uint8_t)((pan_id >> 8) & 0xFF);       /* Byte cao của PAN ID */
    
    /* Ghi 4 bytes này vào thanh ghi DW1000_REG_PANADR (0x03) */
    error_code = dw1000_write_register(DW1000_REG_PANADR, panadr_buffer, 4);
    
    if (error_code < 0) {
        printk("[ERR] Failed to configure Anchor PAN/Address!\n");
        return error_code;
    }
    
    printk("[INFO] DW1000 Configured -> Target Mode: ANCHOR\n");
    return 0;
}

int dw1000_configure_as_tag(uint16_t pan_id, uint16_t tag_addr)
{
    int error_code;
    uint8_t panadr_buffer[4];
    
    /* DW1000 lưu dữ liệu theo chuẩn Little-Endian (Byte thấp truyền/lưu trước).
       Thanh ghi PANADR (0x03) gồm 4 bytes: 
       - Byte 0, 1: Short Address (Địa chỉ của Tag)
       - Byte 2, 3: PAN ID 
    */
    panadr_buffer[0] = (uint8_t)(tag_addr & 0xFF);         /* Byte thấp của Address */
    panadr_buffer[1] = (uint8_t)((tag_addr >> 8) & 0xFF);  /* Byte cao của Address */
    
    panadr_buffer[2] = (uint8_t)(pan_id & 0xFF);           /* Byte thấp của PAN ID */
    panadr_buffer[3] = (uint8_t)((pan_id >> 8) & 0xFF);    /* Byte cao của PAN ID */
    
    /* Ghi 4 bytes này vào thanh ghi DW1000_REG_PANADR (0x03) */
    error_code = dw1000_write_register(DW1000_REG_PANADR, panadr_buffer, 4);
    
    if (error_code < 0) {
        printk("[ERR] Failed to configure Tag PAN/Address!\n");
        return error_code;
    }
    
    printk("[INFO] DW1000 Configured -> Target Mode: TAG\n");
    return 0;
}

void dw1000_print_status(void)
{
    int error_code;
    uint8_t panadr_buffer[4] = {0, 0, 0, 0};
    
    /* Đọc 4 bytes từ thanh ghi PANADR (0x03) ra mảng buffer */
    error_code = dw1000_read_register(DW1000_REG_PANADR, panadr_buffer, 4);
    
    if (error_code < 0) {
        printk("[ERR] Failed to read DW1000 status!\n");
        return;
    }
    
    /* Phục hồi lại số 16-bit từ các bytes (Little-Endian) */
    uint16_t current_addr = panadr_buffer[0] | (panadr_buffer[1] << 8);
    uint16_t current_pan = panadr_buffer[2] | (panadr_buffer[3] << 8);
    
/* ... (giữ nguyên phần trên của hàm dw1000_print_status) ... */
    
    printk("\n==================================================\n");
    printk("             DW1000 NODE STATUS                   \n");
    printk("==================================================\n");
    printk("- Configured PAN ID       : 0x%04X\n", current_pan);
    printk("- Configured Short Address: 0x%04X\n", current_addr);
    
    /* Dựa vào Address ta tự quy ước để in ra mode đang hoạt động:
       Quy ước: 0x00A1 là Anchor, 0x1111 là Tag */
    if (current_addr == 0x00A1) {
        printk("- Current Operating Mode  : ANCHOR MODE\n");
    } 
    else if (current_addr == 0x1111) {
        printk("- Current Operating Mode  : TAG MODE\n");
    } 
    else {
        printk("- Current Operating Mode  : UNKNOWN / NOT CONFIGURED\n");
    }
    printk("==================================================\n\n");
}


/* =========================================================================
 * BƯỚC 6 (MỚI): CÁC HÀM GIAO TIẾP DỮ LIỆU (TRX_OFF, TX, RX)
 * ========================================================================= */

int dw1000_force_trx_off(void)
{
    int error_code;
    
    /* Thanh ghi Điều khiển Hệ thống DW1000_REG_SYS_CTRL (0x0D) có độ dài 4 bytes.
       Để tắt bộ thu/phát, ta cần set bit TRXOFF. Bit này nằm ở vị trí bit số 6 
       của byte đầu tiên (tương đương giá trị 0x40). */
    uint8_t sys_ctrl_buffer[4] = {0x40, 0x00, 0x00, 0x00};

    error_code = dw1000_write_register(DW1000_REG_SYS_CTRL, sys_ctrl_buffer, 4);
    
    if (error_code < 0) {
        printk("[ERR] Failed to force TRX OFF!\n");
        return error_code;
    }
    
    return 0;
}

int dw1000_transmit_data(const uint8_t *tx_data, uint16_t data_length)
{
    int error_code;

    /* 1. Đảm bảo chip đang ở trạng thái Idle trước khi đưa dữ liệu vào phát */
    dw1000_force_trx_off();

    /* 2. Ghi dữ liệu vào thanh ghi Bộ đệm Phát DW1000_REG_TX_BUFFER (0x09) */
    error_code = dw1000_write_register(DW1000_REG_TX_BUFFER, tx_data, data_length);
    if (error_code < 0) {
        printk("[ERR] Failed to write to TX Buffer!\n");
        return error_code;
    }

    /* 3. Cấu hình độ dài khung truyền vào thanh ghi DW1000_REG_TX_FCTRL (0x08)
       Thanh ghi này dài 5 bytes. 7 bit thấp của độ dài nằm ở Byte 0, 
       còn 3 bit cao của độ dài nằm ở phần thấp của Byte 1. */
    uint8_t tx_fctrl_buffer[5] = {0, 0, 0, 0, 0};
    tx_fctrl_buffer[0] = (uint8_t)(data_length & 0xFF);
    tx_fctrl_buffer[1] = (uint8_t)((data_length >> 8) & 0x07);

    error_code = dw1000_write_register(DW1000_REG_TX_FCTRL, tx_fctrl_buffer, 5);
    if (error_code < 0) {
        printk("[ERR] Failed to configure TX Frame Control!\n");
        return error_code;
    }

    /* 4. Ra lệnh bắt đầu phát bằng cách set cờ TXSTRT trong DW1000_REG_SYS_CTRL (0x0D).
       Cờ này là bit số 1 của byte đầu tiên (tương đương giá trị 0x02). */
    uint8_t sys_ctrl_buffer[4] = {0x02, 0x00, 0x00, 0x00};
    
    error_code = dw1000_write_register(DW1000_REG_SYS_CTRL, sys_ctrl_buffer, 4);
    if (error_code < 0) {
        printk("[ERR] Failed to start transmission!\n");
        return error_code;
    }

    printk("[INFO] Transmission triggered (%d bytes)\n", data_length);
    return 0;
}

int dw1000_enable_rx(void)
{
    int error_code;

    /* 1. Đảm bảo chip đang ở trạng thái Idle an toàn */
    dw1000_force_trx_off();

    /* 2. Ra lệnh bật bộ thu bằng cách set cờ RXENAB trong DW1000_REG_SYS_CTRL (0x0D).
       Cờ này nằm ở bit số 8 của thanh ghi (tức là bit số 0 của Byte thứ 2). */
    uint8_t sys_ctrl_buffer[4] = {0x00, 0x01, 0x00, 0x00};
    
    error_code = dw1000_write_register(DW1000_REG_SYS_CTRL, sys_ctrl_buffer, 4);
    if (error_code < 0) {
        printk("[ERR] Failed to enable RX mode!\n");
        return error_code;
    }

    printk("[INFO] RX mode enabled. Listening for packets...\n");
    return 0;
}


// Test
/* =========================================================================
 * BƯỚC 7 (MỚI): CÁC HÀM MẪU TẦNG ỨNG DỤNG (APPLICATION LAYER)
 * ========================================================================= */

int dw1000_send_hello_message(void)
{
    int error_code;
    
    /* 1. Khai báo mảng chứa chuỗi ký tự cần gửi.
       Lưu ý: Chuỗi "Hello" gồm 5 ký tự chữ cái, cộng thêm 1 ký tự 
       kết thúc chuỗi '\0' (Null terminator) mặc định của C.
       Do đó, tổng độ dài (sizeof) sẽ là 6 bytes. */
    const uint8_t hello_msg[] = "Hello";
    uint16_t msg_length = sizeof(hello_msg);

    /* 2. Gọi hàm truyền dữ liệu cơ bản để đưa mảng này xuống chip DW1000 */
    error_code = dw1000_transmit_data(hello_msg, msg_length);

    /* 3. Kiểm tra kết quả */
    if (error_code < 0) {
        printk("[APP ERR] Failed to send 'Hello' message!\n");
        return error_code;
    }

    printk("[APP INFO] Successfully triggered sending 'Hello' message (Length: %d bytes).\n", msg_length);
    return 0;
}

/* =========================================================================
 * CÁC HÀM XỬ LÝ NHẬN DỮ LIỆU (RX POLLING)
 * ========================================================================= */

int dw1000_receive_data_polling(uint8_t *rx_buffer, uint16_t *length)
{
    uint8_t sys_status[5] = {0};
    uint8_t rx_finfo[4] = {0};

    /* 1. Đọc thanh ghi Trạng thái Hệ thống SYS_STATUS (0x0F)[cite: 54] */
    dw1000_read_register(DW1000_REG_SYS_STATUS, sys_status, 5);

    /* 2. Kiểm tra cờ RXFCG (Receive Frame CRC Good) báo hiệu nhận thành công.
       DW1000 lưu dữ liệu Little-Endian. RXFCG nằm ở Bit 14 (Tức là bit 6 của Byte 1, giá trị 0x40). */
    if ((sys_status[1] & 0x40) != 0x40) {
        return -1; /* Chưa nhận được dữ liệu hợp lệ, thoát sớm */
    }

    /* 3. Đọc độ dài gói tin từ thanh ghi RX_FINFO (0x10)[cite: 54] */
    dw1000_read_register(DW1000_REG_RX_FINFO, rx_finfo, 4);
    
    /* 7 bit thấp của Byte 0 chứa độ dài khung dữ liệu thực tế */
    *length = rx_finfo[0] & 0x7F;

    /* 4. Lấy dữ liệu thực tế từ bộ đệm RX_BUFFER (0x11)[cite: 54] */
    dw1000_read_register(DW1000_REG_RX_BUFFER, rx_buffer, *length);

    /* 5. Xóa cờ báo hiệu trong SYS_STATUS để DW1000 sẵn sàng cho lần nhận sau.
       Theo Datasheet, để xóa cờ, ta phải GHI đè giá trị 1 vào chính bit đó.
       Ta xóa cờ RXDFR (Bit 13 - 0x20) và RXFCG (Bit 14 - 0x40) -> 0x20 | 0x40 = 0x60 */
    uint8_t clear_status[4] = {0, 0, 0, 0};
    clear_status[1] = 0x60; 
    dw1000_write_register(DW1000_REG_SYS_STATUS, clear_status, 4);

    return 0; /* Đã nhận và đọc thành công */
}

void dw1000_poll_and_print_rx_message(void)
{
    uint8_t rx_buf[128] = {0}; /* Khai báo buffer tạm đủ lớn để chứa chuỗi */
    uint16_t rx_len = 0;
    int err;

    /* Hỏi xem có dữ liệu không */
    err = dw1000_receive_data_polling(rx_buf, &rx_len);
    
    if (err == 0) {
        /* In trực tiếp dữ liệu (mảng byte) ra Terminal dưới dạng chuỗi (String) */
        printk("\n[APP RX SUCCESS] Received %d bytes: %s\n", rx_len, rx_buf);
        
        /* Chú ý quan trọng: Sau khi đọc xong một gói tin, mạch thu sẽ tự tắt.
           Ta cần phải gọi lại hàm bật RX để lắng nghe tiếp! */
        dw1000_enable_rx(); 
    }
}
