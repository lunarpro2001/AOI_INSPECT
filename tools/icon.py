"""Compile the AOI viewfinder symbol into native multi-resolution DIB resources."""
import math
import struct
import sys
from pathlib import Path


def pixel(x, y):
    a, b = sorted((abs(x), abs(y)))
    if math.hypot(max(a - 11, 0), max(b - 11, 0)) > 4.4:
        return (0, 0, 0, 0)
    if b >= 14.5:
        return (7, 24, 75, 255)
    if (9.5 <= b <= 11.6 and a > 5) or (a < .95 and 5.4 < b < 9.3):
        return (255, 255, 255, 255)
    radius = math.hypot(a, b)
    if 4.7 < radius <= 6.6:
        return (109, 229, 255, 255)
    if radius <= 3.25:
        return (255, 211, 48, 255)
    if radius <= 5:
        return (0, 13, 65, 255)
    return (13, round(66 + 1.5 * y), round(180 + 3.4 * y), 255)


def dib(size):
    stride = (size + 31) // 32 * 4
    mask = bytearray(stride * size)
    pixels = bytearray()
    for y in range(size):
        for x in range(size):
            samples = [pixel((x + (i + .5) / 4) * 32 / size - 16,
                             (y + (j + .5) / 4) * 32 / size - 16)
                       for i in range(4) for j in range(4)]
            valid = [c for c in samples if c[3]]
            if not valid:
                mask[y * stride + x // 8] |= 128 >> (x % 8)
            pixels.extend(round(sum(c[k] for c in valid) / max(1, len(valid))) for k in (2, 1, 0))
            pixels.append(round(len(valid) * 255 / 16))
    header = struct.pack("<IiiHH6I", 40, size, size * 2, 1, 32, 0, len(pixels), 0, 0, 0, 0)
    return header + pixels + mask


sizes = (16, 20, 24, 32, 48, 64, 128)
directory = bytearray(struct.pack("<HHH", 0, 1, len(sizes)))
images = bytearray()
for size in sizes:
    image = dib(size)
    offset = 6 + len(sizes) * 16 + len(images)
    directory.extend(struct.pack("<4B2H2I", size, size, 0, 0, 1, 32, len(image), offset))
    images.extend(image)
Path(sys.argv[1]).write_bytes(directory + images)

