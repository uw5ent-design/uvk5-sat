#include <stddef.h>
#include <string.h>
#include "sat_mode.h"

#define UHF_MIN   30000000UL  /* 300 МГц */
#define DOP_STEP  250         /* 2.5 кГц */
#define DOP_MAX   4

static sat_preset_t presets[SAT_SLOTS];
static uint8_t      current;
static int8_t       doppler;
static bool         wake;

void sat_init(void)
{
    static const sat_preset_t so50 = {
        "SO-50", 43679500, 14585000, 670, 744
    };

    memset(presets, 0, sizeof(presets));
    presets[0] = so50;
    sat_select(0);
}

sat_preset_t *sat_preset(uint8_t slot)
{
    return slot < SAT_SLOTS ? &presets[slot] : NULL;
}

bool sat_select(uint8_t slot)
{
    if (slot >= SAT_SLOTS || presets[slot].rx == 0)
        return false;
    current = slot;
    doppler = 0;
    wake = false;
    return true;
}

void sat_doppler(int8_t dir)
{
    if (dir > 0 && doppler < DOP_MAX)
        doppler++;
    else if (dir < 0 && doppler > -DOP_MAX)
        doppler--;
}

void sat_wake(bool on)
{
    wake = on;
}

/* Доплер сдвигает только UHF, RX и TX в разные стороны */
static uint32_t shifted(uint32_t freq, int32_t sign)
{
    if (freq < UHF_MIN)
        return freq;
    return (uint32_t)((int32_t)freq + sign * doppler * DOP_STEP);
}

uint32_t sat_rx_freq(void)
{
    return shifted(presets[current].rx, 1);
}

uint32_t sat_tx_freq(void)
{
    return shifted(presets[current].tx, -1);
}

uint16_t sat_tx_tone(void)
{
    return wake ? presets[current].wake_tone : presets[current].tone;
}
