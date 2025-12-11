import argparse
import csv
import json
import sys
from pathlib import Path

MODEL_ROOT = Path(__file__).resolve().parent.parent / "test_fft_model_equivalence"
sys.path.insert(0, str(MODEL_ROOT))

from fft_model.ifft1024 import ifft1024_words


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--stimulus", type=Path, required=True)
    parser.add_argument("--capture", type=Path, required=True)
    parser.add_argument("--tolerance", type=int, default=0)
    args = parser.parse_args()

    stimulus = json.loads(args.stimulus.read_text(encoding="ascii"))
    words = [int(word, 16) for word in stimulus["words"]]
    expected = ifft1024_words(words)
    with args.capture.open(newline="", encoding="ascii") as stream:
        captured = list(csv.DictReader(stream))
    if len(captured) != 1024:
        raise ValueError(f"capture contains {len(captured)} words, expected 1024")

    max_real_error = 0
    max_imag_error = 0
    for index, ((expected_real, expected_imag), row) in enumerate(
        zip(expected, captured)
    ):
        if int(row["index"]) != index:
            raise ValueError(f"capture index {row['index']} at position {index}")
        if int(row["input_word"], 16) != words[index]:
            raise ValueError(f"input mismatch at index {index}")
        real_error = abs(expected_real - int(row["output_real"]))
        imag_error = abs(expected_imag - int(row["output_imag"]))
        max_real_error = max(max_real_error, real_error)
        max_imag_error = max(max_imag_error, imag_error)
        if real_error > args.tolerance or imag_error > args.tolerance:
            raise AssertionError(
                f"IFFT1024 mismatch at index {index}: "
                f"expected=({expected_real},{expected_imag}) "
                f"actual=({row['output_real']},{row['output_imag']}) "
                f"error=({real_error},{imag_error})"
            )

    print(
        f"PASS IFFT1024 vector={stimulus['vector']} seed={stimulus['seed']} "
        f"words=1024 max_real_error={max_real_error} "
        f"max_imag_error={max_imag_error} tolerance={args.tolerance}"
    )


if __name__ == "__main__":
    main()
