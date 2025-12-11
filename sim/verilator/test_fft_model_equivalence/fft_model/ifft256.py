"""Bit-accurate fixed-point 256-point inverse FFT model.

The transform computes the unnormalized inverse DFT and applies the same four
shift-15 radix-4 stages as FFT256. Its overall gain is 1/16, equivalent to
sixteen times a conventionally normalized 256-point IFFT.
"""

from .fft256 import FFT_LENGTH, fft256_words


def ifft256_words(words: list[int]) -> list[tuple[int, int]]:
    if len(words) != FFT_LENGTH:
        raise ValueError("256-point IFFT model requires exactly 256 words")

    reversed_words = [words[(-index) & (FFT_LENGTH - 1)]
                      for index in range(FFT_LENGTH)]
    return fft256_words(reversed_words)
