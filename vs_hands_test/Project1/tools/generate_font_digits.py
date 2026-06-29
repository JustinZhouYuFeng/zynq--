from pathlib import Path
import math
import random
import struct

from PIL import Image, ImageDraw, ImageFilter, ImageFont


ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "data" / "font_digits" / "font_digits.bin"
PREVIEW = ROOT / "data" / "font_digits" / "preview.png"


PREFERRED_NAMES = [
    "simhei", "simkai", "simsun", "msyh", "msyhbd", "msyhl",
    "STKAITI", "STXINGKA", "STXINWEI", "STHUPO", "STZHONGS",
    "FZ", "kai", "song", "hei", "yahei", "BRUSHSCI", "SEGOEPR",
    "comic", "Inkfree", "Gabriola", "Dengl", "Dengb",
    "script", "hand", "brush", "cursive", "calli", "marker",
    "xing", "cao", "li", "youyuan", "huawen", "hupo", "xinwei",
]


def collect_fonts():
    font_dir = Path("C:/Windows/Fonts")
    all_fonts = [p for p in font_dir.iterdir() if p.suffix.lower() in (".ttf", ".ttc", ".otf")]
    selected = []
    for p in all_fonts:
        low = p.name.lower()
        if any(key.lower() in low for key in PREFERRED_NAMES):
            selected.append(p)
    # Keep enough non-Chinese fonts too; many Windows Chinese fonts render Arabic digits well.
    selected.extend(all_fonts[:80])
    seen = set()
    out = []
    for p in selected:
        key = str(p).lower()
        if key not in seen:
            seen.add(key)
            out.append(p)
    return out


def tight_bbox(img):
    pix = img.load()
    xs, ys = [], []
    for y in range(img.height):
        for x in range(img.width):
            if pix[x, y] < 245:
                xs.append(x)
                ys.append(y)
    if not xs:
        return None
    return min(xs), min(ys), max(xs) + 1, max(ys) + 1


def normalize_to_28(img):
    bbox = tight_bbox(img)
    if bbox is None:
        return [0.0] * 784
    crop = img.crop(bbox)
    scale = 20.0 / max(crop.width, crop.height)
    nw = max(1, int(round(crop.width * scale)))
    nh = max(1, int(round(crop.height * scale)))
    crop = crop.resize((nw, nh), Image.Resampling.BILINEAR)
    canvas = Image.new("L", (28, 28), 255)
    canvas.paste(crop, ((28 - nw) // 2, (28 - nh) // 2))
    return [(255 - v) / 255.0 for v in canvas.getdata()]


def render_digit(font_path, label, rng):
    size = rng.randint(24, 62)
    try:
        font = ImageFont.truetype(str(font_path), size=size, index=0)
    except Exception:
        return None

    canvas = Image.new("L", (96, 96), 255)
    draw = ImageDraw.Draw(canvas)
    text = str(label)
    bbox = draw.textbbox((0, 0), text, font=font)
    tw, th = bbox[2] - bbox[0], bbox[3] - bbox[1]
    x = (96 - tw) // 2 - bbox[0] + rng.randint(-10, 10)
    y = (96 - th) // 2 - bbox[1] + rng.randint(-10, 10)
    draw.text((x, y), text, font=font, fill=rng.randint(0, 40))

    if rng.random() < 0.45:
        shear = rng.uniform(-0.28, 0.28)
        canvas = canvas.transform(
            canvas.size,
            Image.Transform.AFFINE,
            (1.0, shear, -shear * 48.0, 0.0, 1.0, 0.0),
            resample=Image.Resampling.BICUBIC,
            fillcolor=255,
        )

    angle = rng.uniform(-24.0, 24.0)
    canvas = canvas.rotate(angle, resample=Image.Resampling.BICUBIC, fillcolor=255)

    if rng.random() < 0.45:
        canvas = canvas.filter(ImageFilter.GaussianBlur(radius=rng.uniform(0.2, 1.0)))
    if rng.random() < 0.45:
        canvas = canvas.filter(ImageFilter.MinFilter(size=3))
    if rng.random() < 0.35:
        canvas = canvas.filter(ImageFilter.MaxFilter(size=3))

    return normalize_to_28(canvas)


def main():
    rng = random.Random(20260603)
    fonts = collect_fonts()
    OUT.parent.mkdir(parents=True, exist_ok=True)

    samples = []
    for font in fonts:
        for label in range(10):
            for _ in range(20):
                pixels = render_digit(font, label, rng)
                if pixels is not None and max(pixels) > 0.05:
                    samples.append((label, pixels))

    with OUT.open("wb") as f:
        f.write(b"FDIG")
        f.write(struct.pack("<I", len(samples)))
        for label, pixels in samples:
            f.write(struct.pack("<B", label))
            f.write(struct.pack("<784f", *pixels))

    cols = 20
    rows = min(20, math.ceil(len(samples) / cols))
    preview = Image.new("L", (cols * 28, rows * 28), 255)
    for i, (_, pixels) in enumerate(samples[: cols * rows]):
        tile = Image.new("L", (28, 28))
        tile.putdata([int(255 - max(0.0, min(1.0, v)) * 255) for v in pixels])
        preview.paste(tile, ((i % cols) * 28, (i // cols) * 28))
    preview.save(PREVIEW)

    print(f"fonts used: {len(fonts)}")
    print(f"samples written: {len(samples)}")
    print(f"output: {OUT}")
    print(f"preview: {PREVIEW}")


if __name__ == "__main__":
    main()
