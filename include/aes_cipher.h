#ifndef AES_CIPHER_H
#define AES_CIPHER_H

#include <stdint.h>
#include <stddef.h>

#define AES_BLOCK_SIZE 16
#define AES_KEY_SIZE   16 /* AES-128 */

/* Minimal textbook AES-128 (ECB, single block) implementation used to
 * demonstrate securing the cloud-connected telemetry pipeline end to end.
 *
 * NOTE: for production firmware this project would link against a vetted,
 * hardened library (e.g. mbedTLS / wolfSSL) rather than a bespoke cipher --
 * this implementation exists to show the integration points (key schedule,
 * block encrypt/decrypt, pipeline wiring) without pulling in an external
 * dependency for this exercise.
 */

typedef struct {
    uint8_t round_key[176]; /* 11 round keys x 16 bytes for AES-128 */
} aes_ctx_t;

void aes_init(aes_ctx_t *ctx, const uint8_t key[AES_KEY_SIZE]);
void aes_encrypt_block(const aes_ctx_t *ctx, const uint8_t in[AES_BLOCK_SIZE],
                        uint8_t out[AES_BLOCK_SIZE]);
void aes_decrypt_block(const aes_ctx_t *ctx, const uint8_t in[AES_BLOCK_SIZE],
                        uint8_t out[AES_BLOCK_SIZE]);

#endif /* AES_CIPHER_H */
