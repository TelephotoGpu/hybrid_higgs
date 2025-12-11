"""Bit-accurate fixed-point 512-point inverse FFT model.

The transform computes the unnormalized inverse DFT and applies the same
mixed-radix shift-15 stages as FFT512. Its overall gain is 1/32, equivalent
to thirty-two times a conventionally normalized 512-point IFFT.
"""

from .fft512 import FFT_LENGTH, fft512_words


def ifft512_words(words: list[int]) -> list[tuple[int, int]]:
    if len(words) != FFT_LENGTH:
        raise ValueError("512-point IFFT model requires exactly 512 words")

    reversed_words = [words[(-index) & (FFT_LENGTH - 1)]
                      for index in range(FFT_LENGTH)]
    return fft512_words(reversed_words)
