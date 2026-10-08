#!/usr/bin/env python3
"""Genera i template per il designer in assets/templates/.

Richiede Pillow (pip install pillow).

Uso:
    python tools/genera_template.py
"""

from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "assets" / "templates"

# Schermo in pixel logici (il firmware ingrandisce tutto 2x: 240x280 reali)
SCREEN_W, SCREEN_H = 120, 140
CORNER_R = 20       # raggio degli angoli in pixel logici: provvisorio, si conferma con la demo F0
SAFE = 10           # margine dell'area sicura in pixel logici

BIT = 64            # tela del Bit

# Rampa segnaposto del corpo: il firmware sostituisce questi quattro colori con quelli scelti dall'utente.
RAMP = {"chiaro": (0xFF, 0x80, 0xFF), "base": (0xFF, 0x00, 0xFF), "ombra": (0xA0, 0x00, 0xA0), "contorno": (0x50, 0x00, 0x50)}

# Colori dei punti di aggancio (solo nei file __ancore.png)
ANCHORS = {"occhi": (0, 255, 0), "bocca": (0, 255, 255), "testa": (255, 0, 0), "corpo": (0, 0, 255)}

# Palette di partenza (Sweetie 16 di GrafxKid) più l'arancione del Bit. Uguale a main/demo_ui.c.
PALETTE = [
    0x1A1C2C, 0x5D275D, 0xB13E53, 0xEF7D57, 0xFFCD75, 0xA7F070, 0x38B764, 0x257179,
    0x29366F, 0x3B5DC9, 0x41A6F6, 0x73EFF7, 0xF4F4F4, 0x94B0C2, 0x566C86, 0x333C57,
    0xFF6700,
]

# Colori selezionabili di esempio: chiaro, base, ombra, contorno
EXAMPLE_COLORS = [
    (0xFF9A4D, 0xFF6700, 0xC94F00, 0x6E2A00),
    (0xFF7B7B, 0xE5383B, 0xA4161A, 0x4F0A0C),
    (0xFFB3D9, 0xFF66B3, 0xC2457F, 0x5E1F3D),
    (0xB79CFF, 0x7B4DFF, 0x5229C2, 0x26135C),
    (0x7FB0FF, 0x2F6BFF, 0x1D45B3, 0x0E2155),
    (0x7FF0E8, 0x18C8C0, 0x0E8C86, 0x064340),
    (0xA6E878, 0x4CB944, 0x2E7D32, 0x143A16),
    (0xFFEB8A, 0xFFC914, 0xC99700, 0x5E4700),
]

# Sagoma del Bit attuale (da assets/BIT_image.png): riga, x iniziale, x finale
BODY = [(13, 17, 20), (14, 16, 21), (15, 16, 21), (16, 16, 22), (17, 16, 23), (18, 16, 27), (19, 16, 36),
        (20, 16, 39), (21, 16, 41), (22, 16, 42), (23, 16, 43), (24, 16, 44), (25, 16, 45), (26, 16, 45),
        (27, 16, 46), (28, 16, 46), (29, 16, 46)] + [(y, 16, 47) for y in range(30, 40)] + [
        (40, 17, 46), (41, 17, 46), (42, 17, 46), (43, 18, 45), (44, 18, 45), (45, 19, 44), (46, 20, 43),
        (47, 21, 42), (48, 22, 41), (49, 24, 39), (50, 27, 36)]
BODY_ANCHORS = {"occhi": (35, 31), "bocca": (35, 40), "testa": (32, 18), "corpo": (44, 40)}

EXPRESSIONS = ["neutra", "felice", "disturbata", "confusa", "stanca", "malata", "chiusa", "morta"]


def rgb(v: int) -> tuple[int, int, int]:
    return (v >> 16) & 255, (v >> 8) & 255, v & 255


def write_gpl() -> None:
    lines = ["GIMP Palette", "Name: BIT", "Columns: 8", "#"]
    for v in PALETTE:
        r, g, b = rgb(v)
        lines.append(f"{r:3d} {g:3d} {b:3d}\t#{v:06X}")
    for name, (r, g, b) in RAMP.items():
        lines.append(f"{r:3d} {g:3d} {b:3d}\tcorpo {name} (riservato)")
    (OUT / "bit_palette.gpl").write_text("\n".join(lines) + "\n", encoding="utf-8")


def screen_template() -> None:
    im = Image.new("RGBA", (SCREEN_W, SCREEN_H), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    # Fuori dagli angoli arrotondati: rosso semitrasparente
    mask = Image.new("L", (SCREEN_W, SCREEN_H), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, SCREEN_W - 1, SCREEN_H - 1), CORNER_R, fill=255)
    outside = Image.new("RGBA", (SCREEN_W, SCREEN_H), (255, 40, 40, 160))
    im.paste(outside, (0, 0), Image.eval(mask, lambda v: 255 - v))
    # Area sicura tratteggiata
    for x in range(SAFE, SCREEN_W - SAFE, 2):
        d.point((x, SAFE), (255, 103, 0, 255))
        d.point((x, SCREEN_H - SAFE - 1), (255, 103, 0, 255))
    for y in range(SAFE, SCREEN_H - SAFE, 2):
        d.point((SAFE, y), (255, 103, 0, 255))
        d.point((SCREEN_W - SAFE - 1, y), (255, 103, 0, 255))
    im.save(OUT / "schermo_120x140.png")


def body_frame(dy: int) -> Image.Image:
    im = Image.new("RGBA", (BIT, BIT), (0, 0, 0, 0))
    for y, a, b in BODY:
        for x in range(a, b + 1):
            if x in (a, b) or y in (13, 50):
                c = RAMP["contorno"]
            elif x >= b - 2 or y >= 47:
                c = RAMP["ombra"]
            elif 19 <= y <= 22 and 18 <= x <= 21:
                c = RAMP["chiaro"]
            else:
                c = RAMP["base"]
            im.putpixel((x, y + dy), c + (255,))
    return im


def bit_templates() -> None:
    # Tela 64x64 con la sagoma di riferimento e i punti di aggancio
    ref = Image.new("RGBA", (BIT, BIT), (0, 0, 0, 0))
    for y, a, b in BODY:
        for x in range(a, b + 1):
            ref.putpixel((x, y), (200, 200, 200, 110))
    for name, (x, y) in BODY_ANCHORS.items():
        ref.putpixel((x, y), ANCHORS[name] + (255,))
    ref.save(OUT / "bit_64x64_riferimento.png")

    # Esempio di consegna: animazione "fermo" di 4 frame e il file delle ancore
    offsets = [0, 1, 1, 0]
    strip = Image.new("RGBA", (BIT * len(offsets), BIT), (0, 0, 0, 0))
    anchors = Image.new("RGBA", strip.size, (0, 0, 0, 0))
    for i, dy in enumerate(offsets):
        strip.paste(body_frame(dy), (i * BIT, 0))
        for name, (x, y) in BODY_ANCHORS.items():
            anchors.putpixel((i * BIT + x, y + dy), ANCHORS[name] + (255,))
    strip.save(OUT / "esempio_bit_corpo_fermo__4fps_loop.png")
    anchors.save(OUT / "esempio_bit_corpo_fermo__ancore.png")

    # Esempio di occhi: una cella 32x16 per ogni espressione, nell'ordine fisso
    eyes = Image.new("RGBA", (32 * len(EXPRESSIONS), 16), (0, 0, 0, 0))
    d = ImageDraw.Draw(eyes)
    white, black = (255, 255, 255, 255), (29, 29, 31, 255)
    for i, expr in enumerate(EXPRESSIONS):
        ox = i * 32
        for cx in (ox + 11, ox + 20):
            if expr in ("chiusa", "stanca"):
                d.line((cx - 2, 8, cx + 2, 8), black)
            elif expr == "morta":
                d.line((cx - 2, 6, cx + 2, 10), black)
                d.line((cx - 2, 10, cx + 2, 6), black)
            elif expr == "felice":
                d.line((cx - 2, 9, cx, 7), black)
                d.line((cx, 7, cx + 2, 9), black)
            else:
                d.rectangle((cx - 2, 5, cx + 2, 11), outline=white)
    eyes.save(OUT / "esempio_bit_occhi_anelli.png")

    # Esempio del file dei colori: una riga per colore (chiaro, base, ombra, contorno)
    colors = Image.new("RGB", (4, len(EXAMPLE_COLORS)))
    for y, row in enumerate(EXAMPLE_COLORS):
        for x, v in enumerate(row):
            colors.putpixel((x, y), rgb(v))
    colors.save(OUT / "esempio_bit_colori.png")


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    write_gpl()
    screen_template()
    bit_templates()
    for f in sorted(OUT.iterdir()):
        print(f.relative_to(ROOT))


if __name__ == "__main__":
    main()
