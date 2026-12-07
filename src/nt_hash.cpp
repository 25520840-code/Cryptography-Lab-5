// Lab 05, section 2.3. Digest implementation using OpenSSL EVP.
#define NT_HASH_BUILD
#include "nt_hash.hpp"
#include <openssl/evp.h>
#include <openssl/crypto.h>
#include <cstdio>

// Shared by both input paths after all bytes have been fed into the context.
// SHAKE uses *out_len as its requested size. A fixed-length digest writes its actual size there.
static int finish_digest(EVP_MD_CTX* ctx, const EVP_MD* md, unsigned char* out, size_t* out_len) {
    if (EVP_MD_get_flags(md) & EVP_MD_FLAG_XOF) {
        const size_t requested_len = *out_len;
        return requested_len > 0 && EVP_DigestFinalXOF(ctx, out, requested_len) == 1;
    }

    // The public API requires a 64-byte buffer for fixed-length digests.
    const int digest_size = EVP_MD_get_size(md);
    if (digest_size <= 0 || digest_size > 64)
        return 0;

    unsigned int actual_len = 0;
    if (EVP_DigestFinal_ex(ctx, out, &actual_len) != 1)
        return 0;

    *out_len = actual_len;
    return 1;
}

// Hashes a byte buffer with one update, then releases the context and fetched algorithm.
static int digest_memory_impl(
    const char* algorithm,
    const unsigned char* data,
    size_t data_len,
    unsigned char* out,
    size_t* out_len
) {
    if (!algorithm || !out || !out_len || (!data && data_len != 0))
        return 0;

    // Pass a valid pointer to EVP even when the caller supplies an empty buffer.
    static constexpr unsigned char empty_data = 0;
    if (!data)
        data = &empty_data;

    EVP_MD* md = EVP_MD_fetch(nullptr, algorithm, nullptr);
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    int ok = md && ctx
        && EVP_DigestInit_ex(ctx, md, nullptr)
        && EVP_DigestUpdate(ctx, data, data_len)
        && finish_digest(ctx, md, out, out_len);
    EVP_MD_CTX_free(ctx);
    EVP_MD_free(md);
    return ok;
}

// Streams a binary file through one context in chunks of up to 64 KiB.
// Finalization happens only after the file has been read without an error.
static int digest_file_impl(
    const char* algorithm,
    const char* filename,
    unsigned char* out,
    size_t* out_len
) {
    if (!algorithm || !filename || !out || !out_len)
        return 0;

    FILE* f = std::fopen(filename, "rb");
    if (!f) return 0;

    EVP_MD* md = EVP_MD_fetch(nullptr, algorithm, nullptr);
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    int ok = md && ctx && EVP_DigestInit_ex(ctx, md, nullptr);
    unsigned char buf[1 << 16];
    size_t n;
    while (ok && (n = std::fread(buf, 1, sizeof buf, f)) > 0)
        ok = EVP_DigestUpdate(ctx, buf, n);

    ok = ok && !std::ferror(f) && finish_digest(ctx, md, out, out_len);
    std::fclose(f);
    EVP_MD_CTX_free(ctx);
    EVP_MD_free(md);
    return ok;
}

// DLL entry point for CLI text and benchmark inputs. The caller owns the input and output buffers.
extern "C" int nt_digest(const char* algorithm, const unsigned char* data, size_t data_len,
                         unsigned char* out, size_t* out_len) {
    return digest_memory_impl(algorithm, data, data_len, out, out_len);
}

// DLL entry point for --file. The implementation owns the file handle.
extern "C" int nt_digest_file(const char* algorithm, const char* filename,
                              unsigned char* out, size_t* out_len) {
    return digest_file_impl(algorithm, filename, out, out_len);
}

// Supplies the linked OpenSSL library's version for the CLI's first output line.
extern "C" const char *nt_openssl_version(void) {
    return OpenSSL_version(OPENSSL_VERSION);
}
