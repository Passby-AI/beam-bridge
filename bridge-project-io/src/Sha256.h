// Minimal SHA-256 (FIPS 180-4) for deterministic modelVersion / caseKey strings.
// Self-contained C++17 implementation; no OpenSSL or Qt dependency.
#ifndef BRIDGE_PROJECT_IO_SHA256_H
#define BRIDGE_PROJECT_IO_SHA256_H

#include <string>

namespace Bridge
{
    namespace Sha256
    {
        // Returns 64 lowercase hexadecimal characters.
        std::string hex(const std::string& input);
    }
}
#endif
