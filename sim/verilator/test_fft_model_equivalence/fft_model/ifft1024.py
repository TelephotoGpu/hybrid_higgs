"""Bit-accurate fixed-point 1024-point inverse FFT model.

The transform computes the unnormalized inverse DFT and applies the same five
shift-15 radix-4 stages as FFT1024. Its overall gain is 1/32, equivalent to
thirty-two times a conventionally normalized 1024-point IFFT.
"""

from .fixed import fft1024_words

FFT_LENGTH = 1024


def ifft1024_words(words: list[int]) -> list[tuple[int, int]]:
    if len(words) != FFT_LENGTH:
        raise ValueError("1024-point IFFT model requires exactly 1024 words")

    reversed_words = [words[(-index) & (FFT_LENGTH - 1)]
                      for index in range(FFT_LENGTH)]
    return fft1024_words(reversed_words)
