#include "aes_cipher.h"
#include "protocol_stack.h"
#include <stdio.h>
#include <string.h>

static int failures = 0;

#define CHECK(cond, msg) do { \
    if (!(cond)) { printf("FAIL: %s\n", msg); failures++; } \
    else { printf("PASS: %s\n", msg); } \
} while (0)

/* FIPS-197 Appendix B known-answer test vector for AES-128. */
static void test_aes_known_vector(void)
{
    uint8_t key[16] = {
        0x2b,0x7e,0x15,0x16,0x28,0xae,0xd2,0xa6,
        0xab,0xf7,0x15,0x88,0x09,0xcf,0x4f,0x3c
    };
    uint8_t plaintext[16] = {
        0x32,0x43,0xf6,0xa8,0x88,0x5a,0x30,0x8d,
        0x31,0x31,0x98,0xa2,0xe0,0x37,0x07,0x34
    };
    uint8_t expected_ct[16] = {
        0x39,0x25,0x84,0x1d,0x02,0xdc,0x09,0xfb,
        0xdc,0x11,0x85,0x97,0x19,0x6a,0x0b,0x32
    };

    aes_ctx_t ctx;
    uint8_t ciphertext[16], decrypted[16];

    aes_init(&ctx, key);
    aes_encrypt_block(&ctx, plaintext, ciphertext);
    CHECK(memcmp(ciphertext, expected_ct, 16) == 0, "aes_encrypt_block matches FIPS-197 vector");

    aes_decrypt_block(&ctx, ciphertext, decrypted);
    CHECK(memcmp(decrypted, plaintext, 16) == 0, "aes_decrypt_block round-trips to plaintext");
}

static void test_aes_roundtrip_random_block(void)
{
    uint8_t key[16] = "0123456789abcdef";
    uint8_t plaintext[16] = "Sensor:temp=42C!";
    uint8_t ciphertext[16], decrypted[16];

    aes_ctx_t ctx;
    aes_init(&ctx, key);
    aes_encrypt_block(&ctx, plaintext, ciphertext);
    aes_decrypt_block(&ctx, ciphertext, decrypted);

    CHECK(memcmp(plaintext, decrypted, 16) == 0, "AES round-trip on telemetry-style payload");
    CHECK(memcmp(plaintext, ciphertext, 16) != 0, "ciphertext differs from plaintext");
}

/* --- Protocol stack tests --- */

static int rx_hits = 0;
static uint8_t last_rx[32];
static size_t last_rx_len = 0;

static void on_rx(const uint8_t *data, size_t len, void *ctx)
{
    (void)ctx;
    rx_hits++;
    if (len <= sizeof(last_rx)) {
        memcpy(last_rx, data, len);
        last_rx_len = len;
    }
}

static void test_protocol_init_and_send(void)
{
    proto_stack_t stack;
    proto_status_t status = proto_init(&stack, PROTO_WIFI, on_rx, NULL);
    CHECK(status == PROTO_OK, "proto_init succeeds with valid args");

    uint8_t frame[] = {0xDE, 0xAD, 0xBE, 0xEF};
    status = proto_send(&stack, frame, sizeof(frame));
    CHECK(status == PROTO_OK, "proto_send succeeds after init");
    CHECK(stack.frames_sent == 1, "frames_sent counter increments");

    proto_shutdown(&stack);
}

static void test_protocol_send_before_init_fails(void)
{
    proto_stack_t stack;
    memset(&stack, 0, sizeof(stack));
    proto_status_t status = proto_send(&stack, (uint8_t *)"x", 1);
    CHECK(status == PROTO_ERR_NOT_INITIALISED, "proto_send fails before init");
}

static void test_protocol_interrupt_delivers_to_callback(void)
{
    proto_stack_t stack;
    rx_hits = 0;
    proto_init(&stack, PROTO_ZIGBEE, on_rx, NULL);

    uint8_t frame[] = {0x01, 0x02, 0x03};
    proto_status_t status = proto_simulate_interrupt(&stack, frame, sizeof(frame));

    CHECK(status == PROTO_OK, "proto_simulate_interrupt returns OK");
    CHECK(rx_hits == 1, "rx_callback invoked exactly once");
    CHECK(last_rx_len == 3 && memcmp(last_rx, frame, 3) == 0, "callback receives correct frame data");
    CHECK(stack.frames_received == 1, "frames_received counter increments");

    proto_shutdown(&stack);
}

static void test_protocol_interrupt_rejects_oversized_frame(void)
{
    proto_stack_t stack;
    proto_init(&stack, PROTO_PAN, on_rx, NULL);

    uint8_t big[300];
    memset(big, 0xAA, sizeof(big));
    proto_status_t status = proto_simulate_interrupt(&stack, big, sizeof(big));

    CHECK(status == PROTO_ERR_BUFFER_FULL, "oversized frame rejected with PROTO_ERR_BUFFER_FULL");
    CHECK(stack.rx_errors == 1, "rx_errors counter increments on oversized frame");

    proto_shutdown(&stack);
}

int main(void)
{
    test_aes_known_vector();
    test_aes_roundtrip_random_block();
    test_protocol_init_and_send();
    test_protocol_send_before_init_fails();
    test_protocol_interrupt_delivers_to_callback();
    test_protocol_interrupt_rejects_oversized_frame();

    printf("\n%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
