#include "eidos_wasm.h"

int32_t pb_battle_format_init(void);

static void say(const char *text)
{
    uint32_t len = 0;
    while (text[len] != '\0') {
        len++;
    }
    eidos_log(text, len);
}

EIDOS_EXPORT("eidos_mod_start")
int32_t eidos_mod_start(void)
{
    int32_t rc = pb_battle_format_init();
    if (rc != 0) {
        say("[pb] init failed");
        return rc;
    }
    say("[pb] mod started");
    return 0;
}

EIDOS_EXPORT("eidos_mod_stop")
void eidos_mod_stop(void)
{
    say("[pb] mod stopped");
}