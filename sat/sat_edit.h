#ifndef SAT_EDIT_H
#define SAT_EDIT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "sat_mode.h"

/* Адрес предварительный: проверим на шаге 6 до прошивки */
#define SAT_EE_ADDR 0x1D00

typedef enum {
    SAT_F_RX,
    SAT_F_TX,
    SAT_F_TONE,
    SAT_F_WAKE
} sat_field_t;

/* Доступ к EEPROM: подключим к базовой прошивке на шаге 6 */
void sat_ee_read(uint16_t addr, void *buf, uint8_t size);
void sat_ee_write8(uint16_t addr, const void *buf);

bool sat_load(void);
void sat_save(void);
bool sat_edit_value(uint8_t slot, sat_field_t field, int32_t delta);
bool sat_edit_char(uint8_t slot, uint8_t pos, int8_t dir);

#endif
