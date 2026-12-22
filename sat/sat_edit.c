#include <stddef.h>
#include <string.h>
#include "sat_edit.h"

#define SAT_MAGIC 0x5A71
#define FREQ_MAX  130000000  /* 1300 МГц */
#define TONE_MAX  2541       /* 254.1 Гц */

typedef struct {
    uint16_t     magic;
    uint16_t     crc;
    sat_preset_t slot[SAT_SLOTS];
    uint8_t      pad[4];
} sat_image_t;

_Static_assert(sizeof(sat_image_t) == 208, "bad image size");

/* CRC16-CCITT */
static uint16_t crc16(const uint8_t *p, size_t len)
{
    uint16_t crc = 0xFFFF;

    while (len--) {
        crc ^= (uint16_t)(*p++ << 8);
        for (int i = 0; i < 8; i++)
            crc = (uint16_t)((crc & 0x8000) ? (crc << 1) ^ 0x1021 : crc << 1);
    }
    return crc;
}

static uint16_t image_crc(const sat_image_t *img)
{
    return crc16((const uint8_t *)img + offsetof(sat_image_t, slot),
                 sizeof(img->slot));
}

bool sat_load(void)
{
    sat_image_t img;

    sat_ee_read(SAT_EE_ADDR, &img, sizeof(img));
    if (img.magic != SAT_MAGIC || img.crc != image_crc(&img))
        return false;
    for (uint8_t i = 0; i < SAT_SLOTS; i++) {
        img.slot[i].name[SAT_NAME_LEN - 1] = '\0';
        *sat_preset(i) = img.slot[i];
    }
    sat_select(0);
    return true;
}

void sat_save(void)
{
    sat_image_t img;

    memset(&img, 0, sizeof(img));
    img.magic = SAT_MAGIC;
    for (uint8_t i = 0; i < SAT_SLOTS; i++)
        img.slot[i] = *sat_preset(i);
    img.crc = image_crc(&img);

    for (uint16_t off = 0; off < sizeof(img); off += 8)
        sat_ee_write8((uint16_t)(SAT_EE_ADDR + off),
                      (const uint8_t *)&img + off);
}

bool sat_edit_value(uint8_t slot, sat_field_t field, int32_t delta)
{
    sat_preset_t *p = sat_preset(slot);
    int32_t value, max;

    if (p == NULL)
        return false;

    switch (field) {
    case SAT_F_RX:   value = (int32_t)p->rx; max = FREQ_MAX; break;
    case SAT_F_TX:   value = (int32_t)p->tx; max = FREQ_MAX; break;
    case SAT_F_TONE: value = p->tone;        max = TONE_MAX; break;
    case SAT_F_WAKE: value = p->wake_tone;   max = TONE_MAX; break;
    default:         return false;
    }

    if (delta > max - value || delta < -value)
        return false;
    value += delta;

    switch (field) {
    case SAT_F_RX:   p->rx = (uint32_t)value;        break;
    case SAT_F_TX:   p->tx = (uint32_t)value;        break;
    case SAT_F_TONE: p->tone = (uint16_t)value;      break;
    default:         p->wake_tone = (uint16_t)value; break;
    }
    return true;
}

bool sat_edit_char(uint8_t slot, uint8_t pos, int8_t dir)
{
    static const char set[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-";
    const int n = (int)sizeof(set) - 1;
    sat_preset_t *p = sat_preset(slot);

    if (p == NULL || pos >= SAT_NAME_LEN - 1 || dir == 0)
        return false;

    for (uint8_t i = 0; i < pos; i++)
        if (p->name[i] == '\0')
            p->name[i] = ' ';

    const char *found = p->name[pos] ? strchr(set, p->name[pos]) : NULL;
    int idx = found ? (int)(found - set) : 0;

    p->name[pos] = set[(idx + (dir > 0 ? 1 : n - 1)) % n];
    return true;
}
