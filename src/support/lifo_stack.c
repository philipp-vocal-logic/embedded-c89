#include "support/lifo_stack.h"

static hal_bool is_stack_ready(const lifo_stack *stack)
{
    return ((stack != HAL_NULL) && (stack->capacity > 0U) &&
            (stack->capacity <= LIFO_STACK_MAX_CAPACITY))
               ? HAL_TRUE
               : HAL_FALSE;
}

hal_status lifo_stack_init(lifo_stack *stack, hal_u8 capacity)
{
    hal_status status = HAL_ERR_ARG;
    if (stack != HAL_NULL)
    {
        stack->capacity = 0U;
        if ((capacity > 0U) && (capacity <= LIFO_STACK_MAX_CAPACITY))
        {
            stack->capacity = capacity;
            stack->top = 0U;
            status = HAL_OK;
        }
    }
    return status;
}

hal_status lifo_stack_push(lifo_stack *stack, hal_i32 sample)
{
    hal_status status = HAL_ERR_ARG;
    if (is_stack_ready(stack) == HAL_TRUE)
    {
        if (stack->top >= stack->capacity)
        {
            status = HAL_ERR_FULL;
        }
        else
        {
            stack->slots[stack->top] = sample;
            stack->top++;
            status = HAL_OK;
        }
    }
    return status;
}

hal_status lifo_stack_pop(lifo_stack *stack, hal_i32 *sample)
{
    hal_status status = HAL_ERR_ARG;
    if ((is_stack_ready(stack) == HAL_TRUE) && (sample != HAL_NULL))
    {
        if (stack->top == 0U)
        {
            status = HAL_ERR_EMPTY;
        }
        else
        {
            stack->top--;
            *sample = stack->slots[stack->top];
            status = HAL_OK;
        }
    }
    return status;
}

hal_status lifo_stack_peek(const lifo_stack *stack, hal_i32 *sample)
{
    hal_status status = HAL_ERR_ARG;
    if ((is_stack_ready(stack) == HAL_TRUE) && (sample != HAL_NULL))
    {
        if (stack->top == 0U)
        {
            status = HAL_ERR_EMPTY;
        }
        else
        {
            *sample = stack->slots[stack->top - 1U];
            status = HAL_OK;
        }
    }
    return status;
}

hal_status lifo_stack_clear(lifo_stack *stack)
{
    hal_status status = HAL_ERR_ARG;
    if (is_stack_ready(stack) == HAL_TRUE)
    {
        stack->top = 0U;
        status = HAL_OK;
    }
    return status;
}

hal_u8 lifo_stack_count(const lifo_stack *stack)
{
    return (is_stack_ready(stack) == HAL_TRUE) ? stack->top : 0U;
}

hal_bool lifo_stack_is_empty(const lifo_stack *stack)
{
    return ((is_stack_ready(stack) == HAL_FALSE) || (stack->top == 0U)) ? HAL_TRUE : HAL_FALSE;
}

hal_bool lifo_stack_is_full(const lifo_stack *stack)
{
    return ((is_stack_ready(stack) == HAL_TRUE) && (stack->top >= stack->capacity))
               ? HAL_TRUE
               : HAL_FALSE;
}
