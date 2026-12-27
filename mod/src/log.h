#ifndef PIEBOMON_LOG_H
#define PIEBOMON_LOG_H

#include <stddef.h>
#include <stdint.h>

/* Scrive una riga intera nel mod log. */
void mod_log(const char *text);

/* Helpers per costruire righe di log in un buffer fisso (senza libc). */
size_t mod_buf_append_str(char *buf, size_t cap, size_t pos, const char *s);
size_t mod_buf_append_u32(char *buf, size_t cap, size_t pos, uint32_t value);

#endif