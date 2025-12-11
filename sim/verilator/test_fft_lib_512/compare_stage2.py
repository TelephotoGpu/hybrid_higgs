import argparse
import csv
from pathlib import Path


def read_words(path: Path) -> list[int]:
    with path.open(newline="", encoding="ascii") as stream:
        rows = list(csv.DictReader(stream))
    if len(rows) != 512:
        raise ValueError(f"{path} contains {len(rows)} words, expected 512")
    return [int(row["output_word"], 16) for row in rows]


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--reference", type=Path, required=True)
    parser.add_argument("--capture", type=Path, required=True)
    args = parser.parse_args()

    reference = read_words(args.reference)
    captured = read_words(args.capture)
    for index, (expected, actual) in enumerate(zip(reference, captured)):
        if expected != actual:
            branch = "even" if index < 256 else "odd"
            branch_index = index if index < 256 else index - 256
            raise AssertionError(
                f"stage2 mismatch at {branch}[{branch_index}]: "
                f"expected=0x{expected:08x} actual=0x{actual:08x}"
            )
    print("PASS FFT512 stage2 boundary words=512 tolerance=0")


if __name__ == "__main__":
    main()
