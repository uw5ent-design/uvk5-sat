#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include "sat_mode.h"
#include "sat_edit.h"

/* Отправку в UART подключим на шаге 6 */
void sat_proto_write(const char *s);
void sat_proto_line(const char *line);

static bool word(const char **p, char *out, size_t size)
{
    size_t n = 0;

    while (**p == ' ')
        (*p)++;
    while (**p && **p != ' ' && **p != '\r' && **p != '\n') {
        if (n + 1 >= size)
            return false;
        out[n++] = *(*p)++;
    }
    out[n] = '\0';
    return n > 0;
}

static bool number(const char **p, uint32_t max, uint32_t *out)
{
    char w[11];
    uint32_t v = 0;

    if (!word(p, w, sizeof(w)))
        return false;
    for (const char *c = w; *c; c++) {
        uint32_t d = (uint32_t)(*c - '0');
        if (*c < '0' || d > 9 || d > max || v > (max - d) / 10)
            return false;
        v = v * 10 + d;
    }
    *out = v;
    return true;
}

static void put_num(uint32_t v)
{
    char buf[12];
    char *s = &buf[11];

    *s = '\0';
    do {
        *--s = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    sat_proto_write(" ");
    sat_proto_write(s);
}

static bool set_slot(const char **p, sat_preset_t *slot)
{
    sat_preset_t t;
    uint32_t rx, tx, tone, wake;

    memset(&t, 0, sizeof(t));
    if (!word(p, t.name, sizeof(t.name)) ||
        !number(p, 130000000, &rx) || !number(p, 130000000, &tx) ||
        !number(p, 2541, &tone) || !number(p, 2541, &wake))
        return false;
    t.rx = rx;
    t.tx = tx;
    t.tone = (uint16_t)tone;
    t.wake_tone = (uint16_t)wake;
    *slot = t;
    return true;
}

static bool run(const char *p)
{
    char cmd[5], arg[2];
    uint32_t n;

    if (!word(&p, cmd, sizeof(cmd)))
        return false;

    if (!strcmp(cmd, "SAVE")) {
        sat_save();
        return true;
    }
    if (!strcmp(cmd, "LOAD"))
        return sat_load();
    if (!strcmp(cmd, "DOP")) {
        if (!word(&p, arg, sizeof(arg)) || (arg[0] != '+' && arg[0] != '-'))
            return false;
        sat_doppler(arg[0] == '+' ? 1 : -1);
        return true;
    }
    if (!strcmp(cmd, "WAKE")) {
        if (!number(&p, 1, &n))
            return false;
        sat_wake(n != 0);
        return true;
    }

    if (!number(&p, SAT_SLOTS - 1, &n))
        return false;
    sat_preset_t *s = sat_preset((uint8_t)n);

    if (!strcmp(cmd, "SEL"))
        return sat_select((uint8_t)n);
    if (!strcmp(cmd, "SET"))
        return set_slot(&p, s);
    if (!strcmp(cmd, "GET")) {
        sat_proto_write(s->name[0] ? s->name : "-");
        put_num(s->rx);
        put_num(s->tx);
        put_num(s->tone);
        put_num(s->wake_tone);
        sat_proto_write("\r\n");
        return true;
    }
    return false;
}

void sat_proto_line(const char *line)
{
    sat_proto_write(run(line) ? "OK\r\n" : "ERR\r\n");
}
