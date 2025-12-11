import argparse
import json
import random
import sys
from pathlib import Path

MODEL_ROOT = Path(__file__).resolve().parent.parent / "test_fft_model_equivalence"
sys.path.insert(0, str(MODEL_ROOT))

from fft_model.packing import encode_word

LENGTH = 1024


def make_vector(name: str, seed: int) -> list[int]:
    samples = [(0, 0)] * LENGTH
    if name == "zeros":
        pass
    elif name == "impulse_real_0":
        samples[0] = (1024, 0)
    elif name == "impulse_real_17":
        samples[17] = (1024, 0)
    elif name == "dc":
        samples = [(32, -16)] * LENGTH
    elif name == "random_low":
        rng = random.Random(seed)
        samples = [
            (rng.randint(-32, 32), rng.randint(-32, 32))
            for _ in range(LENGTH)
        ]
    elif name == "random_bounded":
        rng = random.Random(seed)
        samples = [
            (rng.randint(-2048, 2047), rng.randint(-2048, 2047))
            for _ in range(LENGTH)
        ]
    elif name == "dc_full":
        samples = [(32767, -32768)] * LENGTH
    elif name == "random_full":
        rng = random.Random(seed)
        samples = [
            (rng.randint(-32768, 32767), rng.randint(-32768, 32767))
            for _ in range(LENGTH)
        ]
    else:
        raise ValueError(f"unknown 1024-point vector: {name}")
    return [encode_word(real, imag) for real, imag in samples]


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--vector", default="random_low")
    parser.add_argument("--seed", type=int, default=1024)
    args = parser.parse_args()

    words = make_vector(args.vector, args.seed)
    generated = Path(__file__).resolve().parent / "generated"
    generated.mkdir(exist_ok=True)
    payload = {
        "schema": "higgs-ifft1024-stimulus-v1",
        "vector": args.vector,
        "seed": args.seed,
        "length": LENGTH,
        "words": [f"0x{word:08x}" for word in words],
    }
    (generated / "stimulus.json").write_text(
        json.dumps(payload, indent=2) + "\n", encoding="ascii"
    )
    values = ",\n  ".join(f"0x{word:08x}u" for word in words)
    (generated / "stimulus.h").write_text(
        "#ifndef IFFT_1024_STIMULUS_H\n"
        "#define IFFT_1024_STIMULUS_H\n\n"
        "#define IFFT_1024_STIMULUS_LENGTH 1024\n"
        f"#define IFFT_1024_STIMULUS_SEED {args.seed}u\n"
        f"#define IFFT_1024_STIMULUS_NAME \"{args.vector}\"\n\n"
        "static const unsigned int ifft_1024_stimulus_words[1024] = {\n  "
        + values
        + "\n};\n\n#endif\n",
        encoding="ascii",
    )


if __name__ == "__main__":
    main()
