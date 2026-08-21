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

#endif /* DW1000_I_H */