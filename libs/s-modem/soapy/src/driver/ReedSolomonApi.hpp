#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

// Schifra-free interface to ReedSolomon. Include this instead of
// ReedSolomon.hpp from any file that doesn't need schifra types. Upstream
// schifra defines non-inline functions in its headers, so it must be
// included from exactly one translation unit (ReedSolomon.cpp) or tests that
// link several sources fail with multiple definition errors.
class ReedSolomonCodec
{
public:
    virtual ~ReedSolomonCodec() {}

    bool print_key = true;

    virtual bool encode_message(const std::vector<uint32_t> &in_message,
                                std::vector<uint32_t> &out_message,
                                std::size_t code_length,
                                std::size_t fec_length,
                                bool puncture=false) = 0;

    virtual bool decode_message(std::vector<uint32_t> &encoded_vector,
                                std::vector<uint32_t> &decoded_vector,
                                const std::size_t code_length,
                                const std::size_t fec_length,
                                const bool puncture=false) = 0;

    static ReedSolomonCodec* create(const std::size_t code_length,
                                    const std::size_t fec_length);
    static bool settings_valid(const std::size_t code_length, const std::size_t fec_length);
};
