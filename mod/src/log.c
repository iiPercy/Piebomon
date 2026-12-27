#include "log.h"
#include "eidos_wasm.h"

void mod_log(const char *text)
{
    uint32_t len = 0;
    while (text[len] != '\0') {
        len++;
    }
    eidos_log(text, len);
}

size_t mod_buf_append_str(char *buf, size_t cap, size_t pos, const char *s)
{
    if (cap == 0u || pos >= cap - 1u) {
        return pos;
    }
    while (*s != '\0' && pos < cap - 1u) {
        buf[pos++] = *s++;
    }
    buf[pos] = '\0';
    return pos;
}

size_t mod_buf_append_u32(char *buf, size_t cap, size_t pos, uint32_t value)
{
    char tmp[10];
    size_t n = 0;

    if (cap == 0u || pos >= cap - 1u) {
        return pos;
    }
    do {
        tmp[n++] = (char)('0' + (value % 10u));
        value /= 10u;
    } while (value > 0u);

    while (n > 0u && pos < cap - 1u) {
        buf[pos++] = tmp[--n];
    }
    buf[pos] = '\0';
    return pos;
}