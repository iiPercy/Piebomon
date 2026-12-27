/*
 * Entrypoint della mod. Registra gli handler esportati dai moduli in src/.
 */

#include "eidos_wasm.h"
#include "level_cap.h"
#include "log.h"

static int32_t on_battle_start(EidosEvent *event)
{
    char buf[96];
    size_t pos = 0;

    (void)event;
    pos = mod_buf_append_str(buf, sizeof(buf), pos, "[battle] start (badges=");
    pos = mod_buf_append_u32(buf, sizeof(buf), pos, eidos_badge_count());
    pos = mod_buf_append_str(buf, sizeof(buf), pos, " cap=");
    pos = mod_buf_append_u32(buf, sizeof(buf), pos, level_cap_current());
    mod_buf_append_str(buf, sizeof(buf), pos, ")");
    mod_log(buf);
    return EIDOS_EVENT_CONTINUE;
}

EIDOS_EXPORT("eidos_mod_start")
int32_t eidos_mod_start(void)
{
    int32_t rc;

    mod_log("mod started (level_cap v0.1)");

    rc = eidos_on(EIDOS_EVENT_BATTLE_START, (uint32_t)(uintptr_t)on_battle_start);
    if (rc != 0) {
        mod_log("error: failed to bind EIDOS_EVENT_BATTLE_START");
        return rc;
    }

    rc = eidos_on(EIDOS_EVENT_MON_EXP, (uint32_t)(uintptr_t)level_cap_on_mon_exp);
    if (rc != 0) {
        mod_log("error: failed to bind EIDOS_EVENT_MON_EXP");
        return rc;
    }

    return 0;
}

EIDOS_EXPORT("eidos_mod_stop")
void eidos_mod_stop(void)
{
    mod_log("mod stopped");
}