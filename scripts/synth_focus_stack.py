"""Synthesise a focus bracket from a single sharp source image.

Given an input image, generates N output images where the i-th image
has Gaussian blur sigma = abs(i - peak_index) * step_sigma.

The image at peak_index is the original (sigma = 0). The metrics in
af_select should pick this frame as the in-focus one; the curve of
sharpness vs frame index should peak there as well.

If no input image path is provided, a procedural test pattern is rendered
(text + edges + textured noise) so the script always works offline.

Usage:
    python synth_focus_stack.py [--input PATH] [--out DIR] [-n N] [--peak K] [--step S]
"""
from __future__ import annotations

import argparse
import math
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageFont


def make_test_pattern(size: tuple[int, int] = (800, 600)) -> Image.Image:
    """Procedural sharp test image: text, fine lines, edge stripes, noise."""
    W, H = size
    img = Image.new("RGB", (W, H), (245, 245, 245))
    d = ImageDraw.Draw(img)

    # Geometric edges on the left half
    for x in range(20, W // 2, 12):
        d.line([(x, 30), (x, H - 30)], fill=(0, 0, 0), width=1)

    # Concentric rings centre-right
    cx, cy = int(W * 0.7), int(H * 0.5)
    for r in range(20, 220, 10):
        d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=(40, 40, 40), width=1)

    # Diagonal hatching bottom strip
    for k in range(-H, W, 8):
        d.line([(k, H - 80), (k + H, 0)], fill=(70, 70, 70), width=1)

    # Text (high contrast against background)
    try:
        font = ImageFont.truetype("arial.ttf", 36)
    except OSError:
        font = ImageFont.load_default()
    d.text((30, 20), "AF TEST PATTERN", fill=(0, 0, 0), font=font)
    d.text((30, H - 60), "contrast-detection auto-focus",
           fill=(20, 20, 20), font=font)

    return img


def synthesise(
    src: Image.Image, n: int, peak: int, step_sigma: float
) -> list[tuple[float, Image.Image]]:
    """Return list of (sigma, image) for indices 0..n-1.

    sigma_i = |i - peak| * step_sigma. Frame at peak has sigma = 0.
    """
    if not 0 <= peak < n:
        raise ValueError(f"peak {peak} must be in [0, {n})")
    out: list[tuple[float, Image.Image]] = []
    for i in range(n):
        sigma = abs(i - peak) * step_sigma
        if sigma == 0:
            blurred = src.copy()
        else:
            blurred = src.filter(ImageFilter.GaussianBlur(radius=sigma))
        out.append((sigma, blurred))
    return out


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--input", type=Path, default=None,
                   help="Source sharp image. If omitted, a procedural test pattern is used.")
    p.add_argument("--out", type=Path, default=Path("images"),
                   help="Output directory (default: images)")
    p.add_argument("-n", "--frames", type=int, default=9,
                   help="Number of frames in the focus bracket (default: 9)")
    p.add_argument("--peak", type=int, default=None,
                   help="Index of the sharp frame (default: middle frame)")
    p.add_argument("--step", type=float, default=1.5,
                   help="Sigma step between adjacent frames (default: 1.5)")
    args = p.parse_args()

    if args.peak is None:
        args.peak = args.frames // 2

    if args.input is not None:
        if not args.input.exists():
            print(f"Input image not found: {args.input}")
            return 1
        src = Image.open(args.input).convert("RGB")
        # Cap the long edge to keep tests fast.
        max_edge = 1200
        if max(src.size) > max_edge:
            scale = max_edge / max(src.size)
            new_size = (int(src.width * scale), int(src.height * scale))
            src = src.resize(new_size, Image.LANCZOS)
    else:
        src = make_test_pattern()

    args.out.mkdir(parents=True, exist_ok=True)

    digits = max(2, int(math.log10(args.frames)) + 1)
    frames = synthesise(src, args.frames, args.peak, args.step)
    for i, (sigma, img) in enumerate(frames):
        name = f"focus_{i:0{digits}d}_sigma{sigma:04.1f}.jpg"
        path = args.out / name
        img.save(path, "JPEG", quality=92)
        marker = "  <-- sharp" if i == args.peak else ""
        print(f"  [{i}] sigma={sigma:5.2f}  -> {path.name}{marker}")

    print(f"\nWrote {args.frames} frames to {args.out}/  (peak at index {args.peak})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
