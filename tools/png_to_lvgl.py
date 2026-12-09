#!/usr/bin/env python3
"""Converte immagini PNG in immagini LVGL 9 (RGB565, o RGB565A8 se c'è trasparenza) dentro un file C.

Usa solo la libreria standard di Python, così gira anche durante la compilazione e nella CI.
Il firmware lo chiama da main/CMakeLists.txt: i file generati stanno nella cartella di build.

Uso:
    python tools/png_to_lvgl.py --out build/bit_assets assets/figma/info_1.png --trim assets/figma/info_2.png ...

I file che finiscono in "_a8" diventano maschere di trasparenza (LV_COLOR_FORMAT_A8): la luminosità
del PNG è l'opacità e il colore lo decide il programma con lo stile image_recolor.

Per ogni immagine nasce un `lv_image_dsc_t img_<nome>` e due costanti IMG_<NOME>_X / IMG_<NOME>_Y
con la posizione sullo schermo. --trim, prima di un file, taglia via il bordo nero di quell'immagine
e ricorda di quanto è stata spostata (utile per schermate 240x280 quasi tutte nere).
"""

import argparse
import re
import struct
import zlib
from pathlib import Path


def read_png(path: Path) -> tuple[int, int, list[tuple[int, int, int, int]]]:
    """Legge un PNG a 8 bit non interlacciato (RGB, RGBA, scala di grigi o a palette)."""
    data = path.read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise SystemExit(f"{path}: non è un PNG")
    pos, idat, palette, trns = 8, b"", None, None
    while pos < len(data):
        length, kind = struct.unpack(">I4s", data[pos:pos + 8])
        chunk = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if kind == b"IHDR":
            w, h, depth, ctype, _, _, interlace = struct.unpack(">IIBBBBB", chunk)
        elif kind == b"PLTE":
            palette = [tuple(chunk[i:i + 3]) for i in range(0, len(chunk), 3)]
        elif kind == b"tRNS":
            trns = chunk
        elif kind == b"IDAT":
            idat += chunk
    if depth != 8 or interlace:
        raise SystemExit(f"{path}: servono PNG a 8 bit non interlacciati")
    channels = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}[ctype]
    raw = zlib.decompress(idat)
    stride = w * channels
    rows, prev = [], bytearray(stride)
    for y in range(h):
        f = raw[y * (stride + 1)]
        line = bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for i in range(stride):
            a = line[i - channels] if i >= channels else 0
            b = prev[i]
            c = prev[i - channels] if i >= channels else 0
            if f == 1:
                line[i] = (line[i] + a) & 255
            elif f == 2:
                line[i] = (line[i] + b) & 255
            elif f == 3:
                line[i] = (line[i] + (a + b) // 2) & 255
            elif f == 4:
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                pred = a if pa <= pb and pa <= pc else b if pb <= pc else c
                line[i] = (line[i] + pred) & 255
        rows.append(bytes(line))
        prev = line
    px = []
    for line in rows:
        for x in range(w):
            v = line[x * channels:(x + 1) * channels]
            if ctype == 2:
                px.append((v[0], v[1], v[2], 255))
            elif ctype == 6:
                px.append(tuple(v))
            elif ctype == 0:
                px.append((v[0], v[0], v[0], 255))
            elif ctype == 4:
                px.append((v[0], v[0], v[0], v[1]))
            else:
                r, g, b = palette[v[0]]
                a = trns[v[0]] if trns and v[0] < len(trns) else 255
                px.append((r, g, b, a))
    return w, h, px


def trim_black(w, h, px):
    """Restituisce (x, y, w, h) del rettangolo che contiene tutti i pixel non neri."""
    xs = [i % w for i, p in enumerate(px) if p[3] and (p[0] or p[1] or p[2])]
    ys = [i // w for i, p in enumerate(px) if p[3] and (p[0] or p[1] or p[2])]
    if not xs:
        return 0, 0, 1, 1
    return min(xs), min(ys), max(xs) - min(xs) + 1, max(ys) - min(ys) + 1


def rgb565(r, g, b):
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out", type=Path, required=True, help="percorso senza estensione dei file .c/.h generati")
    # I file PNG, ciascuno eventualmente preceduto da --trim, restano fuori da argparse per mantenerne l'ordine
    args, items = ap.parse_known_args()

    images, trim = [], False
    for item in items:
        if item == "--trim":
            trim = True
            continue
        images.append((Path(item), trim))
        trim = False

    base = args.out.name
    c = [f"// Generato da tools/png_to_lvgl.py - non modificare a mano.", f'#include "{base}.h"', ""]
    h = ["// Generato da tools/png_to_lvgl.py - non modificare a mano.", "#pragma once", "", '#include "lvgl.h"', ""]
    for path, do_trim in images:
        name = re.sub(r"[^a-z0-9_]", "_", path.stem.lower())
        w, hh, px = read_png(path)
        ox = oy = 0
        if do_trim:
            ox, oy, tw, th = trim_black(w, hh, px)
            px = [px[(oy + y) * w + ox + x] for y in range(th) for x in range(tw)]
            w, hh = tw, th
        alpha = any(p[3] < 255 for p in px)
        words = [rgb565(*p[:3]) for p in px]
        c.append(f"// {path.name}: {w}x{hh}{' con trasparenza' if alpha else ''}")
        if name.endswith("_a8"):
            c.append(f"static const uint8_t {name}_px[] = {{")
            mask = [round((p[0] * 299 + p[1] * 587 + p[2] * 114) / 1000) * p[3] // 255 for p in px]
            for i in range(0, len(mask), 32):
                c.append("    " + ",".join(str(v) for v in mask[i:i + 32]) + ",")
            c.append("};")
            c += [
                f"const lv_image_dsc_t img_{name} = {{",
                f"    .header = {{ .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_A8, .w = {w}, .h = {hh}, .stride = {w} }},",
                f"    .data_size = sizeof({name}_px),",
                f"    .data = {name}_px,",
                "};",
                "",
            ]
            h += [f"extern const lv_image_dsc_t img_{name};", f"#define IMG_{name.upper()}_X {ox}",
                  f"#define IMG_{name.upper()}_Y {oy}", ""]
            continue
        if alpha:
            # RGB565A8: prima tutti i colori, poi un byte di trasparenza per pixel, contigui
            c.append(f"static const struct {{ uint16_t px[{len(words)}]; uint8_t a[{len(words)}]; }} {name}_data = {{")
            c.append("    .px = {")
            for i in range(0, len(words), 16):
                c.append("        " + ",".join(f"0x{v:04X}" for v in words[i:i + 16]) + ",")
            c.append("    },")
            c.append("    .a = {")
            al = [p[3] for p in px]
            for i in range(0, len(al), 32):
                c.append("        " + ",".join(str(v) for v in al[i:i + 32]) + ",")
            c.append("    },")
            c.append("};")
            data, size, cf = f"(const uint8_t *)&{name}_data", f"sizeof({name}_data)", "LV_COLOR_FORMAT_RGB565A8"
        else:
            c.append(f"static const uint16_t {name}_px[] __attribute__((aligned(4))) = {{")
            for i in range(0, len(words), 16):
                c.append("    " + ",".join(f"0x{v:04X}" for v in words[i:i + 16]) + ",")
            c.append("};")
            data, size, cf = f"(const uint8_t *){name}_px", f"sizeof({name}_px)", "LV_COLOR_FORMAT_RGB565"
        c += [
            f"const lv_image_dsc_t img_{name} = {{",
            f"    .header = {{ .magic = LV_IMAGE_HEADER_MAGIC, .cf = {cf}, .w = {w}, .h = {hh}, .stride = {w * 2} }},",
            f"    .data_size = {size},",
            f"    .data = {data},",
            "};",
            "",
        ]
        h += [f"extern const lv_image_dsc_t img_{name};",
              f"#define IMG_{name.upper()}_X {ox}",
              f"#define IMG_{name.upper()}_Y {oy}", ""]

    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.with_suffix(".c").write_text("\n".join(c) + "\n", encoding="utf-8")
    args.out.with_suffix(".h").write_text("\n".join(h) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
