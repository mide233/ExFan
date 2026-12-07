/**
 * Copyright (c) 2015 - present LibDriver All rights reserved
 *
 * The MIT License (MIT)
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 *
 * @file      driver_ssd1315_interface_template.c
 * @brief     driver ssd1315 interface template source file
 * @version   1.0.0
 * @author    Shifeng Li
 * @date      2024-11-30
 *
 * <h3>history</h3>
 * <table>
 * <tr><th>Date        <th>Version  <th>Author      <th>Description
 * <tr><td>2024/11/30  <td>1.0      <td>Shifeng Li  <td>first upload
 * </table>
 */

#include "driver_ssd1315_hal.h"
#include "cxx_main.h"

/**
 * @brief  interface iic bus init
 * @return status code
 *         - 0 success
 *         - 1 iic init failed
 * @note   none
 */
uint8_t ssd1315_interface_iic_init(void)
{
    return 0;
}

/**
 * @brief  interface iic bus deinit
 * @return status code
 *         - 0 success
 *         - 1 iic deinit failed
 * @note   none
 */
uint8_t ssd1315_interface_iic_deinit(void)
{
    return 0;
}

/**
 * @brief     interface iic bus write
 * @param[in] addr iic device write address
 * @param[in] reg iic register address
 * @param[in] *buf pointer to a data buffer
 * @param[in] len length of the data buffer
 * @return    status code
 *            - 0 success
 *            - 1 write failed
 * @note      none
 */
uint8_t ssd1315_interface_iic_write(uint8_t addr, uint8_t reg, uint8_t *buf, uint16_t len)
{
    uint32_t timeout = (len > 16U) ? 80U : 20U;
    return I2C_MemWriteSafe(addr, reg, buf, len, timeout);
}

/**
 * @brief     interface delay ms
 * @param[in] ms time
 * @note      none
 */
void ssd1315_interface_delay_ms(uint32_t ms)
{
    HAL_Delay(ms);
}

/**
 * @brief     interface print format data
 * @param[in] fmt format data
 * @note      none
 */
void ssd1315_interface_debug_print(const char *const fmt, ...)
{
}

/**
 * @brief  interface reset gpio init
 * @return status code
 *         - 0 success
 *         - 1 gpio init failed
 * @note   none
 */
uint8_t ssd1315_interface_reset_gpio_init(void)
{
    return 0;
}

/**
 * @brief  interface reset gpio deinit
 * @return status code
 *         - 0 success
 *         - 1 gpio deinit failed
 * @note   none
 */
uint8_t ssd1315_interface_reset_gpio_deinit(void)
{
    return 0;
}

/**
 * @brief     interface reset gpio write
 * @param[in] value written value
 * @return    status code
 *            - 0 success
 *            - 1 gpio write failed
 * @note      none
 */
uint8_t ssd1315_interface_reset_gpio_write(uint8_t value)
{
    return 0;
}

static uint8_t ssd1315_send_init_seq(uint8_t contrast)
{
    const uint8_t init_cmds[] = {
        0xAE, // Display OFF
        0x00, // Low column address
        0x10, // High column address
        0x81,
        contrast, // Contrast
        0xA4, // Output follows RAM content
        0xA6, // Normal display
        0x20, // Memory Addressing Mode
        0x01, // Vertical Addressing Mode
        0x21, // Column address range
        0x00,
        0x7F,
        0x22, // Page address range
        0x00,
        0x07,
        0xB0,
        0xC8, // COM Output Scan Direction
        0x40, // Display start line 0
        0xA1, // Segment re-map
        0xA8, // MUX ratio 64
        0x3F,
        0xD3, // Display offset 0
        0x00,
        0xDA, // COM pins hardware config
        0x12,
        0xD5, // Display clock divide / osc freq
        0xF0,
        0xD9, // Pre-charge period
        0x22,
        0xDB, // VCOMH deselect level
        0x10,
        0x8D, // Charge pump setting
        0x14, // Enable charge pump
        0xAF  // Display ON
    };

    for (uint8_t i = 0; i < sizeof(init_cmds); i++)
    {
        uint8_t cmd = init_cmds[i];
        if (ssd1315_write_cmd(&OledHandle, &cmd, 1) != 0)
            return 1;
    }

    return 0;
}

uint8_t ssd1315_wakeup_init(uint8_t contrast)
{
    if (ssd1315_send_init_seq(contrast) == 0)
        return 0;

    HAL_Delay(20);
    I2C_RecoverBus();
    return ssd1315_send_init_seq(contrast);
}

uint8_t ssd1315_sleep_off(void)
{
    const uint8_t off_cmds[] = {0xAE, 0x8D, 0x10};
    uint8_t res = 0;
    for (uint8_t i = 0; i < sizeof(off_cmds); i++)
    {
        uint8_t cmd = off_cmds[i];
        res |= ssd1315_write_cmd(&OledHandle, &cmd, 1);
    }
    return res;
}

uint8_t ssd1315_iic_init(ssd1315_interface_t interface, ssd1315_address_t addr)
{
    /* link functions */
    DRIVER_SSD1315_LINK_INIT(&OledHandle, ssd1315_handle_t);
    DRIVER_SSD1315_LINK_IIC_INIT(&OledHandle, ssd1315_interface_iic_init);
    DRIVER_SSD1315_LINK_IIC_DEINIT(&OledHandle, ssd1315_interface_iic_deinit);
    DRIVER_SSD1315_LINK_IIC_WRITE(&OledHandle, ssd1315_interface_iic_write);
    DRIVER_SSD1315_LINK_RESET_GPIO_INIT(&OledHandle, ssd1315_interface_reset_gpio_init);
    DRIVER_SSD1315_LINK_RESET_GPIO_DEINIT(&OledHandle, ssd1315_interface_reset_gpio_deinit);
    DRIVER_SSD1315_LINK_RESET_GPIO_WRITE(&OledHandle, ssd1315_interface_reset_gpio_write);
    DRIVER_SSD1315_LINK_DELAY_MS(&OledHandle, ssd1315_interface_delay_ms);
    DRIVER_SSD1315_LINK_DEBUG_PRINT(&OledHandle, ssd1315_interface_debug_print);

    uint8_t res;
    /* set interface */
    res = ssd1315_set_interface(&OledHandle, interface);
    if (res != 0)
    {
        ssd1315_interface_debug_print("ssd1315: set interface failed.\n");

        return 1;
    }

    /* set addr pin */
    res = ssd1315_set_addr_pin(&OledHandle, addr);
    if (res != 0)
    {
        ssd1315_interface_debug_print("ssd1315: set addr failed.\n");

        return 1;
    }

    /* ssd1315 init */
    res = ssd1315_init(&OledHandle);
    if (res != 0)
    {
        ssd1315_interface_debug_print("ssd1315: init failed.\n");

        return 1;
    }

    return ssd1315_send_init_seq(0x3F);
}
