#!/usr/bin/env python3
"""Convert JPG, PNG, WebP, BMP, or animated GIF files to SmartClock .simg format."""
import argparse
import pathlib
import struct
from PIL import Image, ImageOps, ImageSequence

MAGIC = b"SIMG"
FLAG_INDEXED = 0x01
FLAG_RLE = 0x02


def packbits_encode(data: bytes) -> bytes:
    """PackBits RLE: 0..127 => literal (n+1) bytes; 128..255 => repeat (257-b) times."""
    out = bytearray()
    i = 0
    n = len(data)
    while i < n:
        # Check for a run of >= 3 identical bytes
        run = 1
        while i + run < n and run < 129 and data[i + run] == data[i]:
            run += 1
        if run >= 3:
            out.append(257 - run)
            out.append(data[i])
            i += run
            continue

        # Collect literals up to 128 bytes, stopping before a run of >= 3
        lit_start = i
        lit_len = 0
        while i < n and lit_len < 128:
            if i + 2 < n and data[i] == data[i + 1] == data[i + 2]:
                break
            i += 1
            lit_len += 1
        out.append(lit_len - 1)
        out.extend(data[lit_start:lit_start + lit_len])
    return bytes(out)


def rgb_to_rgb565_be(r: int, g: int, b: int) -> bytes:
    val = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
    return struct.pack(">H", val)


def fit_frame(img: Image.Image, size: int, fit: str) -> Image.Image:
    rgb = img.convert("RGB")
    if fit == "contain":
        contained = ImageOps.contain(rgb, (size, size), Image.Resampling.LANCZOS)
        canvas = Image.new("RGB", (size, size), (0, 0, 0))
        canvas.paste(contained, ((size - contained.width) // 2, (size - contained.height) // 2))
        return canvas
    return ImageOps.fit(rgb, (size, size), Image.Resampling.LANCZOS)


def encode_rgb565(img: Image.Image) -> bytes:
    out = bytearray()
    for r, g, b in img.getdata():
        val = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
        out.append(val >> 8)
        out.append(val & 0xFF)
    return bytes(out)


def encode_indexed(img: Image.Image, rle: bool) -> bytes:
    pal_img = img.quantize(colors=256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG)
    raw_pal = pal_img.getpalette() or []
    pal_bytes = bytearray(512)
    for idx in range(256):
        base = idx * 3
        if base + 2 < len(raw_pal):
            r, g, b = raw_pal[base], raw_pal[base + 1], raw_pal[base + 2]
            val = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
            pal_bytes[idx * 2] = val >> 8
            pal_bytes[idx * 2 + 1] = val & 0xFF
    pixels = bytes(pal_img.getdata())
    if rle:
        pixels = packbits_encode(pixels)
    return bytes(pal_bytes) + pixels


def convert_file(src: pathlib.Path, dst: pathlib.Path, size: int, fit: str, force_indexed: bool, max_frames: int) -> None:
    with Image.open(src) as im:
        raw_frames = []
        for idx, frame in enumerate(ImageSequence.Iterator(im)):
            if max_frames and idx >= max_frames:
                break
            delay = int(frame.info.get("duration", 100) or 100)
            raw_frames.append((fit_frame(frame, size, fit), max(20, min(delay, 65535))))

    is_anim = len(raw_frames) > 1
    indexed = force_indexed or is_anim
    rle = is_anim
    flags = (FLAG_INDEXED if indexed else 0) | (FLAG_RLE if rle else 0)

    out = bytearray(struct.pack("<4sHHHBB", MAGIC, size, size, len(raw_frames), flags, 0))
    for frame_img, delay_ms in raw_frames:
        out.extend(struct.pack("<H", delay_ms if is_anim else 0))
        if indexed:
            out.extend(encode_indexed(frame_img, rle))
        else:
            out.extend(encode_rgb565(frame_img))

    dst.parent.mkdir(parents=True, exist_ok=True)
    dst.write_bytes(out)
    kind = "GIF/anim" if is_anim else ("indexed" if indexed else "RGB565")
    print(f"{src.name} -> {dst.name}: {len(raw_frames)} frame(s), {kind}, {len(out) / 1024:.1f} KB")


def main() -> None:
    ap = argparse.ArgumentParser(description="Convert JPG/PNG/GIF to SmartClock .simg format")
    ap.add_argument("input", help="Input image/GIF file or directory")
    ap.add_argument("-o", "--out", help="Output .simg file or directory (default: same name with .simg)")
    ap.add_argument("--size", type=int, default=240, help="Target square size in pixels (default: 240)")
    ap.add_argument("--fit", choices=["cover", "contain"], default="cover", help="Crop/fit mode (default: cover)")
    ap.add_argument("--indexed", action="store_true", help="Use 8-bit palette for still images too (~58 KB)")
    ap.add_argument("--max-frames", type=int, default=60, help="Max frames for GIFs (default: 60, 0=unlimited)")
    args = ap.parse_args()

    src = pathlib.Path(args.input)
    exts = {".jpg", ".jpeg", ".png", ".bmp", ".webp", ".gif"}
    if src.is_dir():
        out_dir = pathlib.Path(args.out) if args.out else src
        for item in sorted(src.iterdir()):
            if item.suffix.lower() in exts:
                convert_file(item, out_dir / (item.stem + ".simg"), args.size, args.fit, args.indexed, args.max_frames)
    else:
        dst = pathlib.Path(args.out) if args.out else src.with_suffix(".simg")
        convert_file(src, dst, args.size, args.fit, args.indexed, args.max_frames)


if __name__ == "__main__":
    main()
