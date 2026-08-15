#include "protocol_stack.h"
#include "aes_cipher.h"
#include <stdio.h>
#include <string.h>

/* Demo "cloud telemetry" callback: on frame receipt, AES-encrypts the
 * payload before it would be handed to the cloud-connected transport
 * layer -- mirrors the CV project's "secure cloud-connected data
 * pipelines" description. */
static void telemetry_rx_handler(const uint8_t *data, size_t len, void *user_ctx)
{
    aes_ctx_t *cipher = (aes_ctx_t *)user_ctx;
    uint8_t block[AES_BLOCK_SIZE] = {0};
    uint8_t encrypted[AES_BLOCK_SIZE];

    size_t copy_len = len < AES_BLOCK_SIZE ? len : AES_BLOCK_SIZE;
    memcpy(block, data, copy_len);

    aes_encrypt_block(cipher, block, encrypted);

    printf("  received %zu-byte frame, encrypted for uplink: ", len);
    for (int i = 0; i < AES_BLOCK_SIZE; i++) printf("%02x", encrypted[i]);
    printf("\n");
}

int main(void)
{
    uint8_t key[AES_KEY_SIZE] = "demo-key-16bytes";
    aes_ctx_t cipher;
    aes_init(&cipher, key);

    proto_stack_t wifi, zigbee, pan;
    proto_init(&wifi, PROTO_WIFI, telemetry_rx_handler, &cipher);
    proto_init(&zigbee, PROTO_ZIGBEE, telemetry_rx_handler, &cipher);
    proto_init(&pan, PROTO_PAN, telemetry_rx_handler, &cipher);

    printf("WiFi sensor frame:\n");
    proto_simulate_interrupt(&wifi, (const uint8_t *)"temp=21.4C", 10);

    printf("Zigbee sensor frame:\n");
    proto_simulate_interrupt(&zigbee, (const uint8_t *)"humidity=55%", 12);

    printf("PAN sensor frame:\n");
    proto_simulate_interrupt(&pan, (const uint8_t *)"door=closed", 11);

    printf("\nCounters -> wifi rx:%u zigbee rx:%u pan rx:%u\n",
           wifi.frames_received, zigbee.frames_received, pan.frames_received);

    proto_shutdown(&wifi);
    proto_shutdown(&zigbee);
    proto_shutdown(&pan);

    return 0;
}
