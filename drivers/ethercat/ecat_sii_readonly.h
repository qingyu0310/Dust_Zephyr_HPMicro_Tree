/* SPDX-License-Identifier: Apache-2.0 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

/* SII 地址以 16 位字为单位，length 以字节为单位。 */
bool ecat_sii_readonly_read(uint32_t word_address, uint8_t *data, uint16_t length);

/* 启动阶段尚未进入协议栈 Poll，由 HAL 应答 ESC 的首次 reload。 */
void ecat_sii_readonly_reload_response(void);
