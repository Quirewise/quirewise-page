#ifndef QUIREWISE_PAGE_CRYPTO_H
#define QUIREWISE_PAGE_CRYPTO_H

/*
 * Quirewise::Page - crypto primitives for page-container providers.
 *
 * Page already depends on Quirewise::Crypto for its CAJ/CEB containers.
 * Provider packages that decrypt page payloads (currently Quirewise::Pdg)
 * obtain the small primitive set they need through this Page contract instead
 * of including or linking Crypto directly, keeping the provider dependency
 * boundary at Page + Types. These entry points forward to the linked Crypto
 * implementation; Page's exported target carries the Crypto link dependency.
 *
 * Status conventions follow the shared taxonomy: QwStatus returns
 * QW_STATUS_OK (0) on success and a negative value on failure.
 * qwpage_crypto_secure_zero accepts NULL only when size is 0.
 */

#include <stddef.h>
#include <stdint.h>

#include "quirewise/types/api.h"
#include "quirewise/types/status.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Clear sensitive bytes through a volatile store. NULL is accepted only for
 * size 0. */
QW_API void qwpage_crypto_secure_zero(void *memory, size_t size);

/* MD5 one-shot digest. A NULL data pointer is accepted only for size 0. */
QW_API QwStatus qwpage_crypto_md5_digest(const void *data, size_t size,
                                         uint8_t digest[16]);

/* AES-256 ECB decrypt in place; size must be a multiple of 16 bytes. */
QW_API QwStatus qwpage_crypto_aes256_ecb_decrypt(const uint8_t key[32],
                                                 uint8_t *data, size_t size);

/* Blowfish ECB decrypt in place. Key size is 4..56 bytes; data is block
 * aligned to 8 bytes. */
QW_API QwStatus qwpage_crypto_blowfish_ecb_decrypt(const uint8_t *key,
                                                   size_t key_size,
                                                   uint8_t *data, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* QUIREWISE_PAGE_CRYPTO_H */
