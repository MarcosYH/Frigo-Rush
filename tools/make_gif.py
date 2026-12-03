"""Assemble les images enregistrées par `frigo-rush --record` en un GIF animé.

    python3 tools/make_gif.py build/gif docs/demo.gif --width 800 --fps 15

Nécessite Pillow (pip install pillow).
"""

import argparse
import glob
import os

from PIL import Image


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("frames_dir")
    parser.add_argument("output")
    parser.add_argument("--width", type=int, default=800)
    parser.add_argument("--fps", type=float, default=15.0)
    parser.add_argument("--colors", type=int, default=96)
    args = parser.parse_args()

    paths = sorted(glob.glob(os.path.join(args.frames_dir, "frame_*.png")))
    if not paths:
        raise SystemExit(f"aucune image dans {args.frames_dir}")

    frames = []
    for path in paths:
        img = Image.open(path).convert("RGB")
        height = round(img.height * args.width / img.width)
        frames.append(img.resize((args.width, height), Image.LANCZOS))

    # Une seule palette pour tout le GIF (calculée sur quelques images) :
    # les couleurs ne "bougent" pas d'une image à l'autre.
    sample = frames[:: max(1, len(frames) // 8)]
    strip = Image.new("RGB", (args.width, sum(f.height for f in sample)))
    y = 0
    for f in sample:
        strip.paste(f, (0, y))
        y += f.height
    palette = strip.quantize(colors=args.colors, method=Image.Quantize.MEDIANCUT)

    indexed = [f.quantize(palette=palette, dither=Image.Dither.NONE) for f in frames]
    indexed[0].save(
        args.output,
        save_all=True,
        append_images=indexed[1:],
        duration=round(1000 / args.fps),
        loop=0,
        optimize=True,
        disposal=1,
    )
    size = os.path.getsize(args.output) / 1024 / 1024
    print(f"{args.output} : {len(indexed)} images, {size:.1f} Mo")


if __name__ == "__main__":
    main()
