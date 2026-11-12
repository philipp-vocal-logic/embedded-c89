/* Central DLT RPC control binding and manual task flag identifiers. */
#ifndef APP_CONTROL_H
#define APP_CONTROL_H

#include "service/dlt_rpc.h"

/* DLT RPC manual control flag identifiers consumed on scheduled task runs. */
#define APP_RPC_FLAG_HEARTBEAT 0U
#define APP_RPC_FLAG_BUTTON 1U

void app_control_bind(dlt_rpc *rpc);

#endif /* APP_CONTROL_H */
