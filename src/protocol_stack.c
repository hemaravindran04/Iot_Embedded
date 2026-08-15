#include "protocol_stack.h"
#include <string.h>

#define MAX_FRAME_LEN 256

proto_status_t proto_init(proto_stack_t *stack, proto_type_t type,
                           proto_rx_callback_t rx_callback, void *user_ctx)
{
    if (stack == NULL || rx_callback == NULL) {
        return PROTO_ERR_INVALID_ARG;
    }

    memset(stack, 0, sizeof(*stack));
    stack->type = type;
    stack->rx_callback = rx_callback;
    stack->user_ctx = user_ctx;
    stack->initialised = 1;

    return PROTO_OK;
}

proto_status_t proto_send(proto_stack_t *stack, const uint8_t *data, size_t len)
{
    if (stack == NULL || !stack->initialised) {
        return PROTO_ERR_NOT_INITIALISED;
    }
    if (data == NULL || len == 0 || len > MAX_FRAME_LEN) {
        return PROTO_ERR_INVALID_ARG;
    }

    /* Real firmware would hand this off to the radio's TX FIFO here. */
    stack->frames_sent++;
    return PROTO_OK;
}

proto_status_t proto_simulate_interrupt(proto_stack_t *stack, const uint8_t *data, size_t len)
{
    if (stack == NULL || !stack->initialised) {
        return PROTO_ERR_NOT_INITIALISED;
    }
    if (data == NULL || len == 0) {
        stack->rx_errors++;
        return PROTO_ERR_INVALID_ARG;
    }
    if (len > MAX_FRAME_LEN) {
        stack->rx_errors++;
        return PROTO_ERR_BUFFER_FULL;
    }

    /* Interrupt-context handoff: keep this path short, just record the
     * frame and invoke the registered callback (the "bottom half"). */
    stack->frames_received++;
    stack->rx_callback(data, len, stack->user_ctx);

    return PROTO_OK;
}

void proto_shutdown(proto_stack_t *stack)
{
    if (stack != NULL) {
        stack->initialised = 0;
        stack->rx_callback = NULL;
    }
}
