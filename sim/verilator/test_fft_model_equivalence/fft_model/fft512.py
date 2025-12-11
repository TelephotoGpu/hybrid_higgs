"""Fixed-point 512-point FFT model using Zn mixed-radix arithmetic.

The transform is a forward DIT FFT with one radix-2 stage followed by four
radix-4 stages. It uses the same Q14 twiddles, 36-bit saturated intermediate
arithmetic, and shift-15 round/saturate stage output as the recovered
1024-point model in ``zn_radix4.py``.
"""

import math

from .packing import decode_word
from .zn_radix4 import (
    BARREL_SHIFT,
    DATAPATH_BITS,
    DATA_BITS,
    bf4_dit_fixed,
    barrel_shifter,
    fixed_add_complex,
    fixed_multi_complex,
    fixed_sub_complex,
)

FFT_LENGTH = 512
STAGE_RADICES = (2, 4, 4, 4, 4)
TWIDDLE_FRACTION_BITS = 14


def mixed_radix_reorder(
    values: list[tuple[int, int]],
    radices: tuple[int, ...] = STAGE_RADICES,
) -> list[tuple[int, int]]:
    length = math.prod(radices)
    if len(values) != length:
        raise ValueError(f"mixed-radix reorder requires exactly {length} values")

    reordered = [values[0]] * length
    for destination in range(length):
        remaining = destination
        source = 0
        stride = length
        for radix in radices:
            digit = remaining % radix
            remaining //= radix
            stride //= radix
            source += digit * stride
        reordered[destination] = values[source]
    return reordered


def twiddle_factors() -> list[tuple[int, int]]:
    scale = 1 << TWIDDLE_FRACTION_BITS
    return [
        (
            round(math.cos(-2.0 * math.pi * index / FFT_LENGTH) * scale),
            round(math.sin(-2.0 * math.pi * index / FFT_LENGTH) * scale),
        )
        for index in range(FFT_LENGTH)
    ]


def bf2_dit_fixed(
    even: tuple[int, int],
    odd: tuple[int, int],
    twiddle: tuple[int, int],
) -> tuple[tuple[int, int], tuple[int, int]]:
    even_product = fixed_multi_complex(
        even, (1 << TWIDDLE_FRACTION_BITS, 0), DATAPATH_BITS
    )
    odd_product = fixed_multi_complex(odd, twiddle, DATAPATH_BITS)
    return (
        fixed_add_complex(even_product, odd_product, DATAPATH_BITS),
        fixed_sub_complex(even_product, odd_product, DATAPATH_BITS),
    )


def fft512_words(words: list[int]) -> list[tuple[int, int]]:
    if len(words) != FFT_LENGTH:
        raise ValueError("512-point FFT model requires exactly 512 words")

    data = mixed_radix_reorder([decode_word(word) for word in words])
    twiddles = twiddle_factors()

    for start in range(0, FFT_LENGTH, 2):
        outputs = bf2_dit_fixed(data[start], data[start + 1], twiddles[0])
        for location, (real, imag) in zip((start, start + 1), outputs):
            data[location] = (
                barrel_shifter(real, DATA_BITS, BARREL_SHIFT),
                barrel_shifter(imag, DATA_BITS, BARREL_SHIFT),
            )

    span = 8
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
