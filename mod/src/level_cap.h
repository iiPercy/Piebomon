#ifndef PIEBOMON_LEVEL_CAP_H
#define PIEBOMON_LEVEL_CAP_H

#include "eidos_wasm.h"

/* Restituisce il level cap corrente in base alle medaglie possedute. */
uint8_t level_cap_for_badges(uint32_t badges);
uint8_t level_cap_current(void);

/* Handler per EIDOS_EVENT_MON_EXP (blocco passivo EXP). */
int32_t level_cap_on_mon_exp(EidosEvent *event);

#endif