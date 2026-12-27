#include "dev_test.h"
#include "eidos_wasm.h"
#include "level_cap.h"
#include "log.h"

#if PIEBOMON_ENABLE_DEV_TEST

static uint32_t s_pass;
static uint32_t s_fail;

static void check_eq(const char *label, uint32_t got, uint32_t expected)
{
    char buf[128];
    size_t pos = 0;

    if (got == expected) {
        s_pass++;
        pos = mod_buf_append_str(buf, sizeof(buf), pos, "[test] PASS ");
        pos = mod_buf_append_str(buf, sizeof(buf), pos, label);
    } else {
        s_fail++;
        pos = mod_buf_append_str(buf, sizeof(buf), pos, "[test] FAIL ");
        pos = mod_buf_append_str(buf, sizeof(buf), pos, label);
        pos = mod_buf_append_str(buf, sizeof(buf), pos, " got=");
        pos = mod_buf_append_u32(buf, sizeof(buf), pos, got);
        pos = mod_buf_append_str(buf, sizeof(buf), pos, " exp=");
        pos = mod_buf_append_u32(buf, sizeof(buf), pos, expected);
    }
    mod_log(buf);
}

static uint32_t run_exp_case(uint8_t level, uint32_t amount, uint8_t source)
{
    EidosMonExp e;
    uint8_t *raw = (uint8_t *)&e;
    size_t i;

    for (i = 0; i < sizeof(e); i++) {
        raw[i] = 0u;
    }

    e.h.size = (uint32_t)sizeof(e);
    e.h.kind = EIDOS_EVENT_MON_EXP;
    e.mon.place = EIDOS_MON_PARTY;
    e.mon.slot = 0u;
    e.level = level;
    e.amount = amount;
    e.source = source;

    level_cap_on_mon_exp((EidosEvent *)&e);
    return e.amount;
}

void dev_test_run(void)
{
    static const uint8_t expected_caps[] = {
        20, 30, 40, 50, 60, 70, 80, 100, 100
    };
    uint32_t badges;
    uint8_t cap;
    char summary[96];
    size_t pos = 0;

    s_pass = 0u;
    s_fail = 0u;

    /* Verifica tabella medaglie 0..8 (incluso clamp oltre 7). */
    for (badges = 0u; badges <= 8u; badges++) {
        char name[24];
        size_t n = 0;
        n = mod_buf_append_str(name, sizeof(name), n, "cap_badges_");
        mod_buf_append_u32(name, sizeof(name), n, badges);
        check_eq(name, level_cap_for_badges(badges), expected_caps[badges]);
    }

    /* Verifica handler mon.exp relativo al cap corrente letto da Eidos. */
    cap = level_cap_current();
    check_eq("below_cap_battle", run_exp_case((uint8_t)(cap - 1u), 250u, EIDOS_EXP_BATTLE), 250u);
    check_eq("at_cap_battle", run_exp_case(cap, 250u, EIDOS_EXP_BATTLE), 0u);
    check_eq("above_cap_battle", run_exp_case((uint8_t)(cap + 1u), 250u, EIDOS_EXP_BATTLE), 0u);
    check_eq("at_cap_daycare", run_exp_case(cap, 120u, EIDOS_EXP_DAYCARE), 0u);
    check_eq("at_cap_zero_exp", run_exp_case(cap, 0u, EIDOS_EXP_BATTLE), 0u);

    pos = mod_buf_append_str(summary, sizeof(summary), pos, "[test] DONE pass=");
    pos = mod_buf_append_u32(summary, sizeof(summary), pos, s_pass);
    pos = mod_buf_append_str(summary, sizeof(summary), pos, " fail=");
    mod_buf_append_u32(summary, sizeof(summary), pos, s_fail);
    mod_log(summary);
}

#else

void dev_test_run(void)
{
}

#endif