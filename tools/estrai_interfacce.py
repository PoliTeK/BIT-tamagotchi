#!/usr/bin/env python3
"""Ricava dalle tavole del designer le immagini per il display rotondo 466x466.

Sorgenti (in assets/):
- interfacce.svg: tutte le schermate (versione di novembre 2026: niente Crea, nuove sezioni Cosmetici,
  Luce e Suono, livelli a percorso, contatore dei punti nelle sessioni e nel negozio);
- personalize/: occhi (file che iniziano per "o") e bocche (file che iniziano per "b") del Bit;
- figma/bit_grande_arancione_0..3.png: i quattro fotogrammi dell'animazione del Bit (dal primo prototipo Figma).

Passi:
1. disegna gli SVG con Edge in modalità headless, caricando i font pixel del designer
   (8-bit Arcade In/Out e Pixel Operator: non sono nel repo, vanno scaricati da dafont.com);
2. ritaglia ogni schermata rotonda (cerchi di raggio 233 = 466 px, la risoluzione del display);
3. per non riempire la flash salva ogni schermata senza il nero attorno, e le varianti
   (pulsante premuto, fotogrammi delle animazioni) solo come "toppa" della zona che cambia;
4. trasforma i fotogrammi del Bit in maschere senza viso (il colore lo sceglie il firmware) e ricava
   dove agganciare occhi e bocca in ogni fotogramma;
5. toglie il Bit arancione disegnato nelle altre schermate (accordatore, sessione) e prepara il Bit
   personalizzabile anche alle loro dimensioni, così il firmware ci mette quello creato dall'utente;
6. scrive posizioni, zone di tocco ed elenchi in main/round_layout.h.

I dettagli neri piccoli (occhi, testo dentro i pulsanti pieni) diventano un nero quasi puro e i pixel
quasi neri dei bordi sfumati diventano nero: così il nero di sfondo è sempre esattamente 0x000000.

Richiede Pillow e Microsoft Edge. Uso:
    python tools/estrai_interfacce.py --fonts CARTELLA_FONT

CARTELLA_FONT deve contenere "8-bit Arcade In.ttf", "8-bit Arcade Out.ttf" e "PixelOperator.ttf".
"""

import argparse
import json
import re
import subprocess
import tempfile
import xml.etree.ElementTree as ET
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parent.parent
ASSETS = ROOT / "assets"
OUT = ASSETS / "round"
HEADER = ROOT / "main" / "round_layout.h"
EDGE = Path(r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe")
D = 466
R = D // 2
NEAR_BLACK = (8, 8, 8)    # dettagli neri, distinti dal nero di sfondo
DETAIL_MAX_PX = 1500      # un'area nera più piccola di così è un dettaglio, non lo sfondo

# interfacce.svg: tavola del designer ("Tavola da disegnoN" nel file Affinity) -> nome.
# Le tavole non elencate non servono al firmware.
NAMES = {
    33: "logo",
    9: "info_1", 10: "info_1_premuto", 11: "info_2", 12: "info_2_premuto", 13: "info_3", 14: "info_3_premuto",
    # Creazione del Bit: quattro file di frecce (la tavola 15 non ha l'OK: si prende da quella dei Cosmetici)
    15: "colore",
    # Cosmetici / guardaroba: le stesse quattro file più la quinta per i cosmetici, e il pulsante OK
    151: "cosmetici", 152: "cosmetici_ok",
    # "Sei sicuro? potrai cambiare l'aspetto anche in seguito."
    41: "conferma", 42: "conferma_no", 43: "conferma_si",
    # Menu a carosello: il Bit grande, poi le sezioni (Crea non c'è più)
    161: "home",
    16: "menu_pratica", 22: "menu_pratica_premuto",
    17: "menu_accorda", 24: "menu_accorda_premuto",
    19: "menu_negozio", 29: "menu_negozio_premuto",
    20: "menu_livelli", 30: "menu_livelli_premuto",
    21: "menu_opzioni", 32: "opzioni_luce", 53: "opzioni_suono", 54: "opzioni_arresto", 551: "opzioni_reset",
    201: "menu_cosmetici", 309: "menu_cosmetici_premuto",
    23: "pratica", 34: "pratica_libero", 35: "pratica_tempo",
    # Accordatore: la lancetta a destra indica rosso (stonato), verde (intonato), giallo (quasi)
    25: "accorda_rosso", 26: "accorda_verde", 36: "accorda_giallo",
    # Sessione di pratica: Libero (onda, o linea piatta nel silenzio) e A tempo (metronomo a due fotogrammi)
    44: "sessione_libero", 441: "sessione_silenzio", 45: "sessione_tempo_0", 52: "sessione_tempo_1",
    38: "negozio",
    39: "acquisto", 50: "acquisto_no", 51: "acquisto_si",
    # Livelli: percorso numerato; ogni tavola riempie una casella in più (305 sposta la vista ai livelli 4-6)
    **{301 + i: f"livelli_{i}" for i in range(8)},
    # Sottopagine delle impostazioni: tre livelli di luce e di volume
    55: "luce_0", 552: "luce_1", 553: "luce_2",
    554: "suono_0", 555: "suono_1", 556: "suono_2",
}

# File con poche schermate senza nome: nomi nell'ordine di lettura (dall'alto in basso, da sinistra a destra).
# Vuoto: persona.svg e sicuro.svg sono stati sostituiti dalle tavole 151-152 e 41-43 di interfacce.svg.
ORDERED = {}

# Variante -> immagine di base su cui si appoggia la toppa
PATCHES = {
    "info_1_premuto": "info_1", "info_2_premuto": "info_2", "info_3_premuto": "info_3",
    "cosmetici_ok": "cosmetici",
    "conferma_no": "conferma", "conferma_si": "conferma",
    "menu_pratica_premuto": "menu_pratica", "menu_accorda_premuto": "menu_accorda",
    "menu_negozio_premuto": "menu_negozio", "menu_livelli_premuto": "menu_livelli",
    "menu_cosmetici_premuto": "menu_cosmetici",
    "opzioni_luce": "menu_opzioni", "opzioni_suono": "menu_opzioni", "opzioni_reset": "menu_opzioni",
    "opzioni_arresto": "menu_opzioni",
    "pratica_libero": "pratica", "pratica_tempo": "pratica",
    "accorda_verde": "accorda_rosso", "accorda_giallo": "accorda_rosso",
    "sessione_silenzio": "sessione_libero", "sessione_tempo_1": "sessione_tempo_0",
    "acquisto_no": "acquisto", "acquisto_si": "acquisto",
    **{f"livelli_{i}": "livelli_0" for i in range(1, 4)},
    **{f"livelli_{i}": "livelli_4" for i in range(5, 8)},
    "luce_1": "luce_0", "luce_2": "luce_0", "suono_1": "suono_0", "suono_2": "suono_0",
}
ANIMATED = re.compile(r"(accorda|sessione|livelli|luce|suono)_")
# Differenza minima per i fotogrammi animati; il metronomo cambia solo la sfumatura (arancione/marrone)
ANIM_THRESHOLD = {"sessione_tempo_1": 30}

# Schermate con il contatore dei punti (icona moneta + "001"): il numero si cancella e lo scrive il firmware.
HUD_SCREENS = ["sessione_libero", "sessione_silenzio", "sessione_tempo_0", "sessione_tempo_1", "negozio"]
# Font e dimensione del contatore nelle tavole (testo "001", 36.169 px scalato di 1.153846)
HUD_FONT = ("8-bit-Arcade-In-Medium", 36.169 * 1.153846)

# Colori del Bit: palette della brand identity (brandidentity.pdf, pagina 138, "Palette colori BIT")
BIT_COLORS = [0xFF8921, 0x6A00FF, 0xFF00FF, 0xFF0000, 0x0000FF, 0x00FFFF, 0x00FF00]
BIT_FRAMES = [ASSETS / "figma" / f"bit_grande_arancione_{i}.png" for i in range(4)]

# Schermate in cui il designer ha disegnato il Bit: lì il firmware mette quello personalizzato.
# Per ognuna: (schermata da cui misurarlo, schermate da cui cancellarlo)
BIT_SPOTS = {
    "home": ("home", ["home"]),
    "accorda": ("accorda_rosso", ["accorda_rosso", "accorda_verde", "accorda_giallo"]),
    "sessione_libero": ("sessione_libero", ["sessione_libero", "sessione_silenzio"]),
    "sessione_tempo": ("sessione_tempo_0", ["sessione_tempo_0", "sessione_tempo_1"]),
}

# Zona in cui cercare il pulsante premuto, quando la variante cambia anche altrove
PATCH_AREA = {"cosmetici_ok": (0, 330, D, D)}

FONT_FACES = [("8-bit Arcade In", "8-bit Arcade In.ttf"), ("8-bit-Arcade-In-Medium", "8-bit Arcade In.ttf"),
              ("8-bit Arcade Out", "8-bit Arcade Out.ttf"), ("8-bit-Arcade-Out-Medium", "8-bit Arcade Out.ttf"),
              ("Pixel Operator", "PixelOperator.ttf"), ("PixelOperator", "PixelOperator.ttf")]


def parse_transform(t):
    m = [1, 0, 0, 1, 0, 0]
    for name, args in re.findall(r"(\w+)\(([^)]*)\)", t or ""):
        a = [float(x) for x in re.split(r"[ ,]+", args.strip()) if x]
        n = {"matrix": lambda: a,
             "translate": lambda: [1, 0, 0, 1, a[0], a[1] if len(a) > 1 else 0],
             "scale": lambda: [a[0], 0, 0, a[1] if len(a) > 1 else a[0], 0, 0]}[name]()
        m = mul(m, n)
    return m


def mul(p, q):
    a, b, c, d, e, f = p
    g, h, i, j, k, l = q
    return [a * g + c * h, b * g + d * h, a * i + c * j, b * i + d * j, a * k + c * l + e, b * k + d * l + f]


def svg_size(svg: Path):
    vb = [float(v) for v in ET.parse(svg).getroot().get("viewBox").split()]
    return int(round(vb[2])), int(round(vb[3]))


def screen_centers(svg: Path):
    """Cerchi di raggio 233 nell'SVG: elenco di (tavola, (x, y)); tavola è None se non ha nome."""
    ns = "{http://www.w3.org/2000/svg}"
    found = []

    def walk(el, m, board):
        m = mul(m, parse_transform(el.get("transform")))
        bid = el.get("id") or ""
        if bid.startswith("Tavola-da-disegno"):
            board = int(bid.rsplit("o", 1)[1])
        if el.tag == ns + "circle" and abs(abs(m[0]) * float(el.get("r")) - R) < 1:
            cx, cy = float(el.get("cx")), float(el.get("cy"))
            c = (m[0] * cx + m[2] * cy + m[4], m[1] * cx + m[3] * cy + m[5])
            # lo stesso cerchio può comparire due volte (sfondo e ritaglio)
            if not any(abs(c[0] - p[0]) < 3 and abs(c[1] - p[1]) < 3 for _, p in found):
                found.append((board, c))
        for ch in el:
            walk(ch, m, board)

    walk(ET.parse(svg).getroot(), [1, 0, 0, 1, 0, 0], None)
    return found


def screenshot(html: str, w: int, h: int, tmp: Path, name: str) -> Image.Image:
    page = tmp / f"{name}.html"
    out = tmp / f"{name}.png"
    page.write_text(html, encoding="utf-8")
    subprocess.run([str(EDGE), "--headless=new", "--disable-gpu", "--hide-scrollbars",
                    "--allow-file-access-from-files", "--force-device-scale-factor=1",
                    f"--window-size={w},{h}", "--virtual-time-budget=5000",
                    f"--screenshot={out}", page.as_uri()], check=True, capture_output=True)
    return Image.open(out).convert("RGB")


def inline_svg(svg: Path, style="") -> str:
    text = svg.read_text(encoding="utf-8")
    w, h = svg_size(svg)
    text = text[text.index("<svg"):].replace('width="100%" height="100%"', f'width="{w}" height="{h}" style="{style}"', 1)
    return text


def render(svg: Path, fonts: Path, tmp: Path) -> Image.Image:
    url = fonts.resolve().as_uri()
    css = "".join(f"@font-face{{font-family:'{n}';src:url('{url}/{f}')}}" for n, f in FONT_FACES)
    css += "html,body{margin:0;background:#fff}svg{display:block}"
    w, h = svg_size(svg)
    return screenshot(f"<!doctype html><meta charset=utf-8><style>{css}</style>{inline_svg(svg)}", w, h, tmp,
                      svg.stem)


def cut(img: Image.Image, cx: float, cy: float) -> Image.Image:
    crop = img.crop((round(cx - R), round(cy - R), round(cx + R), round(cy + R)))
    # Fuori dal cerchio (e sul suo bordo sfumato) è tutto nero: lì il display non c'è
    mask = Image.new("L", (D, D), 0)
    ImageDraw.Draw(mask).ellipse((1, 1, D - 2, D - 2), fill=255)
    out = Image.new("RGB", (D, D))
    out.paste(crop, (0, 0), mask)
    return out


def even_box(box):
    """Allarga un rettangolo a coordinate pari: il pannello CO5300 disegna a coppie di pixel."""
    x0, y0, x1, y1 = box
    return max(0, x0) & ~1, max(0, y0) & ~1, min(D, (x1 + 1) & ~1), min(D, (y1 + 1) & ~1)


def regions(img: Image.Image, test):
    """Gruppi di pixel adiacenti (4 vicini) che soddisfano test(pixel): elenco di liste di coordinate."""
    w, h = img.size
    px = img.load()
    seen = bytearray(w * h)
    out = []
    for y in range(h):
        for x in range(w):
            if seen[y * w + x] or not test(px[x, y]):
                continue
            seen[y * w + x] = 1
            stack, pts = [(x, y)], []
            while stack:
                a, b = stack.pop()
                pts.append((a, b))
                for na, nb in ((a + 1, b), (a - 1, b), (a, b + 1), (a, b - 1)):
                    if 0 <= na < w and 0 <= nb < h and not seen[nb * w + na] and test(px[na, nb]):
                        seen[nb * w + na] = 1
                        stack.append((na, nb))
            out.append(pts)
    return out


def bbox(pts):
    xs = [p[0] for p in pts]
    ys = [p[1] for p in pts]
    return min(xs), min(ys), max(xs) + 1, max(ys) + 1


def components(img: Image.Image, test, join=0):
    """Rettangoli dei gruppi di pixel che soddisfano test(pixel).
    Con join > 0 unisce anche i pixel distanti fino a join (es. le frecce fatte di quadratini staccati)."""
    if join:
        mask = Image.new("L", img.size)
        mask.putdata([255 if test(p) else 0 for p in img.getdata()])
        mask = mask.filter(ImageFilter.MaxFilter(2 * join + 1))
        return [(a + join, b + join, c - join, d - join) for a, b, c, d in components(mask, lambda v: v > 0)]
    return [bbox(pts) for pts in regions(img, test)]


def area(b):
    return (b[2] - b[0]) * (b[3] - b[1])


def mark_details(img: Image.Image) -> Image.Image:
    """Nero dello sfondo -> nero puro; piccole aree nere (dettagli) -> NEAR_BLACK.
    I pixel quasi neri (bordi sfumati dei testi) diventano sfondo."""
    out = img.copy()
    px = out.load()
    for y in range(D):
        for x in range(D):
            if max(px[x, y]) < 60:
                px[x, y] = (0, 0, 0)
    for pts in regions(out, lambda p: p == (0, 0, 0)):
        if len(pts) < DETAIL_MAX_PX:
            for p in pts:
                px[p] = NEAR_BLACK
    return out


def bit_frame(path: Path):
    """Fotogramma del Bit -> (maschera del corpo senza viso, rettangolo degli occhi, rettangolo della bocca, immagine).
    Il corpo è di un solo colore: l'opacità della maschera è quanto il pixel somiglia a quel colore.
    Il viso sono le zone scure chiuse dentro il corpo (lo sfondo scuro tocca invece il bordo)."""
    img = Image.open(path).convert("RGB")
    w, h = img.size
    body = max(img.getcolors(1 << 16), key=lambda c: c[0] if max(c[1]) > 100 else 0)[1]
    mask = Image.new("L", img.size)
    mask.putdata([min(255, round(255 * p[0] / body[0])) for p in img.getdata()])
    face = []
    for pts in regions(img, lambda p: max(p) < 100):
        x0, y0, x1, y1 = bbox(pts)
        if x0 > 0 and y0 > 0 and x1 < w and y1 < h:
            face.append((x0, y0, x1, y1))
            for p in pts:
                mask.putpixel(p, 255)
    # Fasce verticali: la prima sono gli occhi, il resto la bocca (anche se fatta di più pezzi)
    face.sort(key=lambda b: b[1])
    top = [face[0]]
    for b in face[1:]:
        if b[1] <= max(t[3] for t in top):
            top.append(b)
    rest = [b for b in face if b not in top]

    def union(boxes):
        return (min(b[0] for b in boxes), min(b[1] for b in boxes), max(b[2] for b in boxes), max(b[3] for b in boxes))

    # Anche i bordi sfumati del viso diventano corpo: i rettangoli del viso stanno tutti dentro il Bit
    for x0, y0, x1, y1 in face:
        ImageDraw.Draw(mask).rectangle((x0 - 2, y0 - 2, x1 + 1, y1 + 1), fill=255)
    return mask, union(top), union(rest), img


def render_parts(tmp: Path):
    """Occhi e bocche: piccoli disegni neri su griglia di 5 px. Diventano PNG con trasparenza."""
    folder = ASSETS / "personalize"
    files = sorted(folder.glob("*.svg"))
    x = 10
    placed = []
    html = []
    for f in files:
        w, h = svg_size(f)
        html.append(inline_svg(f, f"position:absolute;left:{x}px;top:10px"))
        placed.append((f, x, w, h))
        x += w + 20
    sheet = screenshot("<!doctype html><meta charset=utf-8><style>html,body{margin:0;background:#fff}</style>"
                       + "".join(html), x, 100, tmp, "parti")
    eyes, mouths = [], []
    for f, px, w, h in placed:
        crop = sheet.crop((px, 10, px + w, 10 + h))
        part = Image.new("RGBA", (w, h))
        part.putdata([NEAR_BLACK + (255,) if sum(p) < 384 else (0, 0, 0, 0) for p in crop.getdata()])
        number = re.findall(r"\d+", f.stem)[-1]
        # "0 4.svg" ha uno zero al posto della o: è l'occhio numero 4
        kind = "bocca" if f.stem.lower().startswith("b") else "occhi"
        name = f"{kind}_{number}"
        (mouths if kind == "bocca" else eyes).append((int(number), name, part))
    return sorted(eyes), sorted(mouths)


def render_digits(fonts: Path, tmp: Path):
    """Cifre 0-9 del contatore dei punti, con lo stesso font e la stessa dimensione delle tavole.
    Diventano maschere A8 (il firmware le colora). Restituisce (maschere, passo tra una cifra e l'altra)."""
    url = fonts.resolve().as_uri()
    css = "".join(f"@font-face{{font-family:'{n}';src:url('{url}/{f}')}}" for n, f in FONT_FACES)
    family, size = HUD_FONT
    cell = 60
    css += (f"html,body{{margin:0;background:#000}}div{{position:absolute;top:10px;font-family:'{family}';"
            f"font-size:{size}px;color:#F48100;line-height:1;white-space:pre}}")
    texts = [str(d) for d in range(10)] + ["00"]
    html = "".join(f"<div style='left:{10 + i * cell}px'>{t}</div>" for i, t in enumerate(texts))
    sheet = screenshot(f"<!doctype html><meta charset=utf-8><style>{css}</style>{html}",
                       20 + len(texts) * cell, 100, tmp, "cifre")
    boxes = []
    for i in range(len(texts)):
        crop = sheet.crop((10 + i * cell - 4, 0, 10 + (i + 1) * cell - 4, 100))
        b = crop.convert("L").point(lambda v: 255 if v > 60 else 0).getbbox()
        boxes.append((crop, b))
    # Stessa fascia verticale per tutte le cifre, così stanno allineate
    top = min(b[1] for _, b in boxes[:10])
    bottom = max(b[3] for _, b in boxes[:10])
    digits = []
    for crop, b in boxes[:10]:
        g = crop.crop((b[0], top, b[2], bottom)).convert("RGB")
        mask = Image.new("L", g.size)
        mask.putdata([min(255, round(255 * max(p) / 0xF4)) for p in g.getdata()])
        digits.append(mask)
    w00 = boxes[10][1][2] - boxes[10][1][0]
    advance = w00 - digits[0].width
    return digits, advance


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--fonts", type=Path, required=True, help="cartella con i font del designer")
    args = ap.parse_args()

    tmp = Path(tempfile.mkdtemp(prefix="bit_svg_"))
    screens = {}
    sheet = render(ASSETS / "interfacce.svg", args.fonts, tmp)
    centers = dict(screen_centers(ASSETS / "interfacce.svg"))
    for board, name in NAMES.items():
        if board not in centers:
            raise SystemExit(f"tavola {board} ({name}) non trovata in interfacce.svg")
        screens[name] = cut(sheet, *centers[board])
    for file, names in ORDERED.items():
        svg = ASSETS / file
        found = sorted((c for _, c in screen_centers(svg)), key=lambda c: (round(c[1] / 100), c[0]))
        if len(found) != len(names):
            raise SystemExit(f"{file}: {len(found)} schermate invece di {len(names)}")
        sheet = render(svg, args.fonts, tmp)
        for name, c in zip(names, found):
            screens[name] = cut(sheet, *c)

    screens = {n: mark_details(img) for n, img in screens.items()}

    # Contatore dei punti: il testo "001" accanto all'icona della moneta (più basso e più largo dell'icona).
    # Si cancella; il firmware ci scrive i punti veri con le cifre generate qui sotto.
    hud = {}
    for name in HUD_SCREENS:
        texts = [b for b in components(screens[name], lambda p: max(p) > 40, join=3)
                 if b[3] - b[1] <= 20 and 25 <= b[2] - b[0] <= 100]
        if len(texts) != 1:
            raise SystemExit(f"{name}: contatore dei punti non trovato ({texts})")
        box = texts[0]
        ImageDraw.Draw(screens[name]).rectangle((box[0] - 1, box[1] - 1, box[2], box[3]), fill=0)
        hud[name] = box
    digits, digit_advance = render_digits(args.fonts, tmp)

    # Bit disegnato nelle schermate: il gruppo arancione con più pixel (la forma d'onda è più sottile)
    def is_body(p):
        return p[0] > 200 and 100 < p[1] < 170 and p[2] < 80

    drawn_bits = {}
    for spot, (source, erase) in BIT_SPOTS.items():
        drawn_bits[spot] = bbox(max(regions(screens[source], is_body), key=len))
    for spot, (source, erase) in BIT_SPOTS.items():
        x0, y0, x1, y1 = drawn_bits[spot]
        for name in erase:
            # 2 px in più per i bordi sfumati, che non superano la soglia di is_body
            ImageDraw.Draw(screens[name]).rectangle((x0 - 2, y0 - 2, x1 + 1, y1 + 1), fill=0)

    OUT.mkdir(parents=True, exist_ok=True)
    for f in OUT.glob("*.png"):
        f.unlink()
    layout = {}   # nome -> (x, y) sullo schermo
    rects = {}    # zone di tocco
    extra = []    # immagini senza posizione fissa (Bit, occhi, bocche, cifre)

    for d, mask in enumerate(digits):
        mask.save(OUT / f"cifra_{d}_a8.png")
        extra.append(f"cifra_{d}_a8")

    def save(name, img, box):
        img.crop(box).save(OUT / f"{name}.png")
        layout[name] = box[:2]

    # La tavola della creazione non ha il pulsante OK: lo stesso pulsante dei Cosmetici, nello stesso punto
    ok = [b for b in components(screens["cosmetici"], lambda p: max(p) > 40, join=8)
          if b[1] >= 330 and b[2] - b[0] > 60]
    if len(ok) != 1:
        raise SystemExit(f"cosmetici: pulsante OK non trovato ({ok})")
    ok = (ok[0][0] - 2, ok[0][1] - 2, ok[0][2] + 2, ok[0][3] + 2)
    screens["colore"] = screens["colore"].copy()
    screens["colore"].paste(screens["cosmetici"].crop(ok), ok[:2])

    # Personalizzazione: si toglie il Bit disegnato nella tavola (il firmware mette quello animato).
    # Frecce: gruppi piccoli; il pulsante OK è più grande e resta fuori.
    def erase_bit_and_find_arrows(name):
        drawn = max(components(screens[name], lambda p: max(p) > 40), key=area)
        screens[name] = screens[name].copy()
        ImageDraw.Draw(screens[name]).rectangle((drawn[0], drawn[1], drawn[2] - 1, drawn[3] - 1), fill=0)
        found = sorted((b for b in components(screens[name], lambda p: max(p) > 40, join=8)
                        if b[2] - b[0] <= 40 and b[3] - b[1] <= 60), key=lambda b: (b[1], b[0]))
        return drawn, found

    drawn, arrows = erase_bit_and_find_arrows("colore")
    drawn_cosmetici, arrows_cosmetici = erase_bit_and_find_arrows("cosmetici")
    if len(arrows) != 8 or len(arrows_cosmetici) != 10:
        raise SystemExit(f"frecce: {len(arrows)} nella creazione (attese 8), "
                         f"{len(arrows_cosmetici)} nei cosmetici (attese 10)")
    # Stesso Bit, a meno dei bordi sfumati (le tavole sono spostate tra loro di frazioni di pixel)
    if any(abs((drawn[i + 2] - drawn[i]) - (drawn_cosmetici[i + 2] - drawn_cosmetici[i])) > 2 for i in (0, 1)):
        raise SystemExit(f"il Bit dei Cosmetici {drawn_cosmetici} ha una dimensione diversa "
                         f"da quello della creazione {drawn}")

    # Bit animato: maschere senza viso, appoggiate in basso e centrate dove stava il Bit della tavola
    frames = [bit_frame(f) for f in BIT_FRAMES]
    fw, fh = frames[0][0].size
    layout["bit"] = (((drawn[0] + drawn[2]) // 2 - fw // 2) & ~1, (drawn[3] - fh) & ~1)
    bit_cosmetici = (((drawn_cosmetici[0] + drawn_cosmetici[2]) // 2 - fw // 2) & ~1, (drawn_cosmetici[3] - fh) & ~1)
    anchors = []
    for i, (mask, eyes_box, mouth_box, _) in enumerate(frames):
        mask.save(OUT / f"bit_{i}_a8.png")
        extra.append(f"bit_{i}_a8")
        anchors.append((((eyes_box[0] + eyes_box[2]) // 2, (eyes_box[1] + eyes_box[3]) // 2),
                        ((mouth_box[0] + mouth_box[2]) // 2, (mouth_box[1] + mouth_box[3]) // 2)))

    # Dimensioni del Bit nelle altre schermate: stessa altezza di quello disegnato, appoggiato in basso
    # e centrato. Si ridimensiona a blocchi (NEAREST) per non sfumare la pixel art.
    size_scales = [1.0]
    spots = {}
    for spot, box in drawn_bits.items():
        scale = (box[3] - box[1]) / fh
        if not any(abs(scale - v) < 0.01 for v in size_scales):
            size_scales.append(scale)
        k = next(i for i, v in enumerate(size_scales) if abs(scale - v) < 0.01)
        w, h = round(fw * size_scales[k]), round(fh * size_scales[k])
        spots[spot] = (((box[0] + box[2]) // 2 - w // 2) & ~1, (box[3] - h) & ~1, k)
    face_eyes = frames[0][3].crop(frames[0][1])
    face_mouth = frames[0][3].crop(frames[0][2])

    # Occhi e bocche del designer; quello uguale al viso del primo fotogramma è la scelta iniziale
    eyes, mouths = render_parts(tmp)

    def same_shape(part, drawn_face):
        mask = [a == 255 for *_, a in part.getdata()]
        return part.size == drawn_face.size and mask == [max(p) < 100 for p in drawn_face.getdata()]

    for _, name, part in eyes + mouths:
        part.save(OUT / f"{name}.png")
        extra.append(name)

    # Le stesse immagini alle altre dimensioni: suffisso _s1, _s2, ...
    def scaled(img, k):
        return img.resize((max(1, round(img.width * size_scales[k])), max(1, round(img.height * size_scales[k]))),
                          Image.NEAREST)

    for k in range(1, len(size_scales)):
        for i, (mask, *_rest) in enumerate(frames):
            scaled(mask, k).save(OUT / f"bit_{i}_s{k}_a8.png")
            extra.append(f"bit_{i}_s{k}_a8")
        for _, name, part in eyes + mouths:
            scaled(part, k).save(OUT / f"{name}_s{k}.png")
            extra.append(f"{name}_s{k}")
    default_eyes = next((i for i, (_, _, p) in enumerate(eyes) if same_shape(p, face_eyes)), 0)
    default_mouth = next((i for i, (_, _, p) in enumerate(mouths) if same_shape(p, face_mouth)), 0)

    # Negozio: una fila per ogni freccia a sinistra
    shop_arrows = [b for b in components(screens["negozio"], lambda p: max(p) > 40, join=8) if b[2] < D // 2 - 40]
    rects["shop_rows"] = sorted((0, b[1] - 20, D, b[3] + 20) for b in shop_arrows if 40 <= b[3] - b[1] < 60)

    for name, img in screens.items():
        if name in PATCHES:
            continue
        save(name, img, even_box(img.getbbox() or (0, 0, 2, 2)))

    # Le tavole sono spostate tra loro di frazioni di pixel, quindi i bordi sfumati cambiano ovunque.
    # Pulsanti: la zona che nella variante premuta diventa piena di colore (prima era nera).
    # Animazioni: le differenze forti tra il fotogramma e il primo.
    for name, base in PATCHES.items():
        var, ref = screens[name], screens[base]
        if ANIMATED.match(name):
            limit = ANIM_THRESHOLD.get(name, 80)
            diff = ImageChops.difference(var, ref).convert("L").point(lambda v: 255 if v > limit else 0)
            box = diff.getbbox()
            margin = 2
        else:
            filled = Image.new("L", var.size)
            filled.putdata([255 if max(a) > 150 and max(b) < 60 else 0
                             for a, b in zip(var.getdata(), ref.getdata())])
            if name in PATCH_AREA:
                keep = Image.new("L", var.size)
                ImageDraw.Draw(keep).rectangle(PATCH_AREA[name], fill=255)
                filled = ImageChops.multiply(filled, keep)
            parts = components(filled, lambda v: v > 0, join=3)
            box = max(parts, key=area) if parts else None
            margin = 6  # comprende tutto il bordo del pulsante
        if not box:
            raise SystemExit(f"{name}: nessuna differenza da {base}")
        box = even_box((box[0] - margin, box[1] - margin, box[2] + margin, box[3] + margin))
        save(name, screens[name], box)
        rects[name] = box

    sizes = {n: Image.open(OUT / f"{n}.png").size for n in list(layout) + extra if n != "bit"}
    total = sum(a * b * (1 if n.endswith("_a8") else 2) for n, (a, b) in sizes.items())

    def c_rect(b):
        return f"{{{b[0]}, {b[1]}, {b[2] - b[0]}, {b[3] - b[1]}}}"

    lines = ["// Generato da tools/estrai_interfacce.py a partire dalle tavole del designer - non modificare a mano.",
             "#pragma once", "", "typedef struct {", "    int x, y, w, h;", "} round_rect_t;", ""]
    for name, (x, y) in sorted(layout.items()):
        lines.append(f"#define POS_{name.upper()} {x}, {y}")
    lines.append("")
    lines.append("// Zone di tocco dei pulsanti: dove la variante premuta differisce da quella normale")
    for name in PATCHES:
        if not ANIMATED.match(name):
            lines.append(f"#define RECT_{name.upper()} {c_rect(rects[name])}")
    lines.append("")
    lines.append("// Frecce della creazione (4 file) e dei Cosmetici (5 file), dall'alto in basso e da sinistra a destra")
    lines.append(f"#define ARROW_COUNT {len(arrows)}")
    lines.append("static const round_rect_t ARROWS[ARROW_COUNT] = {" + ", ".join(c_rect(b) for b in arrows) + "};")
    lines.append(f"#define ARROW_COSMETICI_COUNT {len(arrows_cosmetici)}")
    lines.append("static const round_rect_t ARROWS_COSMETICI[ARROW_COSMETICI_COUNT] = {"
                 + ", ".join(c_rect(b) for b in arrows_cosmetici) + "};")
    lines.append("")
    lines.append("// Bit animato: fotogrammi (maschere A8 colorate dal firmware), occhi e bocche, in più dimensioni")
    lines.append("// (0 = personalizzazione, le altre per le schermate in cui il designer ha disegnato il Bit).")
    lines.append("// face: centro degli occhi (x, y) e della bocca (w, h) in ogni fotogramma, dal suo angolo in alto a sinistra")
    lines.append(f"#define BIT_FRAME_COUNT {len(frames)}")
    lines.append(f"#define EYES_COUNT {len(eyes)}")
    lines.append(f"#define MOUTH_COUNT {len(mouths)}")
    lines.append(f"#define BIT_SIZE_COUNT {len(size_scales)}")
    lines.append("#define BIT_COLOR_LIST {" + ", ".join(f"0x{c:06X}" for c in BIT_COLORS) + "}")
    lines.append("#define BIT_SIZES_INIT { \\")
    for k, sc in enumerate(size_scales):
        suf = "" if k == 0 else f"_s{k}"
        fr = ", ".join(f"&img_bit_{i}{suf}_a8" for i in range(len(frames)))
        ey = ", ".join(f"&img_{n}{suf}" for _, n, _ in eyes)
        mo = ", ".join(f"&img_{n}{suf}" for _, n, _ in mouths)
        fa = ", ".join(f"{{{round(e[0] * sc)}, {round(e[1] * sc)}, {round(m[0] * sc)}, {round(m[1] * sc)}}}"
                       for e, m in anchors)
        lines.append(f"    {{{{{fr}}}, {{{ey}}}, {{{mo}}}, {{{fa}}}}}, \\")
    lines.append("}")
    lines.append("")
    lines.append("// Dove mettere il Bit personalizzato: x, y e dimensione (indice in BIT_SIZES_INIT)")
    lines.append(f"#define BIT_SPOT_COLORE {{{layout['bit'][0]}, {layout['bit'][1]}, 0}}")
    lines.append(f"#define BIT_SPOT_COSMETICI {{{bit_cosmetici[0]}, {bit_cosmetici[1]}, 0}}")
    for spot, (x, y, k) in spots.items():
        lines.append(f"#define BIT_SPOT_{spot.upper()} {{{x}, {y}, {k}}}")
    lines.append(f"#define DEFAULT_EYES {default_eyes}   // il viso disegnato sul Bit nella tavola")
    lines.append(f"#define DEFAULT_MOUTH {default_mouth}")
    lines.append("")
    lines.append("// File del negozio: toccandole si apre la conferma di acquisto")
    lines.append(f"#define SHOP_ROW_COUNT {len(rects['shop_rows'])}")
    lines.append("static const round_rect_t SHOP_ROWS[SHOP_ROW_COUNT] = {"
                 + ", ".join(c_rect(b) for b in rects["shop_rows"]) + "};")
    lines.append("")
    lines.append("// Contatore dei punti accanto all'icona della moneta: rettangolo del testo \"001\" nelle tavole")
    lines.append("// (il firmware ci scrive i punti con le cifre img_cifra_N_a8, allineate a sinistra)")
    for name in ["sessione_libero", "sessione_tempo_0", "negozio"]:
        lines.append(f"#define HUD_PUNTI_{name.upper()} {c_rect(hud[name])}")
    lines.append(f"#define DIGIT_ADVANCE {digit_advance}   // passo tra due cifre, in pixel")
    lines.append("#define DIGIT_COLOR 0xF48100      // arancione delle grafiche")
    lines.append("#define DIGITS_INIT {" + ", ".join(f"&img_cifra_{d}_a8" for d in range(10)) + "}")
    HEADER.write_text("\n".join(lines) + "\n", encoding="utf-8")

    (OUT / "elenco.json").write_text(json.dumps({"immagini": sorted(sizes), "byte_rgb565": total}, indent=1),
                                     encoding="utf-8")
    print(f"{len(sizes)} immagini, {total / 1024:.0f} KB in RGB565; frecce {len(arrows)}, "
          f"occhi {len(eyes)} (iniziale {default_eyes}), bocche {len(mouths)} (iniziale {default_mouth})")


if __name__ == "__main__":
    main()
