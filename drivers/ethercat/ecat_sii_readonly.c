/* SPDX-License-Identifier: Apache-2.0 */

#include <stddef.h>
#include <string.h>

#include "ecat_sii_readonly.h"
#include "hpm_soc.h"
#include "hpm_esc_drv.h"
#include "hpm_esc_regs.h"
#include "eeprom.h"

/* 镜像保留在固件只读区，不复制到 RAM，也不维护 Flash 擦写索引。
 * 超出镜像的部分按空 EEPROM 返回 0xFF：主站扫描 SII 会读到镜像末尾之后，
 * 直接返回失败会让 SII 解析中断，进而写错 SM0/SM1。 */
bool ecat_sii_readonly_read(uint32_t word_address, uint8_t *data, uint16_t length)
{
    if (data == NULL) {
        return false;
    }

    const size_t offset = (size_t)word_address * 2U;
    const size_t image  = sizeof(aEepromData);

    if (offset >= image) {
        memset(data, 0xFF, length);
        return true;
    }

    const size_t available = image - offset;
    const size_t copy = (length < available) ? length : available;

    memcpy(data, aEepromData + offset, copy);

    if (copy < length) {
        memset(data + copy, 0xFF, length - copy);
    }

    return true;
}

static uint8_t configuration_checksum(void)
{
    uint8_t checksum = 0xFF;
    for (size_t i = 0; i < 14U; ++i) {
        checksum ^= aEepromData[i];
        for (unsigned int bit = 0; bit < 8U; ++bit) {
            checksum = (checksum & 0x80U)
                ? (uint8_t)((checksum << 1) ^ 0x07U)
                : (uint8_t)(checksum << 1);
        }
    }
    return checksum;
}

void ecat_sii_readonly_reload_response(void)
{
    const uint32_t status = HPM_ESC->EEPROM_CTRL_STAT;
    if ((status & ESC_EEPROM_CTRL_STAT_EE_EMU_MASK) == 0U ||
        (status & ESC_EEPROM_CTRL_STAT_BUSY_MASK) == 0U) {
        return;
    }

    const uint8_t command = esc_get_eeprom_cmd(HPM_ESC);
    if (command != esc_eeprom_reload_cmd) {
        return;
    }

    if (configuration_checksum() != aEepromData[14]) {
        esc_eeprom_emulation_ack(HPM_ESC, command, false, true);
        return;
    }

    /* 与现有模拟模式相同的 4 字节 reload 响应：Alias + 增强链路配置。 */
    const uint32_t esc_config = aEepromData[1];
    uint32_t reload_data = (uint32_t)aEepromData[8] |
                           ((uint32_t)aEepromData[9] << 8);
    reload_data |= ESC_ESC_CFG_ELDAP_GET(esc_config) << 16;
    reload_data |= ESC_ESC_CFG_ELP0_GET(esc_config) << 17;
    reload_data |= ESC_ESC_CFG_ELP1_GET(esc_config) << 18;
    reload_data |= ESC_ESC_CFG_ELP2_GET(esc_config) << 19;
    reload_data |= ESC_ESC_CFG_ELP3_GET(esc_config) << 20;
    esc_write_eeprom_data(HPM_ESC, reload_data);
    esc_eeprom_emulation_ack(HPM_ESC, command, false, false);
}
