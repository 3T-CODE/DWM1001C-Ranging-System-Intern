#ifndef DWM1000_H
#define DWM1000_H

/*
 * DWM1000.h
 * Minimal, register-oriented DW1000 driver for Zephyr / nRF52832.
 *
 * Target hardware: DWM1001C
 *   nRF52832 P0.16 -> DW1000 SCK
 *   nRF52832 P0.20 -> DW1000 MOSI
 *   nRF52832 P0.18 -> DW1000 MISO
 *   nRF52832 P0.17 -> DW1000 CSn
 *   nRF52832 P0.24 -> DW1000 RSTn
 *   nRF52832 P0.19 <- DW1000 IRQ
 *
 * DWM1001C routes the DW1000 SPI interface in SPI mode 0.
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/util.h>
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* =========================
 * DW1000 register file IDs
 * ========================= */
#define DW1000_REG_DEV_ID       0x00
#define DW1000_REG_EUI          0x01
#define DW1000_REG_PANADR       0x03
#define DW1000_REG_SYS_CFG      0x04
#define DW1000_REG_SYS_TIME     0x06
#define DW1000_REG_TX_FCTRL     0x08
#define DW1000_REG_TX_BUFFER    0x09
#define DW1000_REG_DX_TIME      0x0A
#define DW1000_REG_RX_FWTO      0x0C
#define DW1000_REG_SYS_CTRL     0x0D
#define DW1000_REG_SYS_MASK     0x0E
#define DW1000_REG_SYS_STATUS   0x0F
#define DW1000_REG_RX_FINFO     0x10
#define DW1000_REG_RX_BUFFER    0x11
#define DW1000_REG_RX_FQUAL     0x12
#define DW1000_REG_RX_TTCKI     0x13
#define DW1000_REG_RX_TTCKO     0x14
#define DW1000_REG_RX_TIME      0x15
#define DW1000_REG_TX_TIME      0x17
#define DW1000_REG_TX_ANTD      0x18
#define DW1000_REG_SYS_STATE    0x19
#define DW1000_REG_ACK_RESP_T   0x1A
#define DW1000_REG_RX_SNIFF     0x1D
#define DW1000_REG_TX_POWER     0x1E
#define DW1000_REG_CHAN_CTRL    0x1F
#define DW1000_REG_USR_SFD      0x21
#define DW1000_REG_AGC_CTRL     0x23
#define DW1000_REG_EXT_SYNC     0x24
#define DW1000_REG_ACC_MEM      0x25
#define DW1000_REG_GPIO_CTRL    0x26
#define DW1000_REG_DRX_CONF     0x27
#define DW1000_REG_RF_CONF      0x28
#define DW1000_REG_TX_CAL       0x2A
#define DW1000_REG_FS_CTRL      0x2B
#define DW1000_REG_AON          0x2C
#define DW1000_REG_OTP_IF       0x2D
#define DW1000_REG_LDE_IF      0x2E
#define DW1000_REG_DIG_DIAG     0x2F
#define DW1000_REG_PMSC         0x36

/* Common sub-register offsets */
/* DW1000 sub-addresses (15-bit SPI indexed address). */
#define DW1000_SUB_LDE_CFG1     0x0806
#define DW1000_SUB_LDE_CFG2     0x1806
#define DW1000_SUB_LDE_RXANTD   0x1804
#define DW1000_SUB_PMSC_CTRL0   0x0000
#define DW1000_SUB_PMSC_CTRL1   0x0004
#define DW1000_SUB_PMSC_LEDC    0x0028
#define DW1000_SUB_RF_RXCTRLH   0x000B
#define DW1000_SUB_RF_TXCTRL    0x000C
#define DW1000_SUB_FS_PLLCFG    0x0007
#define DW1000_SUB_FS_PLLTUNE   0x000B
#define DW1000_SUB_DRX_TUNE0B   0x0002
#define DW1000_SUB_DRX_TUNE1A   0x0004
#define DW1000_SUB_DRX_TUNE1B   0x0006
#define DW1000_SUB_DRX_TUNE2    0x0008

/* =========================
 * SYS_CTRL bits (0x0D)
 * ========================= */
#define DW1000_SYS_CTRL_SFCST   BIT(0)
#define DW1000_SYS_CTRL_TXSTRT  BIT(1)
#define DW1000_SYS_CTRL_TXDLYS  BIT(2)
#define DW1000_SYS_CTRL_CANSFCS BIT(3)
#define DW1000_SYS_CTRL_TRXOFF  BIT(6)
#define DW1000_SYS_CTRL_WAIT4RESP BIT(7)
#define DW1000_SYS_CTRL_RXENAB  BIT(8)
#define DW1000_SYS_CTRL_RXDLYE  BIT(9)
#define DW1000_SYS_CTRL_HRBPT   BIT(24)

/* =========================
 * SYS_STATUS bits (0x0F)
 * ========================= */
#define DW1000_SYS_STATUS_TXFRB   BIT(4)
#define DW1000_SYS_STATUS_TXPRS   BIT(5)
#define DW1000_SYS_STATUS_TXPHS   BIT(6)
#define DW1000_SYS_STATUS_TXFRS   BIT(7)
#define DW1000_SYS_STATUS_RXPRD   BIT(8)
#define DW1000_SYS_STATUS_RXSFDD  BIT(9)
#define DW1000_SYS_STATUS_LDEDONE BIT(10)
#define DW1000_SYS_STATUS_RXPHD   BIT(11)
#define DW1000_SYS_STATUS_RXPHE   BIT(12)
#define DW1000_SYS_STATUS_RXDFR   BIT(13)
#define DW1000_SYS_STATUS_RXFCG   BIT(14)
#define DW1000_SYS_STATUS_RXFCE   BIT(15)
#define DW1000_SYS_STATUS_RXRFSL  BIT(16)
#define DW1000_SYS_STATUS_RXRFTO  BIT(17)
#define DW1000_SYS_STATUS_LDEERR  BIT(18)
#define DW1000_SYS_STATUS_RXOVRR  BIT(20)
#define DW1000_SYS_STATUS_RXPTO   BIT(21)
#define DW1000_SYS_STATUS_RXSFDTO BIT(26)
#define DW1000_SYS_STATUS_HPDWARN BIT(27)
#define DW1000_SYS_STATUS_TXBERR  BIT(28)
#define DW1000_SYS_STATUS_AFFREJ  BIT(29)
#define DW1000_SYS_STATUS_HSRBP   BIT(30)
#define DW1000_SYS_STATUS_ICRBP   BIT(31)

/* =========================
 * SYS_CFG common bits
 * ========================= */
#define DW1000_SYS_CFG_FFEN       BIT(0)
#define DW1000_SYS_CFG_DIS_DRXB   BIT(12)
#define DW1000_SYS_CFG_RXAUTR     BIT(29)
#define DW1000_SYS_CFG_HIRQ_POL   BIT(9)
#define DW1000_SYS_CFG_RXWTOE     BIT(28)
#define DW1000_SYS_CFG_RXM110K    BIT(22)

/* =========================
 * TX_FCTRL fields
 * ========================= */
#define DW1000_TX_FCTRL_TFLEN_MASK   0x0000007FU
#define DW1000_TX_FCTRL_TFLE_MASK    0x00000380UL
#define DW1000_TX_FCTRL_TXBR_MASK    0x00006000UL
#define DW1000_TX_FCTRL_TR           BIT(15)
#define DW1000_TX_FCTRL_TXPRF_MASK   0x00030000UL
#define DW1000_TX_FCTRL_TXPSR_MASK   0x000C0000UL
#define DW1000_TX_FCTRL_PE_MASK      0x00300000UL
#define DW1000_TX_FCTRL_TXBOFFS_MASK 0xFFC00000UL

/* TXBR encoding */
#define DW1000_TXBR_110K   0
#define DW1000_TXBR_850K   1
#define DW1000_TXBR_6M8    2

/* TXPRF encoding */
#define DW1000_PRF_16MHZ   1
#define DW1000_PRF_64MHZ   2

/* Channel */
#define DW1000_CHANNEL_1 1
#define DW1000_CHANNEL_2 2
#define DW1000_CHANNEL_3 3
#define DW1000_CHANNEL_4 4
#define DW1000_CHANNEL_5 5
#define DW1000_CHANNEL_7 7

/* Known DW1000 device ID values normally begin with 0xDECA */
#define DW1000_DEV_ID_EXPECTED_MASK 0xFFFF0000UL
#define DW1000_DEV_ID_EXPECTED       0xDECA0000UL

typedef struct {
    struct spi_dt_spec spi;
    struct gpio_dt_spec reset;
    struct gpio_dt_spec irq;
    bool initialized;
} dwm1000_t;

/* Device instance is created by DWM1000.c from devicetree. */
extern dwm1000_t dwm1000;

/* =========================
 * Low-level SPI / registers
 * ========================= */
int dwm1000_init(void);
int dwm1000_reset(void);
int dwm1000_read(uint8_t reg, uint16_t subaddr, void *data, size_t len);
int dwm1000_write(uint8_t reg, uint16_t subaddr, const void *data, size_t len);

int dwm1000_read_u8(uint8_t reg, uint16_t subaddr, uint8_t *value);
int dwm1000_read_u16(uint8_t reg, uint16_t subaddr, uint16_t *value);
int dwm1000_read_u32(uint8_t reg, uint16_t subaddr, uint32_t *value);
int dwm1000_read_u40(uint8_t reg, uint16_t subaddr, uint64_t *value);

int dwm1000_write_u8(uint8_t reg, uint16_t subaddr, uint8_t value);
int dwm1000_write_u16(uint8_t reg, uint16_t subaddr, uint16_t value);
int dwm1000_write_u32(uint8_t reg, uint16_t subaddr, uint32_t value);
int dwm1000_write_u40(uint8_t reg, uint16_t subaddr, uint64_t value);

/* =========================
 * Device / configuration
 * ========================= */
int dwm1000_read_device_id(uint32_t *id);
int dwm1000_read_eui(uint64_t *eui);
int dwm1000_read_sys_time(uint64_t *time);
int dwm1000_read_tx_timestamp(uint64_t *ts);
int dwm1000_read_rx_timestamp(uint64_t *ts);

int dwm1000_set_channel(uint8_t channel);
int dwm1000_set_preamble_code(uint8_t code);
int dwm1000_set_tx_antenna_delay(uint16_t delay);
int dwm1000_set_rx_wait_timeout(uint16_t timeout);

int dwm1000_set_sys_mask(uint32_t mask);
int dwm1000_get_sys_status(uint64_t *status);
int dwm1000_clear_sys_status(uint64_t mask);

/* Basic PHY/TX configuration */
int dwm1000_config_tx(uint8_t data_rate, uint8_t prf, uint16_t preamble_symbols);
int dwm1000_set_tx_power(uint32_t value);

/* =========================
 * TX / RX
 * ========================= */
int dwm1000_write_tx_buffer(const uint8_t *data, size_t len);
int dwm1000_start_tx(bool wait4resp);
int dwm1000_wait_tx_done(k_timeout_t timeout);

int dwm1000_enable_rx(void);
int dwm1000_disable_trx(void);
int dwm1000_read_rx_length(uint16_t *length);
int dwm1000_read_rx_buffer(uint8_t *data, size_t max_len, size_t *actual_len);
int dwm1000_wait_rx_done(k_timeout_t timeout);

/* Helper: clear the normal TX/RX event flags. */
int dwm1000_clear_tx_rx_events(void);

/* IRQ pin level, useful for polling/debug. */
int dwm1000_irq_is_active(bool *active);

#ifdef __cplusplus
}
#endif

#endif /* DWM1000_H */
