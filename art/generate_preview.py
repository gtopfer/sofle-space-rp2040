"""Generate the OLED sprite header and a two-screen animated GIF preview."""

from pathlib import Path
from struct import pack

OUTPUT = Path(__file__).resolve().parent
SLOW_FRAME_MS = 210
FAST_FRAME_MS = 80
FAST_WPM = 100
SIT_AFTER_MS = 7000
PANEL_WIDTH = 32
PANEL_HEIGHT = 128
STATUS_CLOCK_Y = 29
STATUS_DATE_Y = 48
STATUS_DIVIDER_Y = 64
STATUS_LAYER_Y = 79
STATUS_WPM_Y = 93
CAT_WIDTH = 28
CAT_HEIGHT = 16
TRAVEL_STEP = 4

FONT = {
    "0": ("111", "101", "101", "101", "111"),
    "1": ("010", "110", "010", "010", "111"),
    "2": ("111", "001", "111", "100", "111"),
    "3": ("111", "001", "111", "001", "111"),
    "4": ("101", "101", "111", "001", "001"),
    "5": ("111", "100", "111", "001", "111"),
    "6": ("111", "100", "111", "101", "111"),
    "7": ("111", "001", "010", "010", "010"),
    "8": ("111", "101", "111", "101", "111"),
    "9": ("111", "101", "111", "001", "111"),
    ":": ("0", "1", "0", "1", "0"),
    "/": ("001", "001", "010", "100", "100"),
    "-": ("000", "000", "111", "000", "000"),
    "A": ("010", "101", "111", "101", "101"),
    "C": ("111", "100", "100", "100", "111"),
    "M": ("101", "111", "111", "101", "101"),
    "P": ("110", "101", "110", "100", "100"),
    " ": ("0",) * 5,
}

CAT_BODY = (
    "..................##.....##.",
    "..................###...###.",
    "..................#########.",
    ".................###########",
    ".................######.####",
    ".........###################",
    ".......#####################",
    "......######################",
    "......#####################.",
    ".......##################...",
    "........###############.....",
)
PAWS = (
    ((8, 15), (11, 14), (17, 15), (22, 13)),
    ((8, 14), (12, 15), (18, 15), (21, 14)),
    ((9, 13), (13, 15), (18, 14), (20, 15)),
    ((9, 14), (12, 15), (17, 13), (20, 15)),
)
TAILS = (
    ((6, 8), (4, 7), (3, 5), (3, 3), (2, 2), (1, 2)),
    ((6, 8), (4, 7), (3, 6), (2, 4), (2, 2), (1, 1)),
    ((6, 8), (4, 8), (3, 7), (2, 5), (1, 4), (0, 4)),
    ((6, 8), (4, 8), (3, 6), (2, 5), (1, 5), (0, 4)),
)
SITTING_CAT = (
    "................",
    "....##....##....",
    "....###..###....",
    "....########....",
    "...##########...",
    "...##.####.##...",
    "...##########...",
    "....########....",
    ".....######.....",
    "....########....",
    "...##########...",
    "...##########.#.",
    "...##########.##",
    "....############",
    "....###..#####..",
    "................",
)


def cat_frame(phase):
    pixels = {(x, y) for y, row in enumerate(CAT_BODY)
              for x, pixel in enumerate(row) if pixel == "#"}
    for x, y in TAILS[phase]:
        pixels.update(((x, y), (x + 1, y), (x, y + 1)))
    for x, bottom in PAWS[phase]:
        for y in range(9, bottom + 1):
            pixels.update(((x, y), (x + 1, y)))
        pixels.add((x + 2, bottom))
    return pixels


def bitmap_rows(pixels, width):
    for page in range(CAT_HEIGHT // 8):
        values = (sum(1 << bit for bit in range(8)
                      if (x, page * 8 + bit) in pixels) for x in range(width))
        yield "{" + ", ".join(f"0x{value:02x}" for value in values) + "},"


def write_sprite(frames, sitting):
    lines = [
        "#pragma once", "", "#include <stdbool.h>", "#include <stdint.h>", "",
        f"#define SOFLE_CAT_WIDTH {CAT_WIDTH}",
        f"#define SOFLE_CAT_PAGES {CAT_HEIGHT // 8}",
        f"#define SOFLE_CAT_TRAVEL_STEP {TRAVEL_STEP}",
        f"#define SOFLE_CAT_SIT_AFTER_MS {SIT_AFTER_MS}",
        f"#define SOFLE_CAT_SITTING_WIDTH {len(SITTING_CAT[0])}",
        "",
        "static inline uint16_t sofle_cat_frame_ms(uint8_t wpm) {",
        f"    if (wpm >= {FAST_WPM}) {{",
        f"        return {FAST_FRAME_MS};",
        "    }",
        f"    return {SLOW_FRAME_MS} - (uint16_t)wpm * {SLOW_FRAME_MS - FAST_FRAME_MS} / {FAST_WPM};",
        "}",
        "",
        "static inline bool sofle_cat_is_sitting(uint32_t idle_ms) {",
        "    return idle_ms >= SOFLE_CAT_SIT_AFTER_MS;",
        "}",
        "",
        "static const uint8_t PROGMEM sofle_cat_frames[][SOFLE_CAT_PAGES][SOFLE_CAT_WIDTH] = {",
    ]
    for pixels in frames:
        lines.append("    {")
        lines.extend(f"        {row}" for row in bitmap_rows(pixels, CAT_WIDTH))
        lines.append("    },")
    lines.extend(("};", "", "static const uint8_t PROGMEM "
                  "sofle_cat_sitting[SOFLE_CAT_PAGES][SOFLE_CAT_SITTING_WIDTH] = {"))
    lines.extend(f"    {row}" for row in bitmap_rows(sitting, len(SITTING_CAT[0])))
    lines.extend(("};", ""))
    (OUTPUT / "sofle_cat_frames.h").write_text("\n".join(lines))


def label(pixels, caption, y, scale=1):
    width = sum(len(FONT[char][0]) * scale for char in caption) + len(caption) - 1
    x = (PANEL_WIDTH - width) // 2
    for char in caption:
        for dy, row in enumerate(FONT[char]):
            for dx, bit in enumerate(row):
                if bit == "1":
                    for oy in range(scale):
                        for ox in range(scale):
                            pixels.add((x + dx * scale + ox, y + dy * scale + oy))
        x += len(FONT[char][0]) * scale + 1


def gif_data(pixels):
    # Reset every two pixels to keep this two-color GIF at three bits per code.
    output = bytearray()
    bits = pending = 0
    for code in codes(pixels):
        pending |= code << bits
        bits += 3
        if bits >= 8:
            output.append(pending & 255)
            pending >>= 8
            bits -= 8
    if bits:
        output.append(pending)
    return b"".join(bytes([len(block)]) + block for block in
                    (output[i:i + 255] for i in range(0, len(output), 255))) + b"\x00"


def codes(pixels):
    for i, pixel in enumerate(pixels):
        if i % 2 == 0:
            yield 4
        yield pixel
    yield 5


def walking_frames(frames):
    bottom = PANEL_HEIGHT - CAT_WIDTH
    left = (PANEL_WIDTH - CAT_HEIGHT) // 2
    first_stride = 2
    for step, position in enumerate(range(0, bottom, TRAVEL_STEP)):
        yield {(left + CAT_HEIGHT - 1 - y, position + x)
               for x, y in frames[(step + first_stride) % len(frames)]}
    for step, position in enumerate(range(bottom, 0, -TRAVEL_STEP)):
        yield {(left + y, position + CAT_WIDTH - 1 - x)
               for x, y in frames[(step + first_stride) % len(frames)]}


def frame_ms(wpm):
    return SLOW_FRAME_MS - min(wpm, FAST_WPM) * (SLOW_FRAME_MS - FAST_FRAME_MS) // FAST_WPM


def demo_frames(frames, sitting):
    path = list(walking_frames(frames))
    step = 0
    for wpm in range(10, FAST_WPM + 1, 3):
        yield path[step], wpm, round(frame_ms(wpm) / 10) * 10
        step = (step + 1) % len(path)

    idle_ms = 0
    while idle_ms < SIT_AFTER_MS:
        wpm = max(0, FAST_WPM - idle_ms * FAST_WPM // 2500)
        delay = min(SIT_AFTER_MS - idle_ms, round(frame_ms(wpm) / 10) * 10)
        yield path[step], wpm, delay
        step = (step + 1) % len(path)
        idle_ms += delay

    last_frame = path[step - 1]
    center = (min(y for _, y in last_frame) + max(y for _, y in last_frame)) // 2
    top = min(PANEL_HEIGHT - CAT_HEIGHT, max(0, center - CAT_HEIGHT // 2))
    left = (PANEL_WIDTH - len(SITTING_CAT[0])) // 2
    yield {(left + x, top + y) for x, y in sitting}, 0, 1800
    for wpm in range(10, 40, 3):
        yield path[step], wpm, round(frame_ms(wpm) / 10) * 10
        step = (step + 1) % len(path)


def write_display_preview(timeline, filename):
    scale = 2
    gap = 8
    margin = 4
    panel_offset = PANEL_WIDTH + gap
    width = (PANEL_WIDTH * 2 + gap + margin * 2) * scale
    height = (PANEL_HEIGHT + margin * 2) * scale
    gif = bytearray(b"GIF89a" + pack("<HHBBB", width, height, 0x80, 0, 0))
    gif.extend(bytes.fromhex("10151a bcecff"))
    gif.extend(b"\x21\xff\x0bNETSCAPE2.0\x03\x01\x00\x00\x00")
    left = set()
    label(left, "14:32", STATUS_CLOCK_Y, scale=2)
    label(left, "26/12", STATUS_DATE_Y)
    label(left, "CAM 2", STATUS_LAYER_Y)
    left.update((x, STATUS_DIVIDER_Y) for x in range(3, PANEL_WIDTH - 3))
    left.update((x, y) for x in range(-1, 73) for y in (-1, PANEL_HEIGHT)
                if x <= 32 or x >= 39)
    left.update((x, y) for x in (-1, 32, 39, 72) for y in range(PANEL_HEIGHT))
    for frame, wpm, delay in timeline:
        right = {(x + panel_offset, y) for x, y in frame}
        pixels = left | right
        label(pixels, f"{wpm} PPM", STATUS_WPM_Y)
        gif.extend(b"\x21\xf9\x04\x04" + pack("<H", delay // 10) + b"\x00\x00")
        gif.extend(b"\x2c" + pack("<HHHHB", 0, 0, width, height, 0) + b"\x02")
        gif.extend(gif_data(int((x // scale - margin, y // scale - margin) in pixels)
                            for y in range(height) for x in range(width)))
    gif.append(0x3B)
    (OUTPUT / filename).write_bytes(gif)


if __name__ == "__main__":
    frames = [cat_frame(phase) for phase in range(len(PAWS))]
    sitting = {(x, y) for y, row in enumerate(SITTING_CAT)
               for x, pixel in enumerate(row) if pixel == "#"}
    write_sprite(frames, sitting)
    write_display_preview(demo_frames(frames, sitting), "previa-sofle.gif")
