/*
 * Page crypto capability: public Page facade over the Crypto primitives used
 * by page-container providers. Keeps provider packages at the Page + Types
 * dependency boundary while Page's exported target carries the Crypto link.
 */

#include "quirewise/page/crypto.h"

#include "quirewise/crypto/crypto.h"

void qwpage_crypto_secure_zero(void *memory, size_t size)
{
    qwcrypto_secure_zero(memory, size);
}

QwStatus qwpage_crypto_md5_digest(const void *data, size_t size,
                                  uint8_t digest[16])
{
    return qwcrypto_md5_digest(data, size, digest);
}

QwStatus qwpage_crypto_aes256_ecb_decrypt(const uint8_t key[32],
                                          uint8_t *data, size_t size)
{
    return qwcrypto_aes256_ecb_decrypt(key, data, size);
}

QwStatus qwpage_crypto_blowfish_ecb_decrypt(const uint8_t *key,
                                            size_t key_size,
                                            uint8_t *data, size_t size)
{
    return qwcrypto_blowfish_ecb_decrypt(key, key_size, data, size);
}
