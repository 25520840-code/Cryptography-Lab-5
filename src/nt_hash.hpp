/* NT2205 Lab 05: tiny hash library on top of OpenSSL EVP. */
#ifndef NT_HASH_HPP
#define NT_HASH_HPP

#include <stddef.h>

#if defined(_WIN32)
#ifdef NT_HASH_BUILD
#define NT_API __declspec(dllexport)
#else
#define NT_API __declspec(dllimport)
#endif
#else
#define NT_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* algorithm: "SHA224", "SHA256", "SHA384", "SHA512", "SHA512-256",
   "SHA3-224", "SHA3-256", "SHA3-384", "SHA3-512", "SHAKE128", "SHAKE256".
   For SHA-2/SHA-3, *out_len is set to the digest size (out must hold 64 bytes).
   For SHAKE, *out_len must be positive and out must hold that many bytes.
   data may be null for a zero-length input. Other pointers must be non-null.
   Return 1 on success, 0 on error. */
NT_API int nt_digest(const char* algorithm, const unsigned char* data, size_t data_len,
                     unsigned char* out, size_t* out_len);
NT_API int nt_digest_file(const char* algorithm, const char* filename,
                          unsigned char* out, size_t* out_len);
NT_API const char *nt_openssl_version(void);

#ifdef __cplusplus
}
#endif
#endif
