#include "support/param_store.h"
#include "support/crc16.h"

static hal_bool is_valid_spec(const param_spec *specs, hal_u8 index)
{
    hal_u8 prev;
    hal_bool valid = ((specs[index].low_limit <= specs[index].default_setting) &&
                      (specs[index].default_setting <= specs[index].high_limit))
                         ? HAL_TRUE
                         : HAL_FALSE;
    for (prev = 0U; prev < index; prev++)
    {
        valid = (specs[prev].id == specs[index].id) ? HAL_FALSE : valid;
    }
    return valid;
}

static hal_u8 find_slot(const param_store *store, hal_u8 id)
{
    hal_u8 index;
    hal_u8 slot = store->count;
    for (index = 0U; index < store->count; index++)
    {
        slot = (store->specs[index].id == id) ? index : slot;
    }
    return slot;
}

static hal_bool is_store_ready(const param_store *store)
{
    return ((store != HAL_NULL) && (store->specs != HAL_NULL) && (store->count > 0U) &&
            (store->count <= PARAM_MAX_COUNT))
               ? HAL_TRUE
               : HAL_FALSE;
}

static hal_status check_store_crc(const param_store *store)
{
    hal_status status = HAL_ERR_ARG;
    if (is_store_ready(store) == HAL_TRUE)
    {
        hal_u32 actual = crc16_ccitt_words(store->settings, store->count);
        status = (actual == store->crc) ? HAL_OK : HAL_ERR_CRC;
    }
    return status;
}

hal_status param_store_init(param_store *store, const param_spec *specs, hal_u8 count)
{
    hal_u8 index;
    hal_status status = HAL_OK;
    if (store != HAL_NULL)
    {
        store->specs = HAL_NULL;
        store->count = 0U;
    }
    if ((store == HAL_NULL) || (specs == HAL_NULL) || (count == 0U) || (count > PARAM_MAX_COUNT))
    {
        status = HAL_ERR_ARG;
    }
    for (index = 0U; (status == HAL_OK) && (index < count); index++)
    {
        status = (is_valid_spec(specs, index) == HAL_TRUE) ? HAL_OK : HAL_ERR_ARG;
        store->settings[index] = specs[index].default_setting;
    }
    if (status == HAL_OK)
    {
        store->specs = specs;
        store->count = count;
        store->crc = crc16_ccitt_words(store->settings, store->count);
    }
    return status;
}

hal_status param_store_verify(const param_store *store)
{
    return check_store_crc(store);
}

hal_status param_store_get(const param_store *store, hal_u8 id, hal_i32 *setting_out)
{
    hal_status status = (setting_out != HAL_NULL) ? check_store_crc(store) : HAL_ERR_ARG;
    if (status == HAL_OK)
    {
        hal_u8 slot = find_slot(store, id);
        status = (slot < store->count) ? HAL_OK : HAL_ERR_ARG;
        if (status == HAL_OK)
        {
            *setting_out = store->settings[slot];
        }
    }
    return status;
}

hal_status param_store_set(param_store *store, hal_u8 id, hal_i32 new_setting)
{
    hal_status status = check_store_crc(store);
    if (status == HAL_OK)
    {
        hal_u8 slot = find_slot(store, id);
        if (slot >= store->count)
        {
            status = HAL_ERR_ARG;
        }
        else if ((new_setting < store->specs[slot].low_limit) ||
                 (new_setting > store->specs[slot].high_limit))
        {
            status = HAL_ERR_RANGE;
        }
        else
        {
            store->settings[slot] = new_setting;
            store->crc = crc16_ccitt_words(store->settings, store->count);
        }
    }
    return status;
}

hal_status param_store_reset(param_store *store)
{
    hal_status status = HAL_ERR_ARG;
    if (is_store_ready(store) == HAL_TRUE)
    {
        hal_u8 index;
        for (index = 0U; index < store->count; index++)
        {
            store->settings[index] = store->specs[index].default_setting;
        }
        store->crc = crc16_ccitt_words(store->settings, store->count);
        status = HAL_OK;
    }
    return status;
}
