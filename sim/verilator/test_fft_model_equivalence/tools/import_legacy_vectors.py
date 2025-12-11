import argparse
import json
import re
from pathlib import Path

ARRAYS = {
    "legacy_first": "first_input_fft_data",
    "legacy_second": "second_input_fft_data",
    "legacy_third": "third_input_fft_data",
}


def extract_array(source: str, c_name: str) -> list[str]:
    match = re.search(
        rf"\b{re.escape(c_name)}\s*\[\s*1024\s*\]\s*=\s*\{{(.*?)\}}\s*;",
        source,
        re.DOTALL,
    )
    if not match:
        raise ValueError(f"array {c_name} was not found")
    words = [f"0x{int(value, 16):08x}"
             for value in re.findall(r"0x[0-9a-fA-F]+", match.group(1))]
    if len(words) != 1024:
        raise ValueError(f"array {c_name} contains {len(words)} words")
    return words


def main() -> None:
    parser = argparse.ArgumentParser(
        description="One-time provenance import; runtime tests consume the JSON fixture."
    )
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    source = args.source.read_text(encoding="ascii")
    payload = {
        "schema": "higgs-fft-legacy-vectors-v1",
        "source": "libs/riscv-baseband/c/inc/fft_1024_3914.h",
        "vectors": {name: extract_array(source, c_name)
                    for name, c_name in ARRAYS.items()},
    }
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(payload, indent=2) + "\n", encoding="ascii")


if __name__ == "__main__":
    main()
