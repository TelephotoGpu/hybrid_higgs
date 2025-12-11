"""Bit-accurate fixed-point 64-point radix-4 FFT model."""

import math

from .fixed import reverse_base4
from .packing import decode_word
from .zn_radix4 import (
    BARREL_SHIFT,
    DATAPATH_BITS,
    DATA_BITS,
    bf4_dit_fixed,
    barrel_shifter,
)

FFT_LENGTH = 64
TWIDDLE_FRACTION_BITS = 14


def twiddle_factors() -> list[tuple[int, int]]:
    scale = 1 << TWIDDLE_FRACTION_BITS
    return [
        (
            round(math.cos(-2.0 * math.pi * index / FFT_LENGTH) * scale),
            round(math.sin(-2.0 * math.pi * index / FFT_LENGTH) * scale),
        )
        for index in range(FFT_LENGTH)
    ]


def fft64_words(words: list[int]) -> list[tuple[int, int]]:
    if len(words) != FFT_LENGTH:
        raise ValueError("64-point FFT model requires exactly 64 words")

    unpacked = [decode_word(word) for word in words]
    data = [unpacked[reverse_base4(index, 3)] for index in range(FFT_LENGTH)]
    twiddles = twiddle_factors()

    span = 4
    while span <= FFT_LENGTH:
        quarter = span // 4
        twiddle_stride = FFT_LENGTH // span
        for start in range(0, FFT_LENGTH, span):
            for offset in range(quarter):
                locations = tuple(
                    start + offset + quarter * lane for lane in range(4)
                )
                factors = tuple(
                    twiddles[offset * lane * twiddle_stride] for lane in range(4)
                )
                outputs = bf4_dit_fixed(
                    *(data[location] for location in locations),
                    *factors,
                    DATAPATH_BITS,
                )
                for location, (real, imag) in zip(locations, outputs):
                    data[location] = (
                        barrel_shifter(real, DATA_BITS, BARREL_SHIFT),
                        barrel_shifter(imag, DATA_BITS, BARREL_SHIFT),
                    )
        span *= 4

    return data
