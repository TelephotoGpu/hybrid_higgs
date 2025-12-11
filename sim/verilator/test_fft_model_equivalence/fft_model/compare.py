import argparse
import csv
import json
from dataclasses import dataclass
from pathlib import Path

from .fixed import fft1024_words
from .packing import decode_word
from .zn_radix4 import fft1024_words as zn_fft1024_words

MODELS = {
    "rtl": fft1024_words,
    "zn": zn_fft1024_words,
}


@dataclass(frozen=True)
class Captured:
    transform: int
    index: int
    input_word: int
    output_word: int
    vector: str
    seed: int


def load_stimulus(path: Path) -> tuple[dict, list[list[int]]]:
    payload = json.loads(path.read_text(encoding="ascii"))
    if payload.get("schema") != "higgs-fft-stimulus-v1":
        raise ValueError("unsupported stimulus schema")
    transforms = [
        [int(word, 16) for word in transform["words"]]
        for transform in payload["transforms"]
    ]
    if (payload.get("length") != 1024 or not transforms or
            any(len(words) != 1024 for words in transforms)):
        raise ValueError("each stimulus transform must contain exactly 1024 words")
    return payload, transforms


def load_capture(path: Path) -> list[Captured]:
    with path.open(newline="", encoding="ascii") as stream:
        rows = list(csv.DictReader(stream))
    if not rows or len(rows) % 1024 != 0:
        raise ValueError(
            f"capture contains {len(rows)} samples, expected a nonzero multiple of 1024"
        )
    captured = []
    for row_number, row in enumerate(rows):
        if row["schema"] != "higgs-fft-capture-v1":
            raise ValueError("unsupported capture schema")
        transform = int(row["transform"])
        index = int(row["index"])
        expected_transform = row_number // 1024
        expected_index = row_number % 1024
        if transform != expected_transform:
            raise ValueError(
                f"capture transform ordering error at row {row_number}: "
                f"transform={transform}"
            )
        if index != expected_index:
            raise ValueError(f"capture ordering error at row {row_number}: index={index}")
        if row["fft_config"] != "config_word_cmul_rx4_0f":
            raise ValueError("unexpected FFT configuration in capture")
        if row["ordering"] != "natural-output":
            raise ValueError("unexpected output ordering in capture")
        captured.append(Captured(transform, index, int(row["input_word"], 16),
                                 int(row["output_word"], 16), row["vector"],
                                 int(row["seed"])))
    return captured


def compare(
    stimulus_path: Path,
    capture_path: Path,
    tolerance: int,
    model: str = "rtl",
) -> None:
    if model not in MODELS:
        raise ValueError(f"unknown comparison model: {model}")
    metadata, transforms = load_stimulus(stimulus_path)
    capture = load_capture(capture_path)
    if len(capture) != 1024 * len(transforms):
        raise ValueError(
            f"capture has {len(capture) // 1024} transforms, "
            f"stimulus has {len(transforms)}"
        )
    if any(sample.vector != metadata["vector"] or sample.seed != metadata["seed"]
           for sample in capture):
        raise ValueError("stale capture metadata does not match stimulus")
    errors = []
    exact = 0
    tolerated = 0
    max_real = 0
    max_imag = 0
    for transform, words in enumerate(transforms):
        captured_transform = capture[transform * 1024:(transform + 1) * 1024]
        captured_input = [sample.input_word for sample in captured_transform]
        if captured_input != words:
            index = next(i for i, pair in enumerate(zip(words, captured_input))
                         if pair[0] != pair[1])
            raise AssertionError(
                f"captured input differs at transform {transform}, index {index}: "
                f"generated=0x{words[index]:08x} captured=0x{captured_input[index]:08x}"
            )

        expected = MODELS[model](words)
        actual = [decode_word(sample.output_word) for sample in captured_transform]
        for index, ((er, ei), (ar, ai)) in enumerate(zip(expected, actual)):
            real_error = abs(er - ar)
            imag_error = abs(ei - ai)
            max_real = max(max_real, real_error)
            max_imag = max(max_imag, imag_error)
            if real_error == 0 and imag_error == 0:
                exact += 2
            else:
                exact += int(real_error == 0) + int(imag_error == 0)
                tolerated += (
                    int(0 < real_error <= tolerance) +
                    int(0 < imag_error <= tolerance)
                )
            if real_error > tolerance or imag_error > tolerance:
                errors.append((
                    max(real_error, imag_error), transform, index, er, ei, ar, ai,
                    captured_transform[index].output_word,
                ))

    if errors:
        errors.sort(reverse=True)
        worst = errors[:8]
        details = "\n".join(
            f"  transform={transform} index={index} expected=({er},{ei}) actual=({ar},{ai}) "
            f"errors=({abs(er-ar)},{abs(ei-ai)}) packed=0x{word:08x}"
            for _, transform, index, er, ei, ar, ai, word in worst
        )
        first = min(errors, key=lambda item: (item[1], item[2]))
        raise AssertionError(
            f"{len(errors)} samples exceed tolerance={tolerance}; "
            f"first mismatch transform={first[1]} index={first[2]}\n"
            f"Worst mismatches:\n{details}"
        )

    print(
        f"PASS model={model} vector={metadata['vector']} seed={metadata['seed']} "
        f"transforms={len(transforms)} words={1024 * len(transforms)} "
        f"components={2048 * len(transforms)} exact={exact} tolerated={tolerated} "
        f"stage_cmul_shift=15 max_real_error={max_real} max_imag_error={max_imag} "
        f"tolerance={tolerance}"
    )


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--stimulus", type=Path, required=True)
    parser.add_argument("--capture", type=Path, required=True)
    parser.add_argument("--tolerance", type=int, default=3)
    parser.add_argument("--model", choices=sorted(MODELS), default="rtl")
    args = parser.parse_args()
    if not 0 <= args.tolerance <= 3:
        parser.error("tolerance must be between 0 and 3 LSB")
    compare(args.stimulus, args.capture, args.tolerance, args.model)


if __name__ == "__main__":
    main()
