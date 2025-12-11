"""Zn fixed-point radix-4 FFT model in Python 3.
"""

import math

from .packing import decode_word

DATA_BITS = 16
DATAPATH_BITS = 36
TWIDDLE_FRACTION_BITS = 14
BARREL_SHIFT = 15
FFT_LENGTH = 1024


def saturate(value: int, bitnumber: int) -> int:
    minimum = -(1 << (bitnumber - 1))
    maximum = (1 << (bitnumber - 1)) - 1
    return min(maximum, max(minimum, value))


def fixed_multi(value1: int, value2: int, bitnumber: int) -> int:
    return saturate(value1 * value2, bitnumber)


def fixed_add(value1: int, value2: int, bitnumber: int) -> int:
    return saturate(value1 + value2, bitnumber)


def fixed_sub(value1: int, value2: int, bitnumber: int) -> int:
    return saturate(value1 - value2, bitnumber)


def fixed_multi_complex(
    value1: tuple[int, int],
    value2: tuple[int, int],
    bitnumber: int,
) -> tuple[int, int]:
    a, b = value1
    c, d = value2
    return (
        fixed_sub(
            fixed_multi(a, c, bitnumber),
            fixed_multi(b, d, bitnumber),
            bitnumber,
        ),
        fixed_add(
            fixed_multi(a, d, bitnumber),
            fixed_multi(b, c, bitnumber),
            bitnumber,
        ),
    )


def fixed_add_complex(
    value1: tuple[int, int],
    value2: tuple[int, int],
    bitnumber: int,
) -> tuple[int, int]:
    return (
        fixed_add(value1[0], value2[0], bitnumber),
        fixed_add(value1[1], value2[1], bitnumber),
    )


def fixed_sub_complex(
    value1: tuple[int, int],
    value2: tuple[int, int],
    bitnumber: int,
) -> tuple[int, int]:
    return (
        fixed_sub(value1[0], value2[0], bitnumber),
        fixed_sub(value1[1], value2[1], bitnumber),
    )


def multiply_by_j(value: tuple[int, int]) -> tuple[int, int]:
    return -value[1], value[0]


def bf4_dit_fixed(
    s1: tuple[int, int],
    s2: tuple[int, int],
    s3: tuple[int, int],
    s4: tuple[int, int],
    tf1: tuple[int, int],
    tf2: tuple[int, int],
    tf3: tuple[int, int],
    tf4: tuple[int, int],
    bitnumber: int,
) -> tuple[tuple[int, int], ...]:
    s1_temp = fixed_multi_complex(s1, tf1, bitnumber)
    s2_temp = fixed_multi_complex(s2, tf2, bitnumber)
    s3_temp = fixed_multi_complex(s3, tf3, bitnumber)
    s4_temp = fixed_multi_complex(s4, tf4, bitnumber)

    d1 = fixed_add_complex(
        fixed_add_complex(s1_temp, s2_temp, bitnumber),
        fixed_add_complex(s3_temp, s4_temp, bitnumber),
        bitnumber,
    )
    d2 = fixed_add_complex(
        fixed_sub_complex(s1_temp, multiply_by_j(s2_temp), bitnumber),
        fixed_sub_complex(multiply_by_j(s4_temp), s3_temp, bitnumber),
        bitnumber,
    )
    d3 = fixed_add_complex(
        fixed_sub_complex(s1_temp, s2_temp, bitnumber),
        fixed_sub_complex(s3_temp, s4_temp, bitnumber),
        bitnumber,
    )
    d4 = fixed_sub_complex(
        fixed_add_complex(s1_temp, multiply_by_j(s2_temp), bitnumber),
        fixed_add_complex(multiply_by_j(s4_temp), s3_temp, bitnumber),
        bitnumber,
    )
    return d1, d2, d3, d4


def barrel_shifter(
    before_shift: int,
    after_bitnumber: int,
    right_shift: int,
) -> int:
    # The Higgs RTL raises the retained integer when the highest discarded bit
    # is one. This is the integer form of the historical round-and-saturate
    # helper and avoids Python 2/3 round() differences at exact half values.
    rounded = (before_shift + (1 << (right_shift - 1))) >> right_shift
    return saturate(rounded, after_bitnumber)


def base4_reorder(values: list[tuple[int, int]]) -> list[tuple[int, int]]:
    digits = 5
    reordered = list(values)
    for index, value in enumerate(values):
        source = index
        destination = 0
        for _ in range(digits):
            destination = destination * 4 + source % 4
            source //= 4
        reordered[destination] = value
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


def fft1024_words(words: list[int]) -> list[tuple[int, int]]:
    if len(words) != FFT_LENGTH:
        raise ValueError("Zn radix-4 model requires exactly 1024 words")

    data = base4_reorder([decode_word(word) for word in words])
    twiddles = twiddle_factors()
    data_len_log4 = 5

    for forward_stage in range(data_len_log4):
        stage_index = data_len_log4 - forward_stage - 1
        segment_count = 4 ** stage_index
        segment_size = FFT_LENGTH // segment_count
        butterflies = segment_size // 4

        for segment_index in range(segment_count):
            start = segment_index * segment_size
            for butterfly_index in range(butterflies):
                locations = [
                    start + butterfly_index + butterflies * lane
                    for lane in range(4)
                ]
                factors = [
                    twiddles[butterfly_index * lane * segment_count]
                    for lane in range(4)
                ]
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

    return data
