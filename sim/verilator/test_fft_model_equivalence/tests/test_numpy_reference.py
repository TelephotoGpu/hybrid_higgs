"""Compare the bit-accurate fixed-point models against numpy.fft.

Each model is an unnormalized DFT/IDFT with a fixed power-of-two gain of 1/G
(the product of its per-stage shifts). The reference is therefore
    forward: np.fft.fft(x) / G
    inverse: np.fft.ifft(x) * N / G
Error is measured in output LSBs. Tolerances are a max-abs and an RMS bound
per component, applied across several amplitudes and random seeds.
"""

import os
import unittest

import numpy as np

from fft_model.fft64 import fft64_words
from fft_model.fft256 import fft256_words
from fft_model.fft512 import fft512_words
from fft_model.fixed import fft1024_words
from fft_model.ifft64 import ifft64_words
from fft_model.ifft256 import ifft256_words
from fft_model.ifft512 import ifft512_words
from fft_model.ifft1024 import ifft1024_words
from fft_model.oracle import fft as oracle_fft
from fft_model.packing import encode_word

# name, length, model, inverse?, gain divisor G
CASES = [
    ("fft64", 64, fft64_words, False, 8),
    ("fft256", 256, fft256_words, False, 16),
    ("fft512", 512, fft512_words, False, 32),
    ("fft1024", 1024, fft1024_words, False, 32),
    ("ifft64", 64, ifft64_words, True, 8),
    ("ifft256", 256, ifft256_words, True, 16),
    ("ifft512", 512, ifft512_words, True, 32),
    ("ifft1024", 1024, ifft1024_words, True, 32),
]

# NUMPY_CASES=fft64,ifft256 limits the run to those models (default: all).
_selected = [n for n in os.environ.get("NUMPY_CASES", "").split(",") if n]
if _selected:
    CASES = [case for case in CASES if case[0] in _selected]

# Peak input amplitudes (int16 counts). The top value keeps the output
# well below saturation for every case.
AMPLITUDES = (32, 1024, 8192)
SEEDS = (1, 2, 3)

# Worst single component, by length. Error is amplitude-independent (per-stage
# rounding noise) and grows with stage count; observed max is ~3/4.5/7.8/8.
MAX_ERR_LSB = {64: 4.0, 256: 6.0, 512: 10.0, 1024: 10.0}
RMS_ERR_LSB = 1.0  # RMS of all components


def reference(samples: np.ndarray, length: int, inverse: bool, gain: int):
    if inverse:
        return np.fft.ifft(samples) * length / gain
    return np.fft.fft(samples) / gain


def model_output(model, samples: np.ndarray) -> np.ndarray:
    words = [encode_word(int(s.real), int(s.imag)) for s in samples]
    return np.array([complex(r, i) for r, i in model(words)])


class NumpyReferenceTest(unittest.TestCase):
    def test_hand_oracle_matches_numpy(self):
        # Guards the oracle used by the older tests in test_model.py.
        rng = np.random.default_rng(0)
        for length in (64, 256, 512, 1024):
            x = rng.integers(-1000, 1000, length) + 1j * rng.integers(
                -1000, 1000, length)
            diff = np.abs(np.array(oracle_fft(list(x))) - np.fft.fft(x))
            self.assertLess(diff.max(), 1e-6)

    def test_models_match_numpy_fft(self):
        for name, length, model, inverse, gain in CASES:
            for amplitude in AMPLITUDES:
                for seed in SEEDS:
                    with self.subTest(name=name, amp=amplitude, seed=seed):
                        rng = np.random.default_rng(seed)
                        x = (rng.integers(-amplitude, amplitude + 1, length)
                             + 1j * rng.integers(
                                 -amplitude, amplitude + 1, length))
                        expected = reference(x, length, inverse, gain)
                        actual = model_output(model, x)
                        err = np.concatenate([
                            (actual - expected).real,
                            (actual - expected).imag,
                        ])
                        self.assertLessEqual(np.abs(err).max(), MAX_ERR_LSB[length])
                        self.assertLessEqual(
                            float(np.sqrt(np.mean(err ** 2))), RMS_ERR_LSB)

    def test_models_match_numpy_on_tone(self):
        # A single tone concentrates energy in one bin, which catches bin
        # ordering and twiddle sign errors that noise can hide.
        for name, length, model, inverse, gain in CASES:
            for bin_index in (1, 7, length // 2 - 1, length // 2, length - 3):
                with self.subTest(name=name, bin=bin_index):
                    n = np.arange(length)
                    x = np.round(
                        500 * np.exp(2j * np.pi * bin_index * n / length))
                    expected = reference(x, length, inverse, gain)
                    actual = model_output(model, x)
                    err = np.abs(actual - expected)
                    self.assertLessEqual(err.max(), MAX_ERR_LSB[length] * 1.5)
                    self.assertEqual(
                        int(np.argmax(np.abs(actual))),
                        int(np.argmax(np.abs(expected))))


if __name__ == "__main__":
    unittest.main()
