/* Board wiring: generated signal/task tables plus their initialisation. */
#ifndef WIRING_H
#define WIRING_H

#include "gen/wiring_gen.h"

/* Configures every signal in WIRING_SIGNALS; stops at the first failure. */
hal_status wiring_init(void);

#endif /* WIRING_H */
