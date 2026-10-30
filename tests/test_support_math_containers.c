#include "min_test.h"
#include "support/containers.h"
#include "support/dsp_math.h"

/* @trace("REQ-MATH") */
static void test_saturating_add_sub_and_abs(void)
{
    MT_CHECK(dsp_sat_add(100, 250) == 350);
    MT_CHECK(dsp_sat_add(-100, -250) == -350);
    MT_CHECK(dsp_sat_add(HAL_I32_MAX, 1) == HAL_I32_MAX);
    MT_CHECK(dsp_sat_add(HAL_I32_MAX - 5, 10) == HAL_I32_MAX);
    MT_CHECK(dsp_sat_add(HAL_I32_MIN, -1) == HAL_I32_MIN);
    MT_CHECK(dsp_sat_add(HAL_I32_MIN + 5, -10) == HAL_I32_MIN);

    MT_CHECK(dsp_sat_sub(500, 200) == 300);
    MT_CHECK(dsp_sat_sub(HAL_I32_MAX, -1) == HAL_I32_MAX);
    MT_CHECK(dsp_sat_sub(0, HAL_I32_MIN) == HAL_I32_MAX);
    MT_CHECK(dsp_sat_sub(-1, HAL_I32_MIN) == HAL_I32_MAX);
    MT_CHECK(dsp_sat_sub(HAL_I32_MIN, 1) == HAL_I32_MIN);
    MT_CHECK(dsp_sat_sub(HAL_I32_MIN + 3, 10) == HAL_I32_MIN);

    MT_CHECK(dsp_abs_sat(0) == 0);
    MT_CHECK(dsp_abs_sat(42) == 42);
    MT_CHECK(dsp_abs_sat(-42) == 42);
    MT_CHECK(dsp_abs_sat(HAL_I32_MAX) == HAL_I32_MAX);
    MT_CHECK(dsp_abs_sat(HAL_I32_MIN) == HAL_I32_MAX);
}

/* @trace("REQ-MATH") */
static void test_clamp_deadband_slew_and_lerp(void)
{
    hal_i32 result = 0;

    MT_CHECK(dsp_clamp(50, 0, 100, &result) == HAL_OK);
    MT_CHECK(result == 50);
    MT_CHECK(dsp_clamp(-20, 0, 100, &result) == HAL_OK);
    MT_CHECK(result == 0);
    MT_CHECK(dsp_clamp(250, 0, 100, &result) == HAL_OK);
    MT_CHECK(result == 100);
    MT_CHECK(dsp_clamp(10, 50, 50, &result) == HAL_OK);
    MT_CHECK(result == 50);
    MT_CHECK(dsp_clamp(10, 50, 40, &result) == HAL_ERR_ARG);
    MT_CHECK(dsp_clamp(10, 0, 100, HAL_NULL) == HAL_ERR_ARG);

    MT_CHECK(dsp_deadband(5, 10, &result) == HAL_OK);
    MT_CHECK(result == 0);
    MT_CHECK(dsp_deadband(-10, 10, &result) == HAL_OK);
    MT_CHECK(result == 0);
    MT_CHECK(dsp_deadband(25, 10, &result) == HAL_OK);
    MT_CHECK(result == 15);
    MT_CHECK(dsp_deadband(-25, 10, &result) == HAL_OK);
    MT_CHECK(result == -15);
    MT_CHECK(dsp_deadband(5, -1, &result) == HAL_ERR_ARG);
    MT_CHECK(dsp_deadband(5, 10, HAL_NULL) == HAL_ERR_ARG);

    MT_CHECK(dsp_slew_limit(100, 200, 30, &result) == HAL_OK);
    MT_CHECK(result == 130);
    MT_CHECK(dsp_slew_limit(100, 50, 30, &result) == HAL_OK);
    MT_CHECK(result == 70);
    MT_CHECK(dsp_slew_limit(100, 115, 30, &result) == HAL_OK);
    MT_CHECK(result == 115);
    MT_CHECK(dsp_slew_limit(-2000000000, 2000000000, 500, &result) == HAL_OK);
    MT_CHECK(result == -1999999500);
    MT_CHECK(dsp_slew_limit(0, 10, -1, &result) == HAL_ERR_ARG);
    MT_CHECK(dsp_slew_limit(0, 10, 5, HAL_NULL) == HAL_ERR_ARG);

    MT_CHECK(dsp_lerp_q8(100, 300, 0, &result) == HAL_OK);
    MT_CHECK(result == 100);
    MT_CHECK(dsp_lerp_q8(100, 300, 128, &result) == HAL_OK);
    MT_CHECK(result == 200);
    MT_CHECK(dsp_lerp_q8(300, 100, 64, &result) == HAL_OK);
    MT_CHECK(result == 250);
    MT_CHECK(dsp_lerp_q8(100, 300, 256, &result) == HAL_OK);
    MT_CHECK(result == 300);
    MT_CHECK(dsp_lerp_q8(100, 300, -1, &result) == HAL_ERR_RANGE);
    MT_CHECK(dsp_lerp_q8(100, 300, 257, &result) == HAL_ERR_RANGE);
    MT_CHECK(dsp_lerp_q8(100, 300, 128, HAL_NULL) == HAL_ERR_ARG);
}

/* @trace("REQ-QUEUE") */
static void test_ring_queue_fifo_and_wraparound(void)
{
    ring_queue queue;
    hal_i32 out = 0;

    MT_CHECK(ring_queue_init(&queue, 3U) == HAL_OK);
    MT_CHECK(ring_queue_is_empty(&queue) == HAL_TRUE);
    MT_CHECK(ring_queue_is_full(&queue) == HAL_FALSE);
    MT_CHECK(ring_queue_count(&queue) == 0U);

    MT_CHECK(ring_queue_push(&queue, 10) == HAL_OK);
    MT_CHECK(ring_queue_push(&queue, 20) == HAL_OK);
    MT_CHECK(ring_queue_push(&queue, 30) == HAL_OK);
    MT_CHECK(ring_queue_is_full(&queue) == HAL_TRUE);
    MT_CHECK(ring_queue_push(&queue, 40) == HAL_ERR_FULL);

    MT_CHECK(ring_queue_peek(&queue, &out) == HAL_OK);
    MT_CHECK(out == 10);
    MT_CHECK(ring_queue_pop(&queue, &out) == HAL_OK);
    MT_CHECK(out == 10);
    MT_CHECK(ring_queue_pop(&queue, &out) == HAL_OK);
    MT_CHECK(out == 20);

    /* Wrap head and tail across capacity boundary. */
    MT_CHECK(ring_queue_push(&queue, 40) == HAL_OK);
    MT_CHECK(ring_queue_push(&queue, 50) == HAL_OK);
    MT_CHECK(ring_queue_count(&queue) == 3U);

    MT_CHECK(ring_queue_pop(&queue, &out) == HAL_OK);
    MT_CHECK(out == 30);
    MT_CHECK(ring_queue_pop(&queue, &out) == HAL_OK);
    MT_CHECK(out == 40);
    MT_CHECK(ring_queue_pop(&queue, &out) == HAL_OK);
    MT_CHECK(out == 50);
    MT_CHECK(ring_queue_pop(&queue, &out) == HAL_ERR_EMPTY);
    MT_CHECK(ring_queue_peek(&queue, &out) == HAL_ERR_EMPTY);

    MT_CHECK(ring_queue_push(&queue, 99) == HAL_OK);
    MT_CHECK(ring_queue_clear(&queue) == HAL_OK);
    MT_CHECK(ring_queue_is_empty(&queue) == HAL_TRUE);
}

/* @trace("REQ-QUEUE") */
static void test_ring_queue_invalid_arguments(void)
{
    ring_queue queue;
    hal_i32 out = 0;

    MT_CHECK(ring_queue_init(HAL_NULL, 4U) == HAL_ERR_ARG);
    MT_CHECK(ring_queue_init(&queue, 0U) == HAL_ERR_ARG);
    MT_CHECK(ring_queue_init(&queue, (hal_u8)(RING_QUEUE_MAX_CAP + 1U)) == HAL_ERR_ARG);
    MT_CHECK(ring_queue_push(&queue, 1) == HAL_ERR_ARG);
    MT_CHECK(ring_queue_pop(&queue, &out) == HAL_ERR_ARG);
    MT_CHECK(ring_queue_peek(&queue, &out) == HAL_ERR_ARG);
    MT_CHECK(ring_queue_clear(&queue) == HAL_ERR_ARG);

    MT_CHECK(ring_queue_init(&queue, 2U) == HAL_OK);
    MT_CHECK(ring_queue_pop(&queue, HAL_NULL) == HAL_ERR_ARG);
    MT_CHECK(ring_queue_peek(&queue, HAL_NULL) == HAL_ERR_ARG);
    MT_CHECK(ring_queue_count(HAL_NULL) == 0U);
    MT_CHECK(ring_queue_is_empty(HAL_NULL) == HAL_TRUE);
    MT_CHECK(ring_queue_is_full(HAL_NULL) == HAL_FALSE);
}

/* @trace("REQ-STACK") */
static void test_lifo_stack_operations_and_failures(void)
{
    lifo_stack stack;
    hal_i32 out = 0;

    MT_CHECK(lifo_stack_init(HAL_NULL, 4U) == HAL_ERR_ARG);
    MT_CHECK(lifo_stack_init(&stack, 0U) == HAL_ERR_ARG);
    MT_CHECK(lifo_stack_init(&stack, (hal_u8)(LIFO_STACK_MAX_CAP + 1U)) == HAL_ERR_ARG);
    MT_CHECK(lifo_stack_push(&stack, 1) == HAL_ERR_ARG);

    MT_CHECK(lifo_stack_init(&stack, 2U) == HAL_OK);
    MT_CHECK(lifo_stack_is_empty(&stack) == HAL_TRUE);
    MT_CHECK(lifo_stack_pop(&stack, &out) == HAL_ERR_EMPTY);
    MT_CHECK(lifo_stack_peek(&stack, &out) == HAL_ERR_EMPTY);

    MT_CHECK(lifo_stack_push(&stack, 11) == HAL_OK);
    MT_CHECK(lifo_stack_push(&stack, 22) == HAL_OK);
    MT_CHECK(lifo_stack_is_full(&stack) == HAL_TRUE);
    MT_CHECK(lifo_stack_count(&stack) == 2U);
    MT_CHECK(lifo_stack_push(&stack, 33) == HAL_ERR_FULL);

    MT_CHECK(lifo_stack_peek(&stack, &out) == HAL_OK);
    MT_CHECK(out == 22);
    MT_CHECK(lifo_stack_pop(&stack, &out) == HAL_OK);
    MT_CHECK(out == 22);
    MT_CHECK(lifo_stack_pop(&stack, &out) == HAL_OK);
    MT_CHECK(out == 11);
    MT_CHECK(lifo_stack_is_empty(&stack) == HAL_TRUE);

    MT_CHECK(lifo_stack_push(&stack, 77) == HAL_OK);
    MT_CHECK(lifo_stack_clear(&stack) == HAL_OK);
    MT_CHECK(lifo_stack_count(&stack) == 0U);
    MT_CHECK(lifo_stack_pop(&stack, HAL_NULL) == HAL_ERR_ARG);
    MT_CHECK(lifo_stack_peek(&stack, HAL_NULL) == HAL_ERR_ARG);
    MT_CHECK(lifo_stack_clear(HAL_NULL) == HAL_ERR_ARG);
}

int main(void)
{
    test_saturating_add_sub_and_abs();
    test_clamp_deadband_slew_and_lerp();
    test_ring_queue_fifo_and_wraparound();
    test_ring_queue_invalid_arguments();
    test_lifo_stack_operations_and_failures();
    return MT_EXIT();
}
