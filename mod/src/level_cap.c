#include "level_cap.h"
#include "log.h"

/* Scaletta da docs/level-caps.md (prima della palestra successiva). */
static const uint8_t k_level_caps[] = {
    20,  /* 0 medaglie -> Levantopoli (Spighetto/Chicco/Maisello) */
    30,  /* 1 medaglia -> Zefiropoli (Aloe) */
    40,  /* 2 medaglie -> Austropoli (Artemisio) */
    50,  /* 3 medaglie -> Sciroccopoli (Camelia) */
    60,  /* 4 medaglie -> Libecciopoli (Rafan) */
    70,  /* 5 medaglie -> Ponentopoli (Anemone) */
    80,  /* 6 medaglie -> Mistralopoli (Silvestro) */
    100  /* 7-8 medaglie -> Boreduopoli (Aristide) e oltre */
};

uint8_t level_cap_for_badges(uint32_t badges)
{
    const uint32_t max_index =
        (uint32_t)(sizeof(k_level_caps) / sizeof(k_level_caps[0])) - 1u;

    if (badges >= max_index) {
        return k_level_caps[max_index];
    }
    return k_level_caps[badges];
}

uint8_t level_cap_current(void)
{
    return level_cap_for_badges(eidos_badge_count());
}

static void log_blocked_exp(const EidosMonExp *e, uint8_t cap, uint32_t blocked)
{
    char buf[128];
    size_t pos = 0;

    pos = mod_buf_append_str(buf, sizeof(buf), pos, "[level_cap] blocked ");
    pos = mod_buf_append_u32(buf, sizeof(buf), pos, blocked);
    pos = mod_buf_append_str(buf, sizeof(buf), pos, " exp (lv=");
    pos = mod_buf_append_u32(buf, sizeof(buf), pos, e->level);
    pos = mod_buf_append_str(buf, sizeof(buf), pos, " cap=");
    pos = mod_buf_append_u32(buf, sizeof(buf), pos, cap);
    pos = mod_buf_append_str(buf, sizeof(buf), pos, " src=");
    pos = mod_buf_append_str(
        buf,
        sizeof(buf),
        pos,
        (e->source == EIDOS_EXP_DAYCARE) ? "daycare" : "battle"
    );
    if (e->source == EIDOS_EXP_BATTLE) {
        pos = mod_buf_append_str(buf, sizeof(buf), pos, " slot=");
        pos = mod_buf_append_u32(buf, sizeof(buf), pos, e->mon.slot);
    }
    mod_buf_append_str(buf, sizeof(buf), pos, ")");
    mod_log(buf);
}

int32_t level_cap_on_mon_exp(EidosEvent *event)
{
    EidosMonExp *e;
    uint8_t cap;

    if (event == NULL || event->kind != EIDOS_EVENT_MON_EXP ||
        event->size < sizeof(EidosMonExp)) {
        return EIDOS_EVENT_CONTINUE;
    }

    e = (EidosMonExp *)event;
    cap = level_cap_current();

    if (e->level >= cap && e->amount > 0u) {
        uint32_t blocked = e->amount;
        e->amount = 0u;
        log_blocked_exp(e, cap, blocked);
    }

    /*
     * mon.exp non e' un evento refusable: il blocco avviene azzerando e->amount
     * e restituendo EIDOS_EVENT_CONTINUE (cosi' server, UI e salvataggio restano coerenti).
     */
    return EIDOS_EVENT_CONTINUE;
}