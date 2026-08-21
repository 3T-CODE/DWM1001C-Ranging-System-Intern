/*
 * DWM1000.c
 * Zephyr driver for DW1000 inside DWM1001C.
 */

#include "../lib/DWM1000.h"

#include <zephyr/sys/util.h>
#include <errno.h>

#define DW1000_MAX_FRAME_LEN 127U
#define DW1000_MAX_BUFFER 1024U



/* DWM1001C fixed nRF52832 connections are described in the DTS overlay.
 * The DW1000 SPI mode is fixed to mode 0 on DWM1001C.
 */
// #define DW1000_SPI_OP (SPI_WORD_SET(8) | SPI_TRANSFER_MSB | SPI_MODE_CPOL(0) | SPI_MODE_CPHA(0))
#define DW1000_SPI_OP (SPI_WORD_SET(8) | SPI_TRANSFER_MSB)

dwm1000_t dwm1000 = {
    .spi = SPI_DT_SPEC_GET(DT_NODELABEL(my_dw1000), DW1000_SPI_OP, 0),
    .reset = GPIO_DT_SPEC_GET(DT_NODELABEL(my_dw1000), reset_gpios),
    .irq = GPIO_DT_SPEC_GET(DT_NODELABEL(my_dw1000), irq_gpios),
    .initialized = false,
};

static int dwm1000_spi_transfer(const uint8_t *header, size_t header_len,
                                const uint8_t *tx_data, uint8_t *rx_data,
                                size_t data_len)
{
    if (!spi_is_ready_dt(&dwm1000.spi)) {
        return -ENODEV;
    }

    if (header_len == 0 || header_len > 3) {
        return -EINVAL;
    }

    static uint8_t dummy[DW1000_MAX_BUFFER];
    uint8_t rx_header[3] = {0, 0, 0};

    if (data_len > DW1000_MAX_BUFFER) {
        return -EMSGSIZE;
    }

    struct spi_buf tx_bufs[2] = {
        {
            .buf = (void *)header,
            .len = header_len,
        },
        {
            .buf = tx_data ? (void *)tx_data : dummy,
            .len = data_len,
        },
    };

    struct spi_buf rx_bufs[2] = {
        {
            .buf = rx_header,
            .len = header_len,
        },
        {
            .buf = rx_data ? rx_data : dummy,
            .len = data_len,
        },
    };

    const struct spi_buf_set tx = {
        .buffers = tx_bufs,
        .count = 2,
    };

    const struct spi_buf_set rx = {
        .buffers = rx_bufs,
        .count = 2,
    };

    return spi_transceive_dt(&dwm1000.spi, &tx, &rx);
}

/*
 * DW1000 SPI header:
 *   bit7 = 0 read / 1 write
 *   bit6 = 0 no sub-address / 1 sub-address follows
 *
 * Short sub-address:
 *   byte 2 bit7 = 0, bits[6:0] = sub-address
 *
 * Long sub-address:
 *   byte 2 bit7 = 1, bits[6:0] = subaddr[6:0]
 *   byte 3 = subaddr[14:7]
 *
 * This follows DW1000 User Manual section 2.2.1.2.
 */
static size_t dwm1000_make_header(uint8_t reg, uint16_t subaddr,
                                  bool write, uint8_t *header)
{
    size_t n = 1;

    header[0] = (uint8_t)(reg & 0x3F);
    if (write) {
        header[0] |= BIT(7);
    }

    if (subaddr != 0) {
        header[0] |= BIT(6);

        if (subaddr <= 0x7F) {
            header[1] = (uint8_t)(subaddr & 0x7F);
            n = 2;
        } else {
            header[1] = (uint8_t)(BIT(7) | (subaddr & 0x7F));
            header[2] = (uint8_t)((subaddr >> 7) & 0xFF);
            n = 3;
        }
    }

    return n;
}

int dwm1000_read(uint8_t reg, uint16_t subaddr, void *data, size_t len)
{
    if (reg > 0x3F) {
        return -EINVAL;
    }
    if (subaddr > 0x7FFF) {
        return -EINVAL;
    }
    if (!data && len) {
        return -EINVAL;
    }

    uint8_t header[3];
    size_t header_len = dwm1000_make_header(reg, subaddr, false, header);

    return dwm1000_spi_transfer(header, header_len, NULL,
                                (uint8_t *)data, len);
}

int dwm1000_write(uint8_t reg, uint16_t subaddr, const void *data, size_t len)
{
    if (reg > 0x3F) {
        return -EINVAL;
    }
    if (subaddr > 0x7FFF) {
        return -EINVAL;
    }
    if (!data && len) {
        return -EINVAL;
    }

    uint8_t header[3];
    size_t header_len = dwm1000_make_header(reg, subaddr, true, header);

    return dwm1000_spi_transfer(header, header_len,
                                (const uint8_t *)data, NULL, len);
}

static void le_put_u16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v);
    p[1] = (uint8_t)(v >> 8);
}

static void le_put_u32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v);
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static void le_put_u40(uint8_t *p, uint64_t v)
{
    for (int i = 0; i < 5; i++) {
        p[i] = (uint8_t)(v >> (8 * i));
    }
}

static uint16_t le_get_u16(const uint8_t *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t le_get_u32(const uint8_t *p)
{
    return ((uint32_t)p[0]) |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static uint64_t le_get_u40(const uint8_t *p)
{
    uint64_t v = 0;
    for (int i = 0; i < 5; i++) {
        v |= ((uint64_t)p[i]) << (8 * i);
    }
    return v;
}

int dwm1000_read_u8(uint8_t reg, uint16_t subaddr, uint8_t *value)
{
    return dwm1000_read(reg, subaddr, value, 1);
}

int dwm1000_read_u16(uint8_t reg, uint16_t subaddr, uint16_t *value)
{
    uint8_t b[2];
    int ret = dwm1000_read(reg, subaddr, b, sizeof(b));
    if (ret == 0) {
        *value = le_get_u16(b);
    }
    return ret;
}

int dwm1000_read_u32(uint8_t reg, uint16_t subaddr, uint32_t *value)
{
    uint8_t b[4];
    int ret = dwm1000_read(reg, subaddr, b, sizeof(b));
    if (ret == 0) {
        *value = le_get_u32(b);
    }
    return ret;
}

int dwm1000_read_u40(uint8_t reg, uint16_t subaddr, uint64_t *value)
{
    uint8_t b[5];
    int ret = dwm1000_read(reg, subaddr, b, sizeof(b));
    if (ret == 0) {
        *value = le_get_u40(b);
    }
    return ret;
}

int dwm1000_write_u8(uint8_t reg, uint16_t subaddr, uint8_t value)
{
    return dwm1000_write(reg, subaddr, &value, 1);
}

int dwm1000_write_u16(uint8_t reg, uint16_t subaddr, uint16_t value)
{
    uint8_t b[2];
    le_put_u16(b, value);
    return dwm1000_write(reg, subaddr, b, sizeof(b));
}

int dwm1000_write_u32(uint8_t reg, uint16_t subaddr, uint32_t value)
{
    uint8_t b[4];
    le_put_u32(b, value);
    return dwm1000_write(reg, subaddr, b, sizeof(b));
}

int dwm1000_write_u40(uint8_t reg, uint16_t subaddr, uint64_t value)
{
    uint8_t b[5];
    le_put_u40(b, value);
    return dwm1000_write(reg, subaddr, b, sizeof(b));
}

int dwm1000_reset(void)
{
    int ret;

    if (!gpio_is_ready_dt(&dwm1000.reset)) {
        return -ENODEV;
    }

    ret = gpio_pin_configure_dt(&dwm1000.reset, GPIO_OUTPUT_INACTIVE);
    if (ret) {
        return ret;
    }

    /* RSTn is active low. */
    ret = gpio_pin_set_dt(&dwm1000.reset, 1);
    if (ret) {
        return ret;
    }
    k_msleep(2);

    ret = gpio_pin_set_dt(&dwm1000.reset, 0);
    if (ret) {
        return ret;
    }

    /* DW1000 cold-start/PLL lock requires several ms before normal SPI. */
    k_msleep(5);
    return 0;
}

static int dwm1000_load_lde(void)
{
    int ret;

    /* DW1000 UM Table 4:
     * PMSC_CTRL0 = 0x0301
     * OTP_CTRL   = 0x8000
     * wait 150 us
     * PMSC_CTRL0 = 0x0200
     */
    ret = dwm1000_write_u16(DW1000_REG_PMSC, 0x00, 0x0301);
    if (ret) {
        return ret;
    }

    ret = dwm1000_write_u16(DW1000_REG_OTP_IF, 0x06, 0x8000);
    if (ret) {
        return ret;
    }

    k_usleep(200);

    return dwm1000_write_u16(DW1000_REG_PMSC, 0x00, 0x0200);
}

static int dwm1000_apply_channel(uint8_t channel)
{
    uint8_t rxctrlh;
    uint32_t txctrl;
    uint8_t pgdelay;
    uint32_t pllcfg;
    uint8_t plltune;

    switch (channel) {
    case 1:
        rxctrlh = 0xD8;
        txctrl = 0x00005C40;
        pgdelay = 0xC9;
        pllcfg = 0x09000407;
        plltune = 0x1E;
        break;
    case 2:
        rxctrlh = 0xD8;
        txctrl = 0x00045CA0;
        pgdelay = 0xC2;
        pllcfg = 0x08400508;
        plltune = 0x26;
        break;
    case 3:
        rxctrlh = 0xD8;
        txctrl = 0x00086CC0;
        pgdelay = 0xC5;
        pllcfg = 0x08401009;
        plltune = 0x56;
        break;
    case 4:
        rxctrlh = 0xBC;
        txctrl = 0x00045C80;
        pgdelay = 0x95;
        pllcfg = 0x08400508;
        plltune = 0x26;
        break;
    case 5:
        rxctrlh = 0xD8;
        txctrl = 0x001E3FE3;
        pgdelay = 0xB5;
        pllcfg = 0x0800041D;
        plltune = 0xBE;
        break;
    case 7:
        rxctrlh = 0xBC;
        txctrl = 0x001E7DE0;
        pgdelay = 0x93;
        pllcfg = 0x0800041D;
        plltune = 0xBE;
        break;
    default:
        return -EINVAL;
    }

    int ret = dwm1000_write_u8(DW1000_REG_RF_CONF, 0x0B, rxctrlh);
    if (ret) return ret;

    ret = dwm1000_write_u32(DW1000_REG_RF_CONF, 0x0C, txctrl);
    if (ret) return ret;

    ret = dwm1000_write_u8(DW1000_REG_TX_CAL, 0x0B, pgdelay);
    if (ret) return ret;

    ret = dwm1000_write_u32(DW1000_REG_FS_CTRL, 0x07, pllcfg);
    if (ret) return ret;

    return dwm1000_write_u8(DW1000_REG_FS_CTRL, 0x0B, plltune);
}

int dwm1000_set_preamble_code(uint8_t code)
{
    if (code == 0 || code > 31) {
        return -EINVAL;
    }

    uint32_t chan;
    int ret = dwm1000_read_u32(DW1000_REG_CHAN_CTRL, 0, &chan);
    if (ret) {
        return ret;
    }

    chan &= ~((uint32_t)0x1F << 22);
    chan &= ~((uint32_t)0x1F << 27);
    chan |= ((uint32_t)code << 22);
    chan |= ((uint32_t)code << 27);

    return dwm1000_write_u32(DW1000_REG_CHAN_CTRL, 0, chan);
}

int dwm1000_set_channel(uint8_t channel)
{
    if (channel != 1 && channel != 2 && channel != 3 &&
        channel != 4 && channel != 5 && channel != 7) {
        return -EINVAL;
    }

    uint32_t chan;
    int ret = dwm1000_read_u32(DW1000_REG_CHAN_CTRL, 0, &chan);
    if (ret) {
        return ret;
    }

    chan &= ~0xFFU;
    chan |= ((uint32_t)channel & 0x0F);
    chan |= ((uint32_t)channel & 0x0F) << 4;

    /* Recommended 16 MHz preamble code from DW1000 User Manual Table 61. */
    uint8_t code;
    switch (channel) {
    case 1: code = 1; break;
    case 2: code = 3; break;
    case 3: code = 5; break;
    case 4: code = 7; break;
    case 5: code = 4; break;
    case 7: code = 7; break;
    default: return -EINVAL;
    }

    chan &= ~((uint32_t)0x1F << 22);
    chan &= ~((uint32_t)0x1F << 27);
    chan |= ((uint32_t)code << 22);
    chan |= ((uint32_t)code << 27);

    ret = dwm1000_write_u32(DW1000_REG_CHAN_CTRL, 0, chan);
    if (ret) {
        return ret;
    }

    return dwm1000_apply_channel(channel);
}

static int dwm1000_apply_rx_tuning_16m_6m8_128(void)
{
    int ret;

    /* Standard IEEE SFD, 6.8 Mbps, 16 MHz PRF, preamble 128. */
    ret = dwm1000_write_u16(DW1000_REG_DRX_CONF, 0x02, 0x0001);
    if (ret) return ret;

    ret = dwm1000_write_u16(DW1000_REG_DRX_CONF, 0x04, 0x0087);
    if (ret) return ret;

    ret = dwm1000_write_u16(DW1000_REG_DRX_CONF, 0x06, 0x0020);
    if (ret) return ret;

    return dwm1000_write_u32(DW1000_REG_DRX_CONF, 0x08, 0x311A002D);
}

static int dwm1000_apply_lde_tuning(void)
{
    int ret;

    /* LDE_CFG1: NTM = 13, PMULT = 6 -> 0x6D. */
    ret = dwm1000_write_u8(DW1000_REG_LDE_IF, 0x0806, 0x6D);
    if (ret) return ret;

    /* 16 MHz PRF recommended LDE_CFG2. */
    return dwm1000_write_u16(DW1000_REG_LDE_IF, 0x1806, 0x1607);
}

static int dwm1000_apply_agc_tuning(void)
{
    int ret;

    ret = dwm1000_write_u16(DW1000_REG_AGC_CTRL, 0x04, 0x8870);
    if (ret) return ret;

    ret = dwm1000_write_u32(DW1000_REG_AGC_CTRL, 0x0C, 0x2502A907);
    if (ret) return ret;

    return dwm1000_write_u16(DW1000_REG_AGC_CTRL, 0x12, 0x0035);
}

static int dwm1000_apply_default_config(void)
{
    int ret;

    ret = dwm1000_set_channel(5);
    if (ret) return ret;

    ret = dwm1000_apply_agc_tuning();
    if (ret) return ret;

    ret = dwm1000_apply_rx_tuning_16m_6m8_128();
    if (ret) return ret;

    ret = dwm1000_apply_lde_tuning();
    if (ret) return ret;

    /* Recommended Smart TX power for the default configuration. */
    ret = dwm1000_set_tx_power(0x0E082848);
    if (ret) return ret;

    return dwm1000_config_tx(DW1000_TXBR_6M8, DW1000_PRF_16MHZ, 128);
}

int dwm1000_read_device_id(uint32_t *id)
{
    return dwm1000_read_u32(DW1000_REG_DEV_ID, 0, id);
}

int dwm1000_read_eui(uint64_t *eui)
{
    uint8_t b[8];
    int ret = dwm1000_read(DW1000_REG_EUI, 0, b, sizeof(b));
    if (ret) {
        return ret;
    }

    *eui = 0;
    for (int i = 0; i < 8; i++) {
        *eui |= ((uint64_t)b[i]) << (8 * i);
    }
    return 0;
}

int dwm1000_read_sys_time(uint64_t *time)
{
    return dwm1000_read_u40(DW1000_REG_SYS_TIME, 0, time);
}

int dwm1000_read_tx_timestamp(uint64_t *ts)
{
    /* TX_TIME: 0x17, timestamp is 40-bit at offset 0. */
    return dwm1000_read_u40(DW1000_REG_TX_TIME, 0, ts);
}

int dwm1000_read_rx_timestamp(uint64_t *ts)
{
    /* RX_TIME: RX_STAMP is the first 5 bytes. */
    return dwm1000_read_u40(DW1000_REG_RX_TIME, 0, ts);
}

int dwm1000_set_tx_antenna_delay(uint16_t delay)
{
    return dwm1000_write_u16(DW1000_REG_TX_ANTD, 0, delay);
}

int dwm1000_set_rx_wait_timeout(uint16_t timeout)
{
    return dwm1000_write_u16(DW1000_REG_RX_FWTO, 0, timeout);
}

int dwm1000_set_sys_mask(uint32_t mask)
{
    return dwm1000_write_u32(DW1000_REG_SYS_MASK, 0, mask);
}

int dwm1000_get_sys_status(uint64_t *status)
{
    return dwm1000_read_u40(DW1000_REG_SYS_STATUS, 0, status);
}

int dwm1000_clear_sys_status(uint64_t mask)
{
    /* SYS_STATUS is a special read/write register; event bits are
     * normally cleared by writing a '1' to the corresponding bit.
     */
    return dwm1000_write_u40(DW1000_REG_SYS_STATUS, 0, mask);
}

int dwm1000_set_tx_power(uint32_t value)
{
    return dwm1000_write_u32(DW1000_REG_TX_POWER, 0, value);
}

static int dwm1000_preamble_fields(uint16_t symbols, uint32_t *bits)
{
    uint32_t txpsr;
    uint32_t pe;

    switch (symbols) {
    case 64:   txpsr = 1; pe = 0; break;
    case 128:  txpsr = 1; pe = 1; break;
    case 256:  txpsr = 1; pe = 2; break;
    case 512:  txpsr = 1; pe = 3; break;
    case 1024: txpsr = 2; pe = 0; break;
    case 1536: txpsr = 2; pe = 1; break;
    case 2048: txpsr = 2; pe = 2; break;
    case 4096: txpsr = 3; pe = 0; break;
    default:
        return -EINVAL;
    }

    *bits = (txpsr << 18) | (pe << 20);
    return 0;
}

int dwm1000_config_tx(uint8_t data_rate, uint8_t prf, uint16_t preamble_symbols)
{
    uint32_t v = 0;
    uint32_t preamble_bits;
    int ret;

    ret = dwm1000_preamble_fields(preamble_symbols, &preamble_bits);
    if (ret) {
        return ret;
    }

    if (data_rate > DW1000_TXBR_6M8 || data_rate == 3) {
        return -EINVAL;
    }

    if (prf != DW1000_PRF_16MHZ && prf != DW1000_PRF_64MHZ) {
        return -EINVAL;
    }

    ret = dwm1000_read_u32(DW1000_REG_TX_FCTRL, 0, &v);
    if (ret) {
        return ret;
    }

    v &= ~(DW1000_TX_FCTRL_TXBR_MASK |
           DW1000_TX_FCTRL_TXPRF_MASK |
           DW1000_TX_FCTRL_TXPSR_MASK |
           DW1000_TX_FCTRL_PE_MASK);

    v |= ((uint32_t)data_rate << 13);
    v |= ((uint32_t)prf << 16);
    v |= preamble_bits;

    ret = dwm1000_write_u32(DW1000_REG_TX_FCTRL, 0, v);
    if (ret) {
        return ret;
    }

    /* Keep RX PRF synchronized with TX PRF in CHAN_CTRL. */
    uint32_t chan;
    ret = dwm1000_read_u32(DW1000_REG_CHAN_CTRL, 0, &chan);
    if (ret) {
        return ret;
    }

    chan &= ~(0x3UL << 18);
    chan |= ((uint32_t)prf << 18);

    return dwm1000_write_u32(DW1000_REG_CHAN_CTRL, 0, chan);
}

int dwm1000_write_tx_buffer(const uint8_t *data, size_t len)
{
    if (!data || len == 0) {
        return -EINVAL;
    }

    /* Standard frame maximum includes 2 FCS bytes generated by DW1000. */
    if (len > (DW1000_MAX_FRAME_LEN - 2)) {
        return -EMSGSIZE;
    }

    int ret = dwm1000_write(DW1000_REG_TX_BUFFER, 0, data, len);
    if (ret) {
        return ret;
    }

    uint32_t fctrl;
    ret = dwm1000_read_u32(DW1000_REG_TX_FCTRL, 0, &fctrl);
    if (ret) {
        return ret;
    }

    fctrl &= ~DW1000_TX_FCTRL_TFLEN_MASK;
    fctrl |= (uint32_t)(len + 2); /* +2 bytes automatic FCS */

    return dwm1000_write_u32(DW1000_REG_TX_FCTRL, 0, fctrl);
}

int dwm1000_start_tx(bool wait4resp)
{
    uint32_t ctrl = DW1000_SYS_CTRL_TXSTRT;

    if (wait4resp) {
        ctrl |= DW1000_SYS_CTRL_WAIT4RESP;
    }

    return dwm1000_write_u32(DW1000_REG_SYS_CTRL, 0, ctrl);
}

int dwm1000_wait_tx_done(k_timeout_t timeout)
{
    int64_t end = k_uptime_ticks() + k_ticks_to_ms_ceil64(timeout.ticks);

    while (k_uptime_ticks() < end) {
        uint64_t status;
        int ret = dwm1000_get_sys_status(&status);
        if (ret) {
            return ret;
        }

        if (status & DW1000_SYS_STATUS_TXFRS) {
            (void)dwm1000_clear_sys_status(DW1000_SYS_STATUS_TXFRS);
            return 0;
        }

        k_msleep(1);
    }

    return -ETIMEDOUT;
}

int dwm1000_enable_rx(void)
{
    return dwm1000_write_u32(DW1000_REG_SYS_CTRL, 0,
                             DW1000_SYS_CTRL_RXENAB);
}

int dwm1000_disable_trx(void)
{
    return dwm1000_write_u32(DW1000_REG_SYS_CTRL, 0,
                             DW1000_SYS_CTRL_TRXOFF);
}

int dwm1000_read_rx_length(uint16_t *length)
{
    uint32_t finfo;
    int ret = dwm1000_read_u32(DW1000_REG_RX_FINFO, 0, &finfo);
    if (ret) {
        return ret;
    }

    uint16_t len = (uint16_t)(finfo & 0x7F);

    /* RXFLE bits 9:7 extend the length in long-frame mode. */
    len |= (uint16_t)(((finfo >> 7) & 0x07) << 7);

    *length = len;
    return 0;
}

int dwm1000_read_rx_buffer(uint8_t *data, size_t max_len, size_t *actual_len)
{
    if (!data || !actual_len) {
        return -EINVAL;
    }

    uint16_t len;
    int ret = dwm1000_read_rx_length(&len);
    if (ret) {
        return ret;
    }

    if (len > max_len) {
        return -ENOBUFS;
    }

    ret = dwm1000_read(DW1000_REG_RX_BUFFER, 0, data, len);
    if (ret) {
        return ret;
    }

    *actual_len = len;
    return 0;
}

int dwm1000_wait_rx_done(k_timeout_t timeout)
{
    int64_t end = k_uptime_ticks() + k_ticks_to_ms_ceil64(timeout.ticks);

    while (k_uptime_ticks() < end) {
        uint64_t status;
        int ret = dwm1000_get_sys_status(&status);
        if (ret) {
            return ret;
        }

        if (status & DW1000_SYS_STATUS_RXFCG) {
            return 0;
        }

        if (status & (DW1000_SYS_STATUS_RXFCE |
                      DW1000_SYS_STATUS_RXRFTO |
                      DW1000_SYS_STATUS_RXPHE |
                      DW1000_SYS_STATUS_RXRFSL)) {
            return -EIO;
        }

        k_msleep(1);
    }

    return -ETIMEDOUT;
}

int dwm1000_clear_tx_rx_events(void)
{
    const uint64_t mask =
        DW1000_SYS_STATUS_TXFRS |
        DW1000_SYS_STATUS_RXDFR |
        DW1000_SYS_STATUS_RXFCG |
        DW1000_SYS_STATUS_RXFCE |
        DW1000_SYS_STATUS_RXRFTO |
        DW1000_SYS_STATUS_RXPHE |
        DW1000_SYS_STATUS_RXRFSL |
        DW1000_SYS_STATUS_LDEERR;

    return dwm1000_clear_sys_status(mask);
}

int dwm1000_irq_is_active(bool *active)
{
    if (!active) {
        return -EINVAL;
    }

    if (!gpio_is_ready_dt(&dwm1000.irq)) {
        return -ENODEV;
    }

    int v = gpio_pin_get_dt(&dwm1000.irq);
    if (v < 0) {
        return v;
    }

    *active = (v != 0);
    return 0;
}

int dwm1000_init(void)
{
    uint32_t dev_id;
    int ret;

    if (!device_is_ready(dwm1000.spi.bus)) {
        return -ENODEV;
    }

    if (!gpio_is_ready_dt(&dwm1000.reset) ||
        !gpio_is_ready_dt(&dwm1000.irq)) {
        return -ENODEV;
    }

    ret = dwm1000_reset();
    if (ret) {
        return ret;
    }

    /*
     * After reset, keep SPI at <= 3 MHz until the DW1000 reaches IDLE.
     * The DWM1001C normal SPI can then run faster. The Zephyr DT overlay
     * uses 8 MHz for normal operation.
     */
    k_msleep(5);

    ret = dwm1000_read_device_id(&dev_id);
    if (ret) {
        return ret;
    }

    if ((dev_id & DW1000_DEV_ID_EXPECTED_MASK) != DW1000_DEV_ID_EXPECTED) {
        return -ENODEV;
    }

    ret = dwm1000_load_lde();
    if (ret) {
        return ret;
    }

    ret = dwm1000_apply_default_config();
    if (ret) {
        return ret;
    }

    ret = dwm1000_clear_tx_rx_events();
    if (ret) {
        return ret;
    }

    /* Enable IRQ sources for normal TX/RX operation.
     * IRQ polarity remains the DW1000 default: active high.
     */
    ret = dwm1000_set_sys_mask(DW1000_SYS_STATUS_TXFRS |
                               DW1000_SYS_STATUS_RXDFR |
                               DW1000_SYS_STATUS_RXFCG |
                               DW1000_SYS_STATUS_RXFCE |
                               DW1000_SYS_STATUS_RXRFTO |
                               DW1000_SYS_STATUS_RXPHE |
                               DW1000_SYS_STATUS_RXRFSL |
                               DW1000_SYS_STATUS_LDEERR);
    if (ret) {
        return ret;
    }

    dwm1000.initialized = true;
    return 0;
}
