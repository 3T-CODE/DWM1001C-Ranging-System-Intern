#ifndef DW1000_I_H
#define DW1000_I_H

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/drivers/gpio.h>

#include "DW1000_I_CONST.h" /* Include các định nghĩa thanh ghi và hằng số */

/* =========================================================================
 * ĐỊNH NGHĨA THANH GHI DỰA THEO DATASHEET DW1000
 * ========================================================================= */
#define DW1000_REG_DEV_ID     0x00  /* Thanh ghi chứa Device ID (Độ dài: 4 bytes) */
#define DW1000_REG_SYS_TIME   0x06  /* Thanh ghi chứa System Time (Độ dài: 5 bytes - 40 bit) */
#define DW1000_EXPECTED_ID    0xDECA0130 /* Giá trị ID chuẩn của chip Decawave DW1000 */

/* =========================================================================
 * KHAI BÁO HÀM (API)
 * ========================================================================= */

/**
 * @brief Khởi tạo giao tiếp phần cứng (Reset chip và khởi tạo SPI).
 * @return 0 nếu thành công, số âm nếu có lỗi.
 */
int dw1000_hardware_init(void);

/**
 * @brief Đọc Device ID để xác nhận giao tiếp SPI hoạt động.
 * @return 0 nếu đọc đúng ID (0xDECA0130), số âm nếu lỗi hoặc sai ID.
 */
int dw1000_verify_device_id(void);

/**
 * @brief Đọc System Timestamp hiện tại của DW1000.
 * @param buffer_40bit: Con trỏ tới mảng 5 bytes để lưu dữ liệu thời gian 40-bit.
 * @return 0 nếu thành công, số âm nếu lỗi SPI.
 */
int dw1000_read_system_timestamp(uint8_t *buffer_40bit);


/* =========================================================================
 * CÁC HÀM MỚI BỔ SUNG CHO CHỨC NĂNG ANCHOR
 * ========================================================================= */

/**
 * @brief Hàm ghi dữ liệu xuống một thanh ghi bất kỳ của DW1000.
 * @param reg_addr: Địa chỉ thanh ghi (Ví dụ: 0x03)
 * @param buffer: Mảng chứa dữ liệu cần ghi
 * @param length: Số lượng byte cần ghi
 */
int dw1000_write_register(uint8_t reg_addr, const uint8_t *buffer, uint16_t length);

/**
 * @brief Hàm đọc dữ liệu từ một thanh ghi bất kỳ của DW1000.
 * @param reg_addr: Địa chỉ thanh ghi
 * @param buffer: Mảng để hứng dữ liệu đọc về
 * @param length: Số lượng byte cần đọc
 */
int dw1000_read_register(uint8_t reg_addr, uint8_t *buffer, uint16_t length);

/**
 * @brief Cấu hình DW1000 thành Anchor bằng cách cài đặt PAN ID và Short Address.
 * @param pan_id: Mã mạng (PAN ID) dùng chung cho cả hệ thống (VD: 0xDECA)
 * @param anchor_addr: Địa chỉ riêng của Anchor này (VD: 0x00A1)
 */
int dw1000_configure_as_anchor(uint16_t pan_id, uint16_t anchor_addr);

/**
 * @brief Đọc cấu hình hiện tại trong chip và in ra UART xem đang ở mode gì.
 */


/**
 * @brief Cấu hình DW1000 thành Tag bằng cách cài đặt PAN ID và Short Address.
 * @param pan_id: Mã mạng (PAN ID) dùng chung cho cả hệ thống (VD: 0xDECA)
 * @param tag_addr: Địa chỉ riêng của Tag này (VD: 0x1111)
 */
int dw1000_configure_as_tag(uint16_t pan_id, uint16_t tag_addr);


void dw1000_print_status(void);

/* =========================================================================
 * CÁC HÀM TÍNH NĂNG GIAO TIẾP DỮ LIỆU (TX / RX)
 * ========================================================================= */

/**
 * @brief Ép DW1000 tắt mọi hoạt động Thu/Phát (TRX) để về trạng thái Idle.
 * Cần gọi hàm này trước khi cấu hình một lệnh TX hoặc RX mới.
 * @return 0 nếu thành công, số âm nếu lỗi SPI.
 */
int dw1000_force_trx_off(void);

/**
 * @brief Gửi một mảng dữ liệu qua sóng UWB.
 * @param tx_data: Con trỏ trỏ tới mảng dữ liệu cần gửi.
 * @param data_length: Số lượng byte dữ liệu cần gửi.
 * @return 0 nếu thành công, số âm nếu lỗi SPI.
 */
int dw1000_transmit_data(const uint8_t *tx_data, uint16_t data_length);

/**
 * @brief Đưa thiết bị vào chế độ sẵn sàng nhận dữ liệu (Receive Mode).
 * @return 0 nếu thành công, số âm nếu lỗi SPI.
 */
int dw1000_enable_rx(void);

//Test function
/**
 * @brief Hàm mẫu ở tầng ứng dụng, dùng để gửi chuỗi ký tự "Hello" qua sóng UWB.
 * Hàm này gọi trực tiếp hàm dw1000_transmit_data() ở bên dưới.
 * @return 0 nếu thành công, số âm nếu có lỗi SPI.
 */
int dw1000_send_hello_message(void);

/**
 * @brief Đọc dữ liệu từ bộ đệm RX nếu DW1000 báo đã nhận thành công.
 * @param rx_buffer: Mảng chứa dữ liệu nhận được.
 * @param length: Con trỏ lưu độ dài dữ liệu nhận được.
 * @return 0 nếu có dữ liệu và đọc thành công, -1 nếu không có.
 */
int dw1000_receive_data_polling(uint8_t *rx_buffer, uint16_t *length);

/**
 * @brief Hàm tầng ứng dụng: Liên tục kiểm tra xem có ai gửi "Hello" không.
 * Nếu có, in ra Terminal và tự động bật lại chế độ nhận.
 */
void dw1000_poll_and_print_rx_message(void);


#endif /* DW1000_I_H */