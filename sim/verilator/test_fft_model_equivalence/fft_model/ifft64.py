"""Bit-accurate fixed-point 64-point inverse FFT model.

The Higgs IFFT convention computes the unnormalized inverse DFT and applies
the same three shift-15 radix-4 stages as FFT64. Its overall gain is 1/8,
equivalent to eight times a conventionally normalized 64-point IFFT.
"""

from .fft64 import FFT_LENGTH, fft64_words


def ifft64_words(words: list[int]) -> list[tuple[int, int]]:
    if len(words) != FFT_LENGTH:
        raise ValueError("64-point IFFT model requires exactly 64 words")

    reversed_words = [words[(-index) & (FFT_LENGTH - 1)]
                      for index in range(FFT_LENGTH)]
    return fft64_words(reversed_words)
