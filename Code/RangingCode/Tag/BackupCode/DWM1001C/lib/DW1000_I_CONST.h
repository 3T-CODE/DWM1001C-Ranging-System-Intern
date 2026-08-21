#ifndef DW1000_I_CONST_H
#define DW1000_I_CONST_H

/* =========================================================================
 * BẢNG ĐỊA CHỈ THANH GHI CHÍNH (MAIN REGISTER MAP) CỦA DW1000
 * Lưu ý: Một số thanh ghi có các thanh ghi con (sub-registers) được truy cập 
 *        thông qua cơ chế Sub-Addressing (Thêm index vào Header SPI).
 * ========================================================================= */

/* [0x00] Device Identifier - ID của chip (0xDECA0130) */
#define DW1000_REG_DEV_ID           0x00  /* Độ dài: 4 bytes */

/* [0x01] Extended Unique Identifier - Địa chỉ MAC 64-bit */
#define DW1000_REG_EUI              0x01  /* Độ dài: 8 bytes */

/* [0x03] PAN Identifier and Short Address - ID của mạng PAN và địa chỉ ngắn 16-bit */
#define DW1000_REG_PANADR           0x03  /* Độ dài: 4 bytes */

/* [0x04] System Configuration - Cấu hình hệ thống chung (Role, Polarity,...) */
#define DW1000_REG_SYS_CFG          0x04  /* Độ dài: 4 bytes */

/* [0x06] System Time - Thời gian hệ thống hiện tại (System Timestamp) */
#define DW1000_REG_SYS_TIME         0x06  /* Độ dài: 5 bytes (40-bit) */

/* [0x08] Transmit Frame Control - Cấu hình khung truyền (Độ dài gói, PRF, Ranging...) */
#define DW1000_REG_TX_FCTRL         0x08  /* Độ dài: 5 bytes */

/* [0x09] Transmit Data Buffer - Bộ đệm chứa dữ liệu chuẩn bị phát */
#define DW1000_REG_TX_BUFFER        0x09  /* Độ dài: Lên đến 1024 bytes */

/* [0x0A] Delayed Send or Receive Time - Hẹn giờ phát/thu gói tin */
#define DW1000_REG_DX_TIME          0x0A  /* Độ dài: 5 bytes (40-bit) */

/* [0x0C] Receive Frame Wait Timeout - Thời gian chờ timeout khi nhận gói tin */
#define DW1000_REG_RX_FWTO          0x0C  /* Độ dài: 2 bytes */

/* [0x0D] System Control Register - Điều khiển hệ thống (Kích hoạt TX, RX, Force TRX_OFF...) */
#define DW1000_REG_SYS_CTRL         0x0D  /* Độ dài: 4 bytes */

/* [0x0E] System Event Mask Register - Bật/Tắt ngắt (IRQ) cho các sự kiện */
#define DW1000_REG_SYS_MASK         0x0E  /* Độ dài: 4 bytes */

/* [0x0F] System Event Status Register - Trạng thái các sự kiện (TX Done, RX Done, Error...) */
#define DW1000_REG_SYS_STATUS       0x0F  /* Độ dài: 5 bytes */

/* [0x10] RX Frame Information - Thông tin gói tin vừa nhận (Độ dài payload, lỗi CRC...) */
#define DW1000_REG_RX_FINFO         0x10  /* Độ dài: 4 bytes */

/* [0x11] Receive Data Buffer - Bộ đệm chứa dữ liệu vừa nhận được */
#define DW1000_REG_RX_BUFFER        0x11  /* Độ dài: Lên đến 1024 bytes */

/* [0x13] RX Frame Quality - Đánh giá chất lượng tín hiệu của gói nhận (LDE, RSSI) */
#define DW1000_REG_RX_FQUAL         0x13  /* Độ dài: 8 bytes */

/* [0x14] Receiver Time Tracking Interval - Chu kỳ bám theo thời gian tín hiệu nhận */
#define DW1000_REG_RX_TTCKI         0x14  /* Độ dài: 4 bytes */

/* [0x15] Transmit Time Stamp - Nhãn thời gian (Timestamp) lúc gói tin được phát đi */
#define DW1000_REG_TX_TIME          0x15  /* Độ dài: 5 bytes (40-bit) */

/* [0x17] Receive Time Stamp - Nhãn thời gian (Timestamp) lúc gói tin được nhận */
#define DW1000_REG_RX_TIME          0x17  /* Độ dài: 14 bytes (Chứa nhiều thông tin thời gian con) */

/* [0x18] Transmit MAC Frame Control - Điều khiển khung MAC khi phát */
#define DW1000_REG_TX_ANTD          0x18  /* Độ dài: 2 bytes (Độ trễ anten TX) */

/* [0x19] System State and Control / TX Power Control - Cấu hình công suất phát */
#define DW1000_REG_TX_POWER         0x19  /* Độ dài: 4 bytes */

/* [0x1A] Channel Control - Cấu hình kênh RF (Channel), Preamble Code, PRF */
#define DW1000_REG_CHAN_CTRL        0x1A  /* Độ dài: 4 bytes */

/* [0x1F] Transmitter Calibration Block - Khối thanh ghi tinh chỉnh bộ phát RF */
#define DW1000_REG_TX_CAL           0x1F

/* [0x21] Receiver Calibration Block - Khối thanh ghi tinh chỉnh bộ thu RF */
#define DW1000_REG_RX_CAL           0x21

/* [0x23] Automatic Gain Control (AGC) - Khối thanh ghi cấu hình khuếch đại tự động */
#define DW1000_REG_AGC_CTRL         0x23

/* [0x27] Digital Receiver Configuration - Cấu hình bộ thu số (LDE, RX Tune,...) */
#define DW1000_REG_DRX_CONF         0x27

/* [0x28] Analog RF Configuration - Cấu hình khối RF Analog */
#define DW1000_REG_RF_CONF          0x28

/* [0x2A] Transmitter Calibration - Cấu hình thêm cho mạch TX */
#define DW1000_REG_TX_CAL_2         0x2A

/* [0x2B] Frequency Synthesizer Control - Điều khiển bộ tổng hợp tần số (PLL, Clock) */
#define DW1000_REG_FS_CTRL          0x2B

/* [0x2C] Always-On (AON) Memory - Khối nhớ lưu trạng thái khi vào chế độ Deep Sleep */
#define DW1000_REG_AON              0x2C

/* [0x2D] OTP Memory Interface - Giao tiếp đọc/ghi bộ nhớ One-Time Programmable */
#define DW1000_REG_OTP_IF           0x2D

/* [0x2E] Leading Edge Detection (LDE) - Cấu hình thuật toán phát hiện cạnh viền (TWR) */
#define DW1000_REG_LDE_IF           0x2E

/* [0x36] Power Management and System Control - Quản lý nguồn, Clock, Sleep/Wakeup */
#define DW1000_REG_PMSC             0x36



/* =========================================================================
 * ĐỊNH NGHĨA CẤU HÌNH MẠNG UWB (PAN ID & ADDRESS)
 * ========================================================================= */
#define DW1000_PAN_ID           0xDECA  /* Mã mạng PAN UWB dùng chung cho hệ thống */
#define DW1000_TAG_ADDR         0x1111  /* Địa chỉ riêng của Tag */
#define DW1000_ANCHOR_ADDR      0x00A1  /* Địa chỉ riêng của Anchor */


#endif /* DW1000_I_CONST_H */