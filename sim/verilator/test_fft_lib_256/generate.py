import argparse
import json
import random
import sys
from pathlib import Path

MODEL_ROOT = Path(__file__).resolve().parent.parent / "test_fft_model_equivalence"
sys.path.insert(0, str(MODEL_ROOT))

from fft_model.packing import encode_word

LENGTH = 256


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
        raise ValueError(f"unknown 256-point vector: {name}")
    return [encode_word(real, imag) for real, imag in samples]


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--vector", default="random_low")
    parser.add_argument("--seed", type=int, default=256)
    parser.add_argument("--stages", type=int, choices=range(1, 5), default=4)
    args = parser.parse_args()

    words = make_vector(args.vector, args.seed)
    generated = Path(__file__).resolve().parent / "generated"
    generated.mkdir(exist_ok=True)
    payload = {
        "schema": "higgs-fft256-stimulus-v1",
        "vector": args.vector,
        "seed": args.seed,
        "stages": args.stages,
        "length": LENGTH,
        "words": [f"0x{word:08x}" for word in words],
    }
    (generated / "stimulus.json").write_text(
        json.dumps(payload, indent=2) + "\n", encoding="ascii"
    )
    values = ",\n  ".join(f"0x{word:08x}u" for word in words)
    (generated / "stimulus.h").write_text(
        "#ifndef FFT_256_STIMULUS_H\n"
        "#define FFT_256_STIMULUS_H\n\n"
        "#define FFT_256_STIMULUS_LENGTH 256\n"
        f"#define FFT_256_STIMULUS_SEED {args.seed}u\n"
        f"#define FFT_256_STIMULUS_NAME \"{args.vector}\"\n\n"
        f"#define FFT_256_STAGE_COUNT {args.stages}u\n\n"
        "static const unsigned int fft_256_stimulus_words[256] = {\n  "
        + values
        + "\n};\n\n#endif\n",
        encoding="ascii",
    )


if __name__ == "__main__":
    main()
