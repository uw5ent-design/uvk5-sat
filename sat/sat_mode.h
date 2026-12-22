#ifndef SAT_MODE_H
#define SAT_MODE_H

#include <stdbool.h>
#include <stdint.h>

#define SAT_SLOTS    10
#define SAT_NAME_LEN 8

/* Частоты в единицах 10 Гц, тоны CTCSS в 0.1 Гц */
typedef struct {
    char     name[SAT_NAME_LEN];
    uint32_t rx;
    uint32_t tx;
    uint16_t tone;
    uint16_t wake_tone;
} sat_preset_t;

void          sat_init(void);
sat_preset_t *sat_preset(uint8_t slot);
bool          sat_select(uint8_t slot);
void          sat_doppler(int8_t dir);
void          sat_wake(bool on);
uint32_t      sat_rx_freq(void);
uint32_t      sat_tx_freq(void);
uint16_t      sat_tx_tone(void);

#endif
