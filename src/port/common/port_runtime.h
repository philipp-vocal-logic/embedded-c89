/* Shared bare-metal C runtime initialization (.data copy, .bss zero, main). */
#ifndef PORT_RUNTIME_H
#define PORT_RUNTIME_H

void port_runtime_start(void);

#endif /* PORT_RUNTIME_H */
