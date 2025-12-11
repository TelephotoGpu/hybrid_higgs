import cmath
import math

from .packing import decode_word


def fft(samples: list[complex]) -> list[complex]:
    length = len(samples)
    if length == 0 or length & (length - 1):
        raise ValueError("FFT length must be a nonzero power of two")
    output = list(samples)
    j = 0
    for i in range(1, length):
        bit = length >> 1
        while j & bit:
            j ^= bit
            bit >>= 1
        j ^= bit
        if i < j:
            output[i], output[j] = output[j], output[i]

    size = 2
    while size <= length:
        root = cmath.exp(-2j * math.pi / size)
        half = size // 2
        for start in range(0, length, size):
            twiddle = 1 + 0j
            for offset in range(half):
                even = output[start + offset]
                odd = output[start + offset + half] * twiddle
                output[start + offset] = even + odd
                output[start + offset + half] = even - odd
                twiddle *= root
        size *= 2
    return output


def ideal_words(words: list[int]) -> list[tuple[int, int]]:
    values = [complex(*decode_word(word)) for word in words]
    transformed = fft(values)
    return [(round(value.real), round(value.imag)) for value in transformed]
