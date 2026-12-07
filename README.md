# Cryptography-Lab-5

Lab 5 Task A implements SHA-2, SHA-3, and SHAKE hashing with OpenSSL EVP. The `hashtool` CLI can hash a text argument or stream a binary file. It links to a shared library that also exposes a C interface.

## Build

The CMake build requires a C++17 compiler and OpenSSL development headers and libraries. Configure with `cmake -S . -B build` and build with `cmake --build build --config Release`. Set `OPENSSL_ROOT_DIR` at configure time when OpenSSL is installed outside the default search paths.

The VS Code tasks target MinGW x64 with OpenSSL 4.1 on Windows. Adjust the compiler and OpenSSL paths under `.vscode/` if your machine uses different locations. **Build Task A** places the executable and its runtime DLLs in `output/`.

## Examples

```text
hashtool SHA3-256 "Hello Putin"
hashtool SHAKE256 "Hello World" 64
hashtool SHA256 --file input.txt
hashtool --bench SHA256
```
