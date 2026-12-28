#include "eidos_wasm.h"

/* Mappa 1:1 con option battle_format in settings.txt:
 * 0 = Default, 1 = Single, 2 = Double, 3 = Triple, 4 = Rotation
 */
enum {
    PB_FMT_DEFAULT  = 0,
    PB_FMT_SINGLE   = 1,
    PB_FMT_DOUBLE   = 2,
    PB_FMT_TRIPLE   = 3,
    PB_FMT_ROTATION = 4
};

static uint16_t g_last_trainer_id = 0;
static uint32_t g_seen_opp_mons   = 0;

static void log_str(const char *s)
{
    uint32_t n = 0;
    while (s[n] != '\0') {
        n++;
    }
    eidos_log(s, n);
}

static uint32_t fmt_u32(char *buf, uint32_t v)
{
    char tmp[10];
    uint32_t len = 0;
    uint32_t i = 0;

    if (v == 0) {
        buf[0] = '0';
        return 1;
    }
    while (v > 0) {
        tmp[len++] = (char)('0' + (v % 10u));
        v /= 10u;
    }
    while (len > 0) {
        buf[i++] = tmp[--len];
    }
    return i;
}

static void log_kv(const char *prefix, uint32_t value)
{
    char buf[64];
    uint32_t pos = 0;

    while (prefix[pos] != '\0' && pos < 50u) {
        buf[pos] = prefix[pos];
        pos++;
    }
    pos += fmt_u32(&buf[pos], value);
    eidos_log(buf, pos);
}

static uint32_t count_usable_player_mons(void)
{
    uint32_t total = eidos_party_count();
    uint32_t usable = 0;
    uint32_t i;

    for (i = 0; i < total; i++) {
        EidosMonRef ref;
        uint32_t hp = 0;
        uint32_t is_egg = 0;

        if (eidos_party_ref(i, &ref) != 0) {
            continue;
        }
        if (eidos_party_get(ref.handle, ref.place, ref.side, ref.box, ref.slot,
                            EIDOS_MON_FIELD_IS_EGG, &is_egg) == 0 && is_egg != 0) {
            continue;
        }
        if (eidos_party_get(ref.handle, ref.place, ref.side, ref.box, ref.slot,
                            EIDOS_MON_FIELD_HP, &hp) == 0 && hp > 0) {
            usable++;
        }
    }
    return usable;
}

static uint32_t required_mons_for_format(uint8_t fmt)
{
    switch (fmt) {
    case EIDOS_FORMAT_DOUBLE:   return 2u;
    case EIDOS_FORMAT_TRIPLE:   return 3u;
    case EIDOS_FORMAT_ROTATION: return 3u;
    default:                    return 1u;
    }
}

static int32_t on_trainer_mon(EidosEvent *event)
{
    EidosBattleTrainerMon *ev = (EidosBattleTrainerMon *)event;

    if (ev->trainer_id != g_last_trainer_id || ev->index == 0) {
        g_last_trainer_id = ev->trainer_id;
        g_seen_opp_mons = 0;
    }
    if ((uint32_t)ev->index + 1u > g_seen_opp_mons) {
        g_seen_opp_mons = (uint32_t)ev->index + 1u;
    }

    log_kv("[fmt] trainer_mon id=", ev->trainer_id);
    log_kv("[fmt] trainer_mon idx=", ev->index);
    return EIDOS_EVENT_CONTINUE;
}

static int32_t on_battle_start(EidosEvent *event)
{
    EidosBattleStart *ev = (EidosBattleStart *)event;
    int32_t choice;
    uint8_t target_fmt;
    uint32_t player_usable;
    uint32_t opp_count = 0;
    uint32_t needed;

    if (ev->format == 0xFFu) {
        log_str("[fmt] battle.start ignorato (format=0xFF)");
        return EIDOS_EVENT_CONTINUE;
    }

    player_usable = count_usable_player_mons();
    if (ev->trainer_id[0] != 0 && ev->trainer_id[0] == g_last_trainer_id) {
        opp_count = g_seen_opp_mons;
    }

    log_kv("[fmt] start wild=", ev->wild);
    log_kv("[fmt] start orig_fmt=", ev->format);
    log_kv("[fmt] start tr0=", ev->trainer_id[0]);
    log_kv("[fmt] start tr1=", ev->trainer_id[1]);
    log_kv("[fmt] start player_usable=", player_usable);
    log_kv("[fmt] start opp_seen_before=", opp_count);

    /* Reset contatore dopo averlo letto per questa lotta */
    g_last_trainer_id = 0;
    g_seen_opp_mons = 0;

    /* Per ora agiamo solo su lotte allenatore non-Multi */
    if (ev->wild != 0 || ev->format == EIDOS_FORMAT_MULTI || ev->trainer_id[1] != 0) {
        return EIDOS_EVENT_CONTINUE;
    }

    choice = eidos_setting_get("battle_format");
    if (choice <= PB_FMT_DEFAULT) {
        return EIDOS_EVENT_CONTINUE;
    }

    switch (choice) {
    case PB_FMT_SINGLE:   target_fmt = EIDOS_FORMAT_SINGLE;   break;
    case PB_FMT_DOUBLE:   target_fmt = EIDOS_FORMAT_DOUBLE;   break;
    case PB_FMT_TRIPLE:   target_fmt = EIDOS_FORMAT_TRIPLE;   break;
    case PB_FMT_ROTATION: target_fmt = EIDOS_FORMAT_ROTATION; break;
    default:              return EIDOS_EVENT_CONTINUE;
    }

    needed = required_mons_for_format(target_fmt);
    if (player_usable < needed) {
        log_str("[fmt] fallback: player_usable < needed");
        return EIDOS_EVENT_CONTINUE;
    }

    /* Se opp_seen_before == 0, trainer_mon scatta dopo battle.start:
     * in quel caso il log ci dira' subito se serve un controllo per trainer_id
     * o una verifica sull'espansione dei party in Kenon.
     */
    if (opp_count > 0 && opp_count < needed) {
        log_str("[fmt] fallback: opp_count < needed");
        return EIDOS_EVENT_CONTINUE;
    }

    ev->format = target_fmt;
    log_kv("[fmt] applicato new_fmt=", ev->format);
    return EIDOS_EVENT_CONTINUE;
}

int32_t pb_battle_format_init(void)
{
    int32_t rc;

    rc = eidos_on(EIDOS_EVENT_BATTLE_TRAINER_MON, (uint32_t)(uintptr_t)on_trainer_mon);
    if (rc != 0) {
        return rc;
    }
    return eidos_on(EIDOS_EVENT_BATTLE_START, (uint32_t)(uintptr_t)on_battle_start);
}