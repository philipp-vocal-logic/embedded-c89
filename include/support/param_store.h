/* Static parameter table with range validation and CRC-16-CCITT integrity check. */
#ifndef PARAM_STORE_H
#define PARAM_STORE_H

#include "hal/hal_types.h"

#define PARAM_MAX_COUNT 8U

typedef struct
{
    hal_u8 id;
    hal_i32 low_limit;
    hal_i32 high_limit;
    hal_i32 default_setting;
} param_spec;

typedef struct
{
    const param_spec *specs;
    hal_u8 count;
    hal_i32 settings[PARAM_MAX_COUNT];
    hal_u32 crc;
} param_store;

hal_status param_store_init(param_store *store, const param_spec *specs, hal_u8 count);
hal_status param_store_get(const param_store *store, hal_u8 id, hal_i32 *setting_out);
hal_status param_store_set(param_store *store, hal_u8 id, hal_i32 new_setting);
hal_status param_store_reset(param_store *store);
hal_status param_store_verify(const param_store *store);

#endif /* PARAM_STORE_H */
