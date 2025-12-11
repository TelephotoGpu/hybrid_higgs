def signed16(value: int) -> int:
    value &= 0xFFFF
    return value - 0x10000 if value & 0x8000 else value


def wrap16(value: int) -> int:
    return signed16(value)


def decode_word(word: int) -> tuple[int, int]:
    return signed16(word), signed16(word >> 16)


def encode_word(real: int, imag: int) -> int:
    if not -32768 <= real <= 32767 or not -32768 <= imag <= 32767:
        raise ValueError("complex components must fit signed 16-bit lanes")
    return (imag & 0xFFFF) << 16 | (real & 0xFFFF)
