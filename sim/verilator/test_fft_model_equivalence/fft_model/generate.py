import argparse
import cmath
import json
import math
import random
from pathlib import Path

from .packing import encode_word

LENGTH = 1024


def make_vector(name: str, seed: int, fixture_path: Path | None = None) -> list[int]:
    samples = [(0, 0)] * LENGTH
    if name == "zeros":
        pass
    elif name == "impulse_real_0":
        samples[0] = (1024, 0)
    elif name == "impulse_imag_0":
        samples[0] = (0, 1024)
    elif name == "impulse_real_17":
        samples[17] = (1024, 0)
    elif name == "dc_positive":
        samples = [(32, 0)] * LENGTH
    elif name == "dc_negative":
        samples = [(-32, 0)] * LENGTH
    elif name == "alternating":
        samples = [(511 if i & 1 else -512, -257 if i & 1 else 256)
                   for i in range(LENGTH)]
    elif name == "random_low":
        rng = random.Random(seed)
        samples = [(rng.randint(-32, 32), rng.randint(-32, 32))
                   for _ in range(LENGTH)]
    elif name == "random_bounded":
        rng = random.Random(seed)
        samples = [(rng.randint(-2048, 2047), rng.randint(-2048, 2047))
                   for _ in range(LENGTH)]
    elif name in ("tone_pos_7", "tone_neg_7"):
        bin_index = 7 if name == "tone_pos_7" else -7
        samples = []
        for index in range(LENGTH):
            value = 256 * cmath.exp(2j * math.pi * bin_index * index / LENGTH)
            samples.append((round(value.real), round(value.imag)))
    elif name == "random_low_back_to_back":
        return make_vector("random_low", seed, fixture_path)
    elif name.startswith("legacy_"):
        if fixture_path is None:
            fixture_path = Path(__file__).resolve().parent.parent / "fixtures" / "legacy_vectors.json"
        fixtures = json.loads(fixture_path.read_text(encoding="ascii"))
        words = fixtures["vectors"].get(name)
        if words is None:
            raise ValueError(f"unknown legacy vector: {name}")
        return [int(word, 16) for word in words]
    else:
        raise ValueError(f"unknown vector: {name}")
    return [encode_word(real, imag) for real, imag in samples]


def write_header(path: Path, transforms: list[list[int]], name: str,
                 seed: int) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    arrays = []
    for words in transforms:
        values = ",\n    ".join(f"0x{word:08x}u" for word in words)
        arrays.append(f"  {{\n    {values}\n  }}")
    path.write_text(
        "#ifndef HIGGS_FFT_STIMULUS_H\n"
        "#define HIGGS_FFT_STIMULUS_H\n\n"
        "#define FFT_STIMULUS_LENGTH 1024\n"
        f"#define FFT_STIMULUS_TRANSFORMS {len(transforms)}\n"
        f"#define FFT_STIMULUS_SEED {seed}u\n"
        f"#define FFT_STIMULUS_NAME \"{name}\"\n\n"
        f"static const unsigned int fft_stimulus_words[{len(transforms)}][1024] = {{\n"
        + ",\n".join(arrays)
        + "\n};\n\n"
        "#endif\n",
        encoding="ascii",
    )


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--vector", default="impulse_real_0")
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--header", type=Path, required=True)
    args = parser.parse_args()

    if args.vector == "random_low_back_to_back":
        transforms = [
            make_vector("random_low", args.seed),
            make_vector("random_low", args.seed + 1),
        ]
    else:
        transforms = [make_vector(args.vector, args.seed)]
    payload = {
        "schema": "higgs-fft-stimulus-v1",
        "vector": args.vector,
        "seed": args.seed,
        "length": LENGTH,
        "fft_config": "config_word_cmul_rx4_0f",
        "packing": "real-low16-imag-high16",
        "ordering": "natural-input",
        "transforms": [
            {
                "index": index,
                "words": [f"0x{word:08x}" for word in words],
            }
            for index, words in enumerate(transforms)
        ],
    }
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(payload, indent=2) + "\n", encoding="ascii")
    write_header(args.header, transforms, args.vector, args.seed)


if __name__ == "__main__":
    main()
