#include "nt_hash.hpp"
#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <exception>
#include <string_view>
#include <vector>

// Lists the text and file forms when main has no command or cannot parse its shape.
static void print_usage() {
    std::puts(
        "Usage:\n"
        "  hashtool <algorithm> <message> [output_bytes]\n"
        "  hashtool <algorithm> --file <filename> [output_bytes]\n"
        "\n"
        "Examples:\n"
        "  hashtool SHA256 \"Hello World\"\n"
        "  hashtool SHAKE256 \"Hello World\" 64\n"
        "  hashtool SHA256 --file input.txt");
}

// Formats the raw digest bytes returned by nt_hash as two lowercase hex digits each.
static void print_digest(const unsigned char* out, size_t out_len) {
    std::printf("Digest: ");
    for (size_t i = 0; i < out_len; ++i)
        std::printf("%02x", static_cast<unsigned int>(out[i]));
    std::putchar('\n');
}

// Validates the command, selects a digest API, and reports the result or failure.
int main(int argc, char** argv) try {
    if (argc == 1) {
        print_usage();
        return 0;
    }
    if (argc < 3) {
        print_usage();
        return 2;
    }

    const bool benchmark = std::string_view(argv[1]) == "--bench";
    const bool file_input = !benchmark && std::string_view(argv[2]) == "--file";
    const int required_argc = file_input ? 4 : 3;
    if (argc < required_argc || argc > required_argc + 1) {
        print_usage();
        return 2;
    }

    // SHAKE reads this requested length. Fixed-length hashes write their actual size back.
    size_t out_len = 32;
    if (argc == required_argc + 1) {
        const std::string_view value = argv[required_argc];
        const auto end = value.data() + value.size();
        const auto result = std::from_chars(value.data(), end, out_len);
        if (result.ec != std::errc{} || result.ptr != end || out_len == 0) {
            std::fputs("error: output_bytes must be a positive decimal integer\n", stderr);
            return 2;
        }
    }

    const char* algorithm = benchmark ? argv[2] : argv[1];
    std::vector<unsigned char> out(std::max(size_t{64}, out_len));
    if (benchmark) {
        // Time the memory-digest path after allocating and filling the test buffer.
        constexpr size_t buffer_mib = 64;
        const std::vector<unsigned char> data(buffer_mib << 20, 0xA5);
        const auto start = std::chrono::steady_clock::now();
        if (!nt_digest(algorithm, data.data(), data.size(), out.data(), &out_len)) {
            std::fputs("error: could not compute digest\n", stderr);
            return 1;
        }
        const std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - start;
        std::printf("%s %.1f MiB/s\n", algorithm, buffer_mib / elapsed.count());
        print_digest(out.data(), out_len);
        return 0;
    }

    // In file mode the argument is a path. The library opens it and streams its bytes.
    const char* input = argv[required_argc - 1];
    const int ok = file_input
        ? nt_digest_file(algorithm, input, out.data(), &out_len)
        : nt_digest(algorithm, reinterpret_cast<const unsigned char*>(input),
                    std::strlen(input), out.data(), &out_len);
    if (!ok) {
        std::fputs("error: could not compute digest\n", stderr);
        return 1;
    }

    std::printf("OpenSSL: %s\n", nt_openssl_version());
    std::printf("Algorithm: %s\n", algorithm);
    std::printf("Input type: %s\n", file_input ? "File" : "Memory");
    std::printf("Input: %s\n", input);
    std::printf("Digest length: %zu bytes\n", out_len);
    print_digest(out.data(), out_len);
    return 0;
} catch (const std::exception& error) {
    std::fprintf(stderr, "error: %s\n", error.what());
    return 1;
}
