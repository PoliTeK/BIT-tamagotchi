#!/usr/bin/env python3
"""Converte un video (mp4, gif, ...) in un header C con i frame in RGB565.

Richiede ffmpeg e ffprobe nel PATH.

Uso:
    python tools/mp4_to_frames.py assets/BIT_arancione.mp4
    python tools/mp4_to_frames.py assets/altro.mp4 --name altro --out main/altro_frames.h
    python tools/mp4_to_frames.py assets/BIT_arancione.mp4 --preview anteprima.png
"""

import argparse
import json
import subprocess
from fractions import Fraction
from pathlib import Path


def probe(path: Path) -> tuple[int, int, float]:
    out = subprocess.run(
        ["ffprobe", "-v", "error", "-select_streams", "v:0",
         "-show_entries", "stream=width,height,avg_frame_rate",
         "-of", "json", str(path)],
        check=True, capture_output=True, text=True,
    ).stdout
    stream = json.loads(out)["streams"][0]
    return stream["width"], stream["height"], float(Fraction(stream["avg_frame_rate"]))


def decode_rgb24(path: Path) -> bytes:
    return subprocess.run(
        ["ffmpeg", "-v", "error", "-i", str(path),
         "-f", "rawvideo", "-pix_fmt", "rgb24", "-"],
        check=True, capture_output=True,
    ).stdout


def rgb565_swapped(r: int, g: int, b: int) -> int:
    """RGB565 con i byte scambiati: l'ST7789 riceve prima il byte alto via SPI."""
    v = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
    return ((v & 0xFF) << 8) | (v >> 8)


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("video", type=Path)
    ap.add_argument("--name", default="bit", help="prefisso per macro e array (default: bit)")
    ap.add_argument("--out", type=Path, help="header di uscita (default: main/<name>_frames.h)")
    ap.add_argument("--preview", type=Path, help="salva anche un PNG con tutti i frame affiancati")
    args = ap.parse_args()

    root = Path(__file__).resolve().parent.parent
    out = args.out or root / "main" / f"{args.name}_frames.h"
    width, height, fps = probe(args.video)
    raw = decode_rgb24(args.video)

    frame_size = width * height * 3
    n_frames = len(raw) // frame_size
    if n_frames == 0:
        raise SystemExit("nessun frame decodificato")

    name, NAME = args.name.lower(), args.name.upper()
    lines = [
        f"// Generato da tools/mp4_to_frames.py a partire da {args.video.name} - non modificare a mano.",
        "#pragma once",
        "",
        "#include <stdint.h>",
        "",
        f"#define {NAME}_W {width}",
        f"#define {NAME}_H {height}",
        f"#define {NAME}_FRAMES {n_frames}",
        f"#define {NAME}_FPS {round(fps)}",
        "",
        "// Pixel RGB565 con byte scambiati, pronti per esp_lcd_panel_draw_bitmap().",
        f"static const uint16_t {name}_frames[{NAME}_FRAMES][{NAME}_W * {NAME}_H] = {{",
    ]
    for f in range(n_frames):
        px = raw[f * frame_size:(f + 1) * frame_size]
        values = [rgb565_swapped(px[i], px[i + 1], px[i + 2]) for i in range(0, frame_size, 3)]
        lines.append(f"    {{ // frame {f}")
        for row in range(0, len(values), 16):
            lines.append("        " + ", ".join(f"0x{v:04X}" for v in values[row:row + 16]) + ",")
        lines.append("    },")
    lines.append("};")

    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"{out}: {n_frames} frame {width}x{height} @ {fps:g} fps")

    if args.preview:
        subprocess.run(
            ["ffmpeg", "-v", "error", "-y", "-i", str(args.video),
             "-vf", f"scale={width * 4}:{height * 4}:flags=neighbor,tile={n_frames}x1",
             "-frames:v", "1", str(args.preview)],
            check=True,
        )
        print(f"anteprima: {args.preview}")


if __name__ == "__main__":
    main()
