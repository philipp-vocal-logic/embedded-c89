#include "service/parameter_store.h"
#include "support/crc16.h"

static hal_bool is_valid_specification(const parameter_specification *specifications, hal_u8 index)
{
    hal_u8 previous;
    hal_bool valid = ((specifications[index].low_limit <= specifications[index].default_setting) &&
                      (specifications[index].default_setting <= specifications[index].high_limit))
                         ? HAL_TRUE
                         : HAL_FALSE;
    for (previous = 0U; previous < index; previous++)
    {
        valid = (specifications[previous].id == specifications[index].id) ? HAL_FALSE : valid;
    }
    return valid;
}

static hal_u8 find_slot(const parameter_store *store, hal_u8 id)
{
    hal_u8 index;
    hal_u8 slot = store->count;
    for (index = 0U; index < store->count; index++)
    {
        slot = (store->specifications[index].id == id) ? index : slot;
    }
    return slot;
}

static hal_bool is_store_ready(const parameter_store *store)
{
    return ((store != HAL_NULL) && (store->specifications != HAL_NULL) && (store->count > 0U) &&
            (store->count <= PARAMETER_MAX_COUNT))
               ? HAL_TRUE
               : HAL_FALSE;
}

static hal_status check_store_crc(const parameter_store *store)
{
    hal_status status = HAL_ERR_ARG;
    if (is_store_ready(store) == HAL_TRUE)
    {
        hal_u32 actual = crc16_ccitt_words(store->settings, store->count);
        status = (actual == store->crc) ? HAL_OK : HAL_ERR_CRC;
    }
    return status;
}

hal_status parameter_store_init(
    parameter_store *store,
    const parameter_specification *specifications,
    hal_u8 count)
{
    hal_u8 index;
    hal_status status = HAL_OK;
    if (store != HAL_NULL)
    {
        store->specifications = HAL_NULL;
        store->count = 0U;
    }
    if ((store == HAL_NULL) || (specifications == HAL_NULL) || (count == 0U) ||
        (count > PARAMETER_MAX_COUNT))
    {
        status = HAL_ERR_ARG;
    }
    for (index = 0U; (status == HAL_OK) && (index < count); index++)
    {
        status = (is_valid_specification(specifications, index) == HAL_TRUE) ? HAL_OK : HAL_ERR_ARG;
        store->settings[index] = specifications[index].default_setting;
    }
    if (status == HAL_OK)
    {
        store->specifications = specifications;
        store->count = count;
        store->crc = crc16_ccitt_words(store->settings, store->count);
    }
    return status;
}

hal_status parameter_store_verify(const parameter_store *store)
{
    return check_store_crc(store);
}

hal_status parameter_store_get(const parameter_store *store, hal_u8 id, hal_i32 *setting_out)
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

hal_status parameter_store_set(parameter_store *store, hal_u8 id, hal_i32 new_setting)
{
    hal_status status = check_store_crc(store);
    if (status == HAL_OK)
    {
        hal_u8 slot = find_slot(store, id);
        if (slot >= store->count)
        {
            status = HAL_ERR_ARG;
        }
        else if ((new_setting < store->specifications[slot].low_limit) ||
                 (new_setting > store->specifications[slot].high_limit))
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

hal_status parameter_store_reset(parameter_store *store)
{
    hal_status status = HAL_ERR_ARG;
    if (is_store_ready(store) == HAL_TRUE)
    {
        hal_u8 index;
        for (index = 0U; index < store->count; index++)
        {
            store->settings[index] = store->specifications[index].default_setting;
        }
        store->crc = crc16_ccitt_words(store->settings, store->count);
        status = HAL_OK;
    }
    return status;
}
