import csv
import json
import random
import tempfile
import unittest
from pathlib import Path

from fft_model.compare import compare, load_capture
from fft_model.fft256 import fft256_words, fft256_words_after_stages
from fft_model.fft512 import fft512_words, mixed_radix_reorder
from fft_model.fft64 import fft64_words
from fft_model.ifft64 import ifft64_words
from fft_model.ifft256 import ifft256_words
from fft_model.ifft512 import ifft512_words
from fft_model.ifft1024 import ifft1024_words
from fft_model.fixed import fft1024_words, reverse_base4, round_shift_saturate16
from fft_model.generate import make_vector
from fft_model.oracle import fft, ideal_words
from fft_model.packing import decode_word, encode_word, signed16
from fft_model.zn_radix4 import (
    barrel_shifter as zn_barrel_shifter,
    fft1024_words as zn_fft1024_words,
)


class PackingTest(unittest.TestCase):
    def test_signed_boundaries(self):
        self.assertEqual(signed16(0x7FFF), 32767)
        self.assertEqual(signed16(0x8000), -32768)
        self.assertEqual(signed16(0xFFFF), -1)

    def test_lane_order(self):
        word = encode_word(-123, 456)
        self.assertEqual(word, 0x01C8FF85)
        self.assertEqual(decode_word(word), (-123, 456))


class OracleTest(unittest.TestCase):
    def test_impulse(self):
        output = ideal_words(make_vector("impulse_real_0", 1))
        self.assertEqual(output, [(1024, 0)] * 1024)

    def test_dc(self):
        output = ideal_words(make_vector("dc_positive", 1))
        self.assertEqual(output[0], (32768, 0))
        self.assertTrue(all(value == (0, 0) for value in output[1:]))


class FixedModelTest(unittest.TestCase):
    def test_base4_reversal(self):
        self.assertEqual(reverse_base4(1, 5), 256)
        self.assertEqual(reverse_base4(1023, 5), 1023)

    def test_impulse_has_fft_gain_divided_by_32(self):
        output = fft1024_words(make_vector("impulse_real_0", 1))
        self.assertEqual(output, [(32, 0)] * 1024)

    def test_rounding_and_saturation(self):
        self.assertEqual(round_shift_saturate16((4 << 15) + (1 << 14), 15), 5)
        self.assertEqual(round_shift_saturate16((-5 << 15) + (1 << 14) - 1, 15), -5)
        self.assertEqual(round_shift_saturate16(40000 << 15, 15), 32767)
        self.assertEqual(round_shift_saturate16(-40000 << 15, 15), -32768)

    def test_zn_model_matches_maintained_model(self):
        for vector in ("zeros", "impulse_real_17", "random_low", "random_bounded"):
            words = make_vector(vector, 123)
            self.assertEqual(zn_fft1024_words(words), fft1024_words(words))

    def test_zn_barrel_rounding_and_saturation(self):
        self.assertEqual(zn_barrel_shifter((4 << 15) + (1 << 14), 16, 15), 5)
        self.assertEqual(zn_barrel_shifter((-5 << 15) + (1 << 14) - 1, 16, 15), -5)
        self.assertEqual(zn_barrel_shifter(40000 << 15, 16, 15), 32767)
        self.assertEqual(zn_barrel_shifter(-40000 << 15, 16, 15), -32768)


class Fixed512ModelTest(unittest.TestCase):
    @staticmethod
    def words(samples):
        return [encode_word(real, imag) for real, imag in samples]

    def test_mixed_radix_reordering(self):
        values = [(index, 0) for index in range(512)]
        reordered = mixed_radix_reorder(values)
        self.assertEqual(
            [value[0] for value in reordered[:8]],
            [0, 256, 64, 320, 128, 384, 192, 448],
        )
        self.assertEqual(sorted(reordered), values)

    def test_impulse_has_fft_gain_divided_by_32(self):
        samples = [(0, 0)] * 512
        samples[0] = (1024, 0)
        self.assertEqual(fft512_words(self.words(samples)), [(32, 0)] * 512)

    def test_dc_and_nonzero_impulse_ordering(self):
        dc = fft512_words(self.words([(32, -16)] * 512))
        self.assertEqual(dc[0], (512, -256))
        self.assertTrue(all(value == (0, 0) for value in dc[1:]))

        samples = [(0, 0)] * 512
        samples[17] = (1024, 0)
        expected = fft([complex(*sample) for sample in samples])
        actual = fft512_words(self.words(samples))
        self.assertTrue(
            all(
                abs(real - round(reference.real / 32)) <= 1
                and abs(imag - round(reference.imag / 32)) <= 1
                for (real, imag), reference in zip(actual, expected)
            )
        )

    def test_requires_exactly_512_words(self):
        with self.assertRaisesRegex(ValueError, "exactly 512 words"):
            fft512_words([0] * 511)

    def test_random_low_matches_scaled_ideal_fft(self):
        rng = random.Random(512)
        samples = [
            (rng.randint(-32, 32), rng.randint(-32, 32)) for _ in range(512)
        ]
        expected = fft([complex(*sample) for sample in samples])
        actual = fft512_words(self.words(samples))
        component_errors = [
            error
            for (real, imag), reference in zip(actual, expected)
            for error in (
                abs(real - round(reference.real / 32)),
                abs(imag - round(reference.imag / 32)),
            )
        ]
        self.assertLessEqual(max(component_errors), 8)


class Fixed256ModelTest(unittest.TestCase):
    @staticmethod
    def words(samples):
        return [encode_word(real, imag) for real, imag in samples]

    def test_impulse_has_fft_gain_divided_by_16(self):
        samples = [(0, 0)] * 256
        samples[0] = (1024, 0)
        self.assertEqual(fft256_words(self.words(samples)), [(64, 0)] * 256)

    def test_dc_and_nonzero_impulse_ordering(self):
        dc = fft256_words(self.words([(32, -16)] * 256))
        self.assertEqual(dc[0], (512, -256))
        self.assertTrue(all(value == (0, 0) for value in dc[1:]))

        samples = [(0, 0)] * 256
        samples[17] = (1024, 0)
        expected = fft([complex(*sample) for sample in samples])
        actual = fft256_words(self.words(samples))
        self.assertTrue(
            all(
                abs(real - round(reference.real / 16)) <= 1
                and abs(imag - round(reference.imag / 16)) <= 1
                for (real, imag), reference in zip(actual, expected)
            )
        )

    def test_requires_exactly_256_words(self):
        with self.assertRaisesRegex(ValueError, "exactly 256 words"):
            fft256_words([0] * 255)

    def test_stage_count_validation_and_complete_result(self):
        words = self.words([(index, -index) for index in range(256)])
        self.assertEqual(
            fft256_words_after_stages(words, 4),
            fft256_words(words),
        )
        for stage_count in (0, 5):
            with self.assertRaisesRegex(ValueError, "between 1 and 4"):
                fft256_words_after_stages(words, stage_count)

    def test_random_low_matches_scaled_ideal_fft(self):
        rng = random.Random(256)
        samples = [
            (rng.randint(-32, 32), rng.randint(-32, 32)) for _ in range(256)
        ]
        expected = fft([complex(*sample) for sample in samples])
        actual = fft256_words(self.words(samples))
        component_errors = [
            error
            for (real, imag), reference in zip(actual, expected)
            for error in (
                abs(real - round(reference.real / 16)),
                abs(imag - round(reference.imag / 16)),
            )
        ]
        self.assertLessEqual(max(component_errors), 8)


class Fixed64ModelTest(unittest.TestCase):
    @staticmethod
    def words(samples):
        return [encode_word(real, imag) for real, imag in samples]

    def test_impulse_has_fft_gain_divided_by_8(self):
        samples = [(0, 0)] * 64
        samples[0] = (1024, 0)
        self.assertEqual(fft64_words(self.words(samples)), [(128, 0)] * 64)

    def test_dc_and_nonzero_impulse_ordering(self):
        dc = fft64_words(self.words([(32, -16)] * 64))
        self.assertEqual(dc[0], (256, -128))
        self.assertTrue(all(value == (0, 0) for value in dc[1:]))

        samples = [(0, 0)] * 64
        samples[17] = (1024, 0)
        expected = fft([complex(*sample) for sample in samples])
        actual = fft64_words(self.words(samples))
        self.assertTrue(
            all(
                abs(real - round(reference.real / 8)) <= 1
                and abs(imag - round(reference.imag / 8)) <= 1
                for (real, imag), reference in zip(actual, expected)
            )
        )

    def test_requires_exactly_64_words(self):
        with self.assertRaisesRegex(ValueError, "exactly 64 words"):
            fft64_words([0] * 63)

    def test_random_low_matches_scaled_ideal_fft(self):
        rng = random.Random(64)
        samples = [
            (rng.randint(-32, 32), rng.randint(-32, 32)) for _ in range(64)
        ]
        expected = fft([complex(*sample) for sample in samples])
        actual = fft64_words(self.words(samples))
        component_errors = [
            error
            for (real, imag), reference in zip(actual, expected)
            for error in (
                abs(real - round(reference.real / 8)),
                abs(imag - round(reference.imag / 8)),
            )
        ]
        self.assertLessEqual(max(component_errors), 8)


class Fixed64InverseModelTest(unittest.TestCase):
    @staticmethod
    def words(samples):
        return [encode_word(real, imag) for real, imag in samples]

    @staticmethod
    def inverse_reference(samples):
        forward = fft([complex(*sample).conjugate() for sample in samples])
        return [value.conjugate() / 8 for value in forward]

    def test_impulse_has_inverse_gain_divided_by_8(self):
        samples = [(0, 0)] * 64
        samples[0] = (1024, 0)
        self.assertEqual(ifft64_words(self.words(samples)), [(128, 0)] * 64)

    def test_dc_and_nonzero_impulse_ordering(self):
        dc = ifft64_words(self.words([(32, -16)] * 64))
        self.assertEqual(dc[0], (256, -128))
        self.assertTrue(all(value == (0, 0) for value in dc[1:]))

        samples = [(0, 0)] * 64
        samples[17] = (1024, 0)
        expected = self.inverse_reference(samples)
        actual = ifft64_words(self.words(samples))
        self.assertTrue(
            all(
                abs(real - round(reference.real)) <= 1
                and abs(imag - round(reference.imag)) <= 1
                for (real, imag), reference in zip(actual, expected)
            )
        )

    def test_requires_exactly_64_words(self):
        with self.assertRaisesRegex(ValueError, "exactly 64 words"):
            ifft64_words([0] * 63)

    def test_random_low_matches_scaled_inverse_fft(self):
        rng = random.Random(640)
        samples = [
            (rng.randint(-32, 32), rng.randint(-32, 32)) for _ in range(64)
        ]
        expected = self.inverse_reference(samples)
        actual = ifft64_words(self.words(samples))
        component_errors = [
            error
            for (real, imag), reference in zip(actual, expected)
            for error in (
                abs(real - round(reference.real)),
                abs(imag - round(reference.imag)),
            )
        ]
        self.assertLessEqual(max(component_errors), 8)


class Fixed256InverseModelTest(unittest.TestCase):
    @staticmethod
    def words(samples):
        return [encode_word(real, imag) for real, imag in samples]

    @staticmethod
    def inverse_reference(samples):
        forward = fft([complex(*sample).conjugate() for sample in samples])
        return [value.conjugate() / 16 for value in forward]

    def test_impulse_has_inverse_gain_divided_by_16(self):
        samples = [(0, 0)] * 256
        samples[0] = (1024, 0)
        self.assertEqual(ifft256_words(self.words(samples)), [(64, 0)] * 256)

    def test_dc_and_nonzero_impulse_ordering(self):
        dc = ifft256_words(self.words([(32, -16)] * 256))
        self.assertEqual(dc[0], (512, -256))
        self.assertTrue(all(value == (0, 0) for value in dc[1:]))

        samples = [(0, 0)] * 256
        samples[17] = (1024, 0)
        expected = self.inverse_reference(samples)
        actual = ifft256_words(self.words(samples))
        self.assertTrue(
            all(
                abs(real - round(reference.real)) <= 1
                and abs(imag - round(reference.imag)) <= 1
                for (real, imag), reference in zip(actual, expected)
            )
        )

    def test_requires_exactly_256_words(self):
        with self.assertRaisesRegex(ValueError, "exactly 256 words"):
            ifft256_words([0] * 255)

    def test_random_low_matches_scaled_inverse_fft(self):
        rng = random.Random(2560)
        samples = [
            (rng.randint(-32, 32), rng.randint(-32, 32)) for _ in range(256)
        ]
        expected = self.inverse_reference(samples)
        actual = ifft256_words(self.words(samples))
        component_errors = [
            error
            for (real, imag), reference in zip(actual, expected)
            for error in (
                abs(real - round(reference.real)),
                abs(imag - round(reference.imag)),
            )
        ]
        self.assertLessEqual(max(component_errors), 8)


class Fixed512InverseModelTest(unittest.TestCase):
    @staticmethod
    def words(samples):
        return [encode_word(real, imag) for real, imag in samples]

    @staticmethod
    def inverse_reference(samples):
        forward = fft([complex(*sample).conjugate() for sample in samples])
        return [value.conjugate() / 32 for value in forward]

    def test_impulse_has_inverse_gain_divided_by_32(self):
        samples = [(0, 0)] * 512
        samples[0] = (1024, 0)
        self.assertEqual(ifft512_words(self.words(samples)), [(32, 0)] * 512)

    def test_dc_and_nonzero_impulse_ordering(self):
        dc = ifft512_words(self.words([(32, -16)] * 512))
        self.assertEqual(dc[0], (512, -256))
        self.assertTrue(all(value == (0, 0) for value in dc[1:]))

        samples = [(0, 0)] * 512
        samples[17] = (1024, 0)
        expected = self.inverse_reference(samples)
        actual = ifft512_words(self.words(samples))
        self.assertTrue(
            all(
                abs(real - round(reference.real)) <= 1
                and abs(imag - round(reference.imag)) <= 1
                for (real, imag), reference in zip(actual, expected)
            )
        )

    def test_requires_exactly_512_words(self):
        with self.assertRaisesRegex(ValueError, "exactly 512 words"):
            ifft512_words([0] * 511)

    def test_random_low_matches_scaled_inverse_fft(self):
        rng = random.Random(5120)
        samples = [
            (rng.randint(-32, 32), rng.randint(-32, 32)) for _ in range(512)
        ]
        expected = self.inverse_reference(samples)
        actual = ifft512_words(self.words(samples))
        component_errors = [
            error
            for (real, imag), reference in zip(actual, expected)
            for error in (
                abs(real - round(reference.real)),
                abs(imag - round(reference.imag)),
            )
        ]
        self.assertLessEqual(max(component_errors), 8)


class Fixed1024InverseModelTest(unittest.TestCase):
    @staticmethod
    def words(samples):
        return [encode_word(real, imag) for real, imag in samples]

    @staticmethod
    def inverse_reference(samples):
        forward = fft([complex(*sample).conjugate() for sample in samples])
        return [value.conjugate() / 32 for value in forward]

    def test_impulse_has_inverse_gain_divided_by_32(self):
        samples = [(0, 0)] * 1024
        samples[0] = (1024, 0)
        self.assertEqual(
            ifft1024_words(self.words(samples)), [(32, 0)] * 1024
        )

    def test_dc_and_nonzero_impulse_ordering(self):
        dc = ifft1024_words(self.words([(32, -16)] * 1024))
        self.assertEqual(dc[0], (1024, -512))
        self.assertTrue(all(value == (0, 0) for value in dc[1:]))

        samples = [(0, 0)] * 1024
        samples[17] = (1024, 0)
        expected = self.inverse_reference(samples)
        actual = ifft1024_words(self.words(samples))
        self.assertTrue(
            all(
                abs(real - round(reference.real)) <= 1
                and abs(imag - round(reference.imag)) <= 1
                for (real, imag), reference in zip(actual, expected)
            )
        )

    def test_requires_exactly_1024_words(self):
        with self.assertRaisesRegex(ValueError, "exactly 1024 words"):
            ifft1024_words([0] * 1023)

    def test_random_low_matches_scaled_inverse_fft(self):
        rng = random.Random(10240)
        samples = [
            (rng.randint(-32, 32), rng.randint(-32, 32)) for _ in range(1024)
        ]
        expected = self.inverse_reference(samples)
        actual = ifft1024_words(self.words(samples))
        component_errors = [
            error
            for (real, imag), reference in zip(actual, expected)
            for error in (
                abs(real - round(reference.real)),
                abs(imag - round(reference.imag)),
            )
        ]
        self.assertLessEqual(max(component_errors), 8)


class CaptureValidationTest(unittest.TestCase):
    @staticmethod
    def write_case(directory: str, output_delta: int = 0,
                   vector: str = "zeros", stale_vector: str | None = None,
                   bad_index: bool = False) -> tuple[Path, Path]:
        stimulus_path = Path(directory) / "stimulus.json"
        capture_path = Path(directory) / "capture.csv"
        words = make_vector(vector, 7)
        stimulus_path.write_text(json.dumps({
            "schema": "higgs-fft-stimulus-v1",
            "vector": vector,
            "seed": 7,
            "length": 1024,
            "transforms": [{
                "index": 0,
                "words": [f"0x{word:08x}" for word in words],
            }],
        }), encoding="ascii")
        expected = fft1024_words(words)
        with capture_path.open("w", newline="", encoding="ascii") as stream:
            writer = csv.writer(stream)
            writer.writerow([
                "schema", "vector", "seed", "fft_config", "ordering",
                "transform", "vector_length", "input_dma", "output_dma", "index",
                "input_word", "input_real", "input_imag", "output_word",
                "output_real", "output_imag",
            ])
            for index, (word, (real, imag)) in enumerate(zip(words, expected)):
                if index == 0:
                    real += output_delta
                output_word = encode_word(real, imag)
                writer.writerow([
                    "higgs-fft-capture-v1", stale_vector or vector, 7,
                    "config_word_cmul_rx4_0f", "natural-output", 0, 1024, 0, 1024,
                    1 if bad_index and index == 0 else index, f"0x{word:08x}",
                    *decode_word(word), f"0x{output_word:08x}", real, imag,
                ])
        return stimulus_path, capture_path

    def test_short_capture_fails(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "capture.csv"
            path.write_text(
                "schema,vector_length,input_dma,output_dma,index,input_word,input_real,"
                "input_imag,output_word,output_real,output_imag\n",
                encoding="ascii",
            )
            with self.assertRaisesRegex(ValueError, "multiple of 1024"):
                load_capture(path)

    def test_tolerance_boundary_passes_and_one_beyond_fails(self):
        with tempfile.TemporaryDirectory() as directory:
            stimulus, capture = self.write_case(directory, output_delta=3)
            compare(stimulus, capture, 3)
            stimulus, capture = self.write_case(directory, output_delta=4)
            with self.assertRaisesRegex(AssertionError, "exceed tolerance"):
                compare(stimulus, capture, 3)

    def test_stale_capture_fails(self):
        with tempfile.TemporaryDirectory() as directory:
            stimulus, capture = self.write_case(directory, stale_vector="old")
            with self.assertRaisesRegex(ValueError, "stale capture"):
                compare(stimulus, capture, 0)

    def test_changed_order_fails(self):
        with tempfile.TemporaryDirectory() as directory:
            _, capture = self.write_case(directory, bad_index=True)
            with self.assertRaisesRegex(ValueError, "ordering error"):
                load_capture(capture)


if __name__ == "__main__":
    unittest.main()
