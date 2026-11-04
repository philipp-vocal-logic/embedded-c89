/* Static parameter table with range validation and CRC-16-CCITT integrity check. */
#ifndef PARAMETER_STORE_H
#define PARAMETER_STORE_H

#include "hal/hal_types.h"

#define PARAMETER_MAX_COUNT 8U

typedef struct
{
    hal_u8 id;
    hal_i32 low_limit;
    hal_i32 high_limit;
    hal_i32 default_setting;
} parameter_specification;

typedef struct
{
    const parameter_specification *specifications;
    hal_u8 count;
    hal_i32 settings[PARAMETER_MAX_COUNT];
    hal_u32 crc;
} parameter_store;

hal_status parameter_store_init(
    parameter_store *store,
    const parameter_specification *specifications,
    hal_u8 count);
hal_status parameter_store_get(const parameter_store *store, hal_u8 id, hal_i32 *setting_out);
hal_status parameter_store_set(parameter_store *store, hal_u8 id, hal_i32 new_setting);
hal_status parameter_store_reset(parameter_store *store);
hal_status parameter_store_verify(const parameter_store *store);

#endif /* PARAMETER_STORE_H */
