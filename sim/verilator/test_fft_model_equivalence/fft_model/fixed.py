import math

from .packing import decode_word, wrap16

TWIDDLE_BITS = 14
CMUL_SHIFT = 15


def arithmetic_shift(value: int, bits: int) -> int:
    return (value + (1 << (bits - 1))) >> bits


def round_shift_saturate16(value: int, bits: int) -> int:
    shifted = arithmetic_shift(value, bits)
    return min(32767, max(-32768, shifted))


def quantized_twiddle(index: int, length: int) -> tuple[int, int]:
    angle = -2.0 * math.pi * index / length
    return round(math.cos(angle) * (1 << TWIDDLE_BITS)), round(
        math.sin(angle) * (1 << TWIDDLE_BITS)
    )


def cmul_full(value: tuple[int, int],
              twiddle: tuple[int, int]) -> tuple[int, int]:
    real, imag = value
    twiddle_real, twiddle_imag = twiddle
    return (
        real * twiddle_real - imag * twiddle_imag,
        real * twiddle_imag + imag * twiddle_real,
    )


def reverse_base4(index: int, digits: int) -> int:
    result = 0
    for _ in range(digits):
        result = result * 4 + index % 4
        index //= 4
    return result


def fft1024_words(words: list[int]) -> list[tuple[int, int]]:
    if len(words) != 1024:
        raise ValueError("Higgs FFT model requires exactly 1024 words")
    unpacked = [decode_word(word) for word in words]
    data = [unpacked[reverse_base4(index, 5)] for index in range(1024)]
    span = 4
    while span <= 1024:
        quarter = span // 4
        twiddle_stride = 1024 // span
        for start in range(0, 1024, span):
            for offset in range(quarter):
                a = data[start + offset]
                b = data[start + offset + quarter]
                c = data[start + offset + 2 * quarter]
                d = data[start + offset + 3 * quarter]

                exponent = offset * twiddle_stride
                products = (
                    cmul_full(a, (1 << TWIDDLE_BITS, 0)),
                    cmul_full(b, quantized_twiddle(exponent, 1024)),
                    cmul_full(c, quantized_twiddle(2 * exponent, 1024)),
                    cmul_full(d, quantized_twiddle(3 * exponent, 1024)),
                )
                (ar, ai), (br, bi), (cr, ci), (dr, di) = products
                butterfly = (
                    (ar + br + cr + dr, ai + bi + ci + di),
                    (ar + bi - cr - di, ai - br - ci + dr),
                    (ar - br + cr - dr, ai - bi + ci - di),
                    (ar - bi - cr + di, ai + br - ci - dr),
                )
                locations = (
                    start + offset,
                    start + offset + quarter,
                    start + offset + 2 * quarter,
                    start + offset + 3 * quarter,
                )
                for location, (real, imag) in zip(locations, butterfly):
                    data[location] = (
                        round_shift_saturate16(real, CMUL_SHIFT),
                        round_shift_saturate16(imag, CMUL_SHIFT),
                    )
        span *= 4

    return [(wrap16(real), wrap16(imag)) for real, imag in data]
