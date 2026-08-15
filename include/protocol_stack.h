#ifndef PROTOCOL_STACK_H
#define PROTOCOL_STACK_H

#include <stdint.h>
#include <stddef.h>

typedef enum {
    PROTO_OK = 0,
    PROTO_ERR_NOT_INITIALISED = -1,
    PROTO_ERR_INVALID_ARG = -2,
    PROTO_ERR_BUFFER_FULL = -3,
    PROTO_ERR_TIMEOUT = -4
} proto_status_t;

typedef enum {
    PROTO_WIFI = 0,
    PROTO_ZIGBEE = 1,
    PROTO_PAN = 2
} proto_type_t;

/* Callback invoked from the (simulated) interrupt context whenever a frame
 * arrives on the wire. Kept minimal and non-blocking, consistent with real
 * ISR constraints -- the handler just stages the frame for the main loop. */
typedef void (*proto_rx_callback_t)(const uint8_t *data, size_t len, void *user_ctx);

typedef struct {
    proto_type_t type;
    uint8_t initialised;
    uint32_t frames_sent;
    uint32_t frames_received;
    uint32_t rx_errors;
    proto_rx_callback_t rx_callback;
    void *user_ctx;
} proto_stack_t;

/* Device initialisation: brings up the low-level radio/PHY, clears counters,
 * and registers the RX callback that will be invoked on simulated interrupts. */
proto_status_t proto_init(proto_stack_t *stack, proto_type_t type,
                           proto_rx_callback_t rx_callback, void *user_ctx);

/* Sends a frame on the given stack. Returns PROTO_ERR_NOT_INITIALISED if
 * proto_init() hasn't been called. */
proto_status_t proto_send(proto_stack_t *stack, const uint8_t *data, size_t len);

/* Simulates an interrupt firing with an inbound frame -- in real firmware
 * this would be invoked directly from the radio's ISR. */
proto_status_t proto_simulate_interrupt(proto_stack_t *stack, const uint8_t *data, size_t len);

/* Tears down the stack, clearing state so re-init is required before reuse. */
void proto_shutdown(proto_stack_t *stack);

#endif /* PROTOCOL_STACK_H */
