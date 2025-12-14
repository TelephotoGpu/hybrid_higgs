#ifndef ATAN_CHECK_HPP
#define ATAN_CHECK_HPP

#include <cmath>
#include <cstdint>
#include <iostream>

inline bool check_atan(uint32_t input, uint32_t output, unsigned iterations) {
    const int real = static_cast<int>(input & 0xffff) - ((input & 0x8000) ? 65536 : 0);
    const int imag = static_cast<int>(input >> 16) - ((input & 0x80000000) ? 65536 : 0);
    const double radius = std::hypot(real, imag);
    const double pi = std::acos(-1.0);
    const double phase_scale = 65536.0 / (2.0 * pi);
    const double phase = std::atan2(imag, real) * phase_scale;
    const double phase_error = std::abs(std::remainder((output & 0xffff) - phase, 65536.0));

    double gain = 1.0;
    for (unsigned i = 0; i < iterations; i++) {
        gain *= std::sqrt(1.0 + std::ldexp(1.0, -2 * static_cast<int>(i)));
    }

    // The final counter-matching cycle holds x/y/z, so N retains N rotations.
    const double residual = std::atan(std::ldexp(1.0, 1 - static_cast<int>(iterations)));
    const double phase_tolerance = residual * phase_scale + 8.0 + 32768.0 / radius;
    const double magnitude = radius * gain / 4.0;
    const double magnitude_error = std::abs(static_cast<double>(output >> 16) - magnitude);
    const double magnitude_tolerance = magnitude * (1.0 - std::cos(residual)) + 4.0;
    if (phase_error > phase_tolerance || magnitude_error > magnitude_tolerance) {
        std::cerr << "ATAN input=0x" << std::hex << input << " output=0x" << output
                  << std::dec << " iterations=" << iterations
                  << " phase error=" << phase_error << " tolerance=" << phase_tolerance
                  << " magnitude error=" << magnitude_error
                  << " tolerance=" << magnitude_tolerance << '\n';
        return false;
    }
    return true;
}

#endif
