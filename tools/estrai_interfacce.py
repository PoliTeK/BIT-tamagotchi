#!/usr/bin/env python3
"""Ricava dalle tavole del designer le immagini per il display rotondo 466x466.

Sorgenti (in assets/):
- interfacce.svg: tutte le schermate (versione di novembre 2026: niente Crea, nuove sezioni Cosmetici,
  Luce e Suono, livelli a percorso, contatore dei punti nelle sessioni e nel negozio);
- "tavola disegno 11 corretta.svg": la tavola 11 (INFO 2) corretta;
- "prima costruzione.svg": la creazione del Bit al primo avvio (quattro file di frecce e OK);
- batteria.svg: le impostazioni con il modulo batteria in alto (icona e percentuale);
- "animazione bit.svg": i dodici fotogrammi del Bit (dondola e sbatte le palpebre);
- personalize/: occhi (file che iniziano per "o") e bocche (file che iniziano per "b") del Bit.

Gli accessori del negozio sono i tre disegnati nella tavola 38 più alcuni disegnati qui (ACCESSORI_EXTRA);
le espressioni del Bit (felice, arrabbiato, triste) sono i visi delle tavole dell'accordatore.

Passi:
1. disegna gli SVG con Edge in modalità headless, caricando i font pixel del designer
   (8-bit Arcade In/Out e Pixel Operator, in assets/fonts);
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

Richiede Pillow e Microsoft Edge (o un altro browser Chromium indicato con la variabile d'ambiente
EDGE_PATH). Uso:
    python tools/estrai_interfacce.py [--fonts CARTELLA_FONT]

I font del designer ("8-bit Arcade In.ttf", "8-bit Arcade Out.ttf", "PixelOperator.ttf") sono in assets/fonts.
"""

import argparse
import copy
import json
import os
import re
import subprocess
import tempfile
import xml.etree.ElementTree as ET
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageStat

ROOT = Path(__file__).resolve().parent.parent
ASSETS = ROOT / "assets"
OUT = ASSETS / "round"
HEADER = ROOT / "main" / "round_layout.h"
EDGE = Path(os.environ.get("EDGE_PATH", r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"))
D = 466
R = D // 2
NEAR_BLACK = (8, 8, 8)    # dettagli neri, distinti dal nero di sfondo
DETAIL_MAX_PX = 1500      # un'area nera più piccola di così è un dettaglio, non lo sfondo

# interfacce.svg: tavola del designer ("Tavola da disegnoN" nel file Affinity) -> nome.
# Le tavole non elencate non servono al firmware (la 15 è sbagliata, la 11 è nel file a parte).
NAMES = {
    33: "logo",
    9: "info_1", 10: "info_1_premuto", 12: "info_2_premuto", 13: "info_3", 14: "info_3_premuto",
    # Cosmetici / guardaroba: cinque file di frecce attorno al Bit e il pulsante OK.
    # La creazione del Bit è la stessa tavola senza l'ultima fila (quella dei cosmetici).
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
    # (l'onda sotto il Bit diventa un'immagine a parte: il firmware la fa scorrere mentre si suona)
    44: "sessione_libero", 45: "sessione_tempo_0", 52: "sessione_tempo_1",
    38: "negozio",
    39: "acquisto", 50: "acquisto_no", 51: "acquisto_si",
    # Livelli: percorso a tre caselle per pagina, in due disegni che si alternano (301-304 e 305-308).
    # I numeri delle caselle si tolgono: li scrive il firmware, così il percorso continua oltre il 6.
    **{301 + i: f"livelli_{i}" for i in range(8)},
    # Sottopagine delle impostazioni: tre livelli di luce e di volume
    55: "luce_0", 552: "luce_1", 553: "luce_2",
    554: "suono_0", 555: "suono_1", 556: "suono_2",
}

# Tavole da ripulire prima di disegnarle, perché il firmware ridisegna quella parte:
# "testo" = tutti i testi, "accessori" = gli oggetti del negozio
CLEAN = {38: "accessori", 39: "testo", 50: "testo", 51: "testo", **{301 + i: "testo" for i in range(8)}}

# File con poche schermate senza nome: nomi nell'ordine di lettura (dall'alto in basso, da sinistra a destra).
ORDERED = {"tavola disegno 11 corretta.svg": ["info_2"], "prima costruzione.svg": ["colore"],
           "batteria.svg": ["batteria"]}

ANIM_SVG = ASSETS / "animazione bit.svg"
BIT_CANVAS = (170, 190)  # ogni fotogramma del Bit, appoggiato in basso e centrato
BIT_CELL = 5             # lato di un "pixel" del Bit nelle tavole

# Accessori del negozio, nell'ordine delle file della tavola 38 (dall'alto), poi quelli disegnati qui.
# dove: "occhi" (centrato sugli occhi), "bocca" (parte dalla bocca), "testa" (appoggiato sulla testa);
# dx, dy: spostamento in pixel del Bit (dy positivo = più in basso); livello: livello che lo sblocca.
ACCESSORI = [
    # nome,       etichetta,          prezzo, livello, dove,   dx, dy
    ("occhiali", "occhiali da sole",  50,  0, "occhi",  0, 0),
    ("fiocco",   "fiocco rosa",       50,  0, "testa",  4, 3),
    ("squalo",   "squalo",            50,  0, "testa",  0, 4),
    ("canna",    "canna",             50, 10, "bocca",  1, 0),
    ("corona",   "corona",            50, 20, "testa",  0, 2),
    ("cresta",   "cresta punk",       50, 30, "testa",  0, 2),
]
# Disegni degli accessori in più: un carattere per pixel del Bit ("." = trasparente)
ACCESSORI_EXTRA = {
    "canna": [
        "...........s..",
        "..........s...",
        "...........s..",
        "kkkkkkkkkkkk..",
        "kwwwwwwwwwwrok",
        "kkkkkkkkkkkk..",
    ],
    "corona": [
        "k.....k.....k",
        "kk...kyk...kk",
        "kyk.kyyyk.kyk",
        "kyykyyryykyyk",
        "kyyyyyyyyyyyk",
        "kybyyyryyybyk",
        "kyyyyyyyyyyyk",
        "kkkkkkkkkkkkk",
    ],
    "cresta": [
        "..k...k...k..",
        ".kpk.kpk.kpk.",
        ".kpk.kpk.kpk.",
        "kppkkpppkkppk",
        "kpppppppppppk",
        "kpppppppppppk",
        ".kkkkkkkkkkk.",
    ],
}
PALETTE = {"k": (24, 20, 22), "w": (240, 240, 236), "r": (220, 40, 30), "o": (255, 150, 0), "s": (150, 150, 150),
           "y": (250, 200, 30), "b": (60, 120, 230), "p": (240, 60, 170)}
SHOP_EXTRA_CELL = 8  # nel negozio gli accessori disegnati qui hanno pixel da 8, come quelli della tavola 38
# Espressioni: viso del Bit nelle tavole dell'accordatore (le usa solo l'accordatore)
ESPRESSIONI = {"felice": "accorda_verde", "arrabbiato": "accorda_rosso", "triste": "accorda_giallo"}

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
    "sessione_tempo_1": "sessione_tempo_0",
    "acquisto_no": "acquisto", "acquisto_si": "acquisto",
    **{f"livelli_{i}": "livelli_0" for i in range(1, 4)},
    **{f"livelli_{i}": "livelli_4" for i in range(5, 8)},
}
ANIMATED = re.compile(r"(accorda|sessione|livelli)_")
# Differenza minima per i fotogrammi animati; il metronomo cambia solo la sfumatura (arancione/marrone)
ANIM_THRESHOLD = {"sessione_tempo_1": 30}

# Schermate con il contatore dei punti (icona moneta + "001"): il numero si cancella e lo scrive il firmware.
HUD_SCREENS = ["sessione_libero", "sessione_tempo_0", "sessione_tempo_1", "negozio"]
# Schermate della pratica con l'onda sonora sotto il Bit (le varianti in cui cancellarla)
WAVES = {"libero": ["sessione_libero"], "tempo": ["sessione_tempo_0", "sessione_tempo_1"]}
# Font e dimensione del contatore nelle tavole (testo "001", 36.169 px scalato di 1.153846)
HUD_FONT = ("8-bit-Arcade-In-Medium", 36.169 * 1.153846)

# Colori del Bit: palette della brand identity (brandidentity.pdf, pagina 138, "Palette colori BIT")
BIT_COLORS = [0xFF8921, 0x6A00FF, 0xFF00FF, 0xFF0000, 0x0000FF, 0x00FFFF, 0x00FF00]

# Schermate in cui il designer ha disegnato il Bit: lì il firmware mette quello personalizzato.
# Per ognuna: (schermata da cui misurarlo, schermate da cui cancellarlo)
BIT_SPOTS = {
    "home": ("home", ["home"]),
    "accorda": ("accorda_rosso", ["accorda_rosso", "accorda_verde", "accorda_giallo"]),
    "sessione_libero": ("sessione_libero", ["sessione_libero"]),
    "sessione_tempo": ("sessione_tempo_0", ["sessione_tempo_0", "sessione_tempo_1"]),
}

# Zona in cui cercare il pulsante premuto, quando la variante cambia anche altrove
PATCH_AREA = {"cosmetici_ok": (0, 330, D, D),
              # le icone del menu sono immagini a parte (saltellano): conta solo il pulsante
              **{f"menu_{n}_premuto": (0, 300, D, D) for n in ("pratica", "accorda", "livelli", "negozio", "cosmetici")}}
MENU_ICONS = ["pratica", "accorda", "livelli", "negozio", "cosmetici"]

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


def render_text(svg_text: str, w: int, h: int, fonts: Path, tmp: Path, name: str, bg="#fff") -> Image.Image:
    url = fonts.resolve().as_uri()
    css = "".join(f"@font-face{{font-family:'{n}';src:url('{url}/{f}')}}" for n, f in FONT_FACES)
    css += f"html,body{{margin:0;background:{bg}}}svg{{display:block}}"
    return screenshot(f"<!doctype html><meta charset=utf-8><style>{css}</style>{svg_text}", w, h, tmp, name)


def render(svg: Path, fonts: Path, tmp: Path, bg="#fff") -> Image.Image:
    w, h = svg_size(svg)
    return render_text(inline_svg(svg), w, h, fonts, tmp, svg.stem.replace(" ", "_"), bg)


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


def bit_frame(img: Image.Image):
    """Fotogramma del Bit -> (maschera del corpo senza viso, rettangolo degli occhi, rettangolo della bocca, immagine).
    Il corpo è di un solo colore: l'opacità della maschera è quanto il pixel somiglia a quel colore.
    Il viso sono le zone scure chiuse dentro il corpo (lo sfondo scuro tocca invece il bordo)."""
    img = img.convert("RGB")
    w, h = img.size
    body = max(img.getcolors(1 << 16), key=lambda c: c[0] if max(c[1]) > 100 else 0)[1]
    mask = Image.new("L", img.size)
    # Netta (0 o 255): i bordi sfumati vengono solo dagli spostamenti di frazioni di pixel del disegno,
    # e così i fotogrammi con la stessa sagoma diventano identici e si salvano una volta sola
    mask.putdata([255 if p[0] * 2 > body[0] else 0 for p in img.getdata()])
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




SVG_NS = "http://www.w3.org/2000/svg"
ET.register_namespace("", SVG_NS)
ET.register_namespace("xlink", "http://www.w3.org/1999/xlink")
ET.register_namespace("affinity", "https://www.affinity.studio/")
ORANGE = "rgb(244,129,0)"


def board_element(root, board):
    return next(e for e in root.iter() if e.get("id") == f"Tavola-da-disegno{board}")


def fills(el):
    """Colori di riempimento usati dentro el (rettangoli e tracciati senza stile sono neri)."""
    out = set()
    for x in el.iter():
        if x.tag in (f"{{{SVG_NS}}}rect", f"{{{SVG_NS}}}path"):
            m = re.search(r"fill:([^;]+)", x.get("style") or "")
            out.add(m.group(1) if m else "black")
    return out - {"none"}


def shop_item_elements(board):
    """Gli accessori della tavola 38: i gruppi accanto alle fasce arancioni che hanno altri colori."""
    host = max((g for g in board.iter(f"{{{SVG_NS}}}g") if len(list(g)) < 12),
               key=lambda g: sum(1 for c in g if c.tag == f"{{{SVG_NS}}}g"))
    return [c for c in host if fills(c) - {ORANGE}]


def hidden_elements(root):
    """Elementi da nascondere nelle tavole di CLEAN."""
    out = []
    for board, what in CLEAN.items():
        el = board_element(root, board)
        if what == "testo":
            out += list(el.iter(f"{{{SVG_NS}}}text"))
        else:
            out += shop_item_elements(el)
    return out


def svg_text(root, viewbox=None) -> str:
    root = copy.deepcopy(root)
    vb = viewbox or [float(v) for v in root.get("viewBox").split()]
    root.set("viewBox", " ".join(str(v) for v in vb))
    root.set("width", str(round(vb[2])))
    root.set("height", str(round(vb[3])))
    return ET.tostring(root, encoding="unicode")


def accumulated(root, el):
    """Trasformazione da el (escluso) alla radice."""
    parent = {c: p for p in root.iter() for c in p}
    chain = []
    p = parent.get(el)
    while p is not None:
        chain.append(p)
        p = parent.get(p)
    m = [1, 0, 0, 1, 0, 0]
    for a in reversed(chain):
        m = mul(m, parse_transform(a.get("transform")))
    return m


def text_px(root, board):
    """Dimensione in pixel del primo testo della tavola (font-size per la scala della trasformazione)."""
    el = next(board_element(root, board).iter(f"{{{SVG_NS}}}text"))
    m = mul(accumulated(root, el), parse_transform(el.get("transform")))
    size = float(re.search(r"font-size:([\d.]+)px", el.get("style")).group(1))
    return size * abs(m[0] * m[3] - m[1] * m[2]) ** 0.5


def render_alone(root, el, center, fonts, tmp, name):
    """Disegna solo el, nella sua posizione dentro la tavola: immagine RGBA 466x466.
    Due rendering, su nero e su bianco: la differenza dà la trasparenza."""
    g = ET.Element(f"{{{SVG_NS}}}g", {"transform": "matrix(%s)" % ",".join(map(str, accumulated(root, el)))})
    g.append(copy.deepcopy(el))
    svg = ET.Element(f"{{{SVG_NS}}}svg", {"viewBox": f"{center[0] - R} {center[1] - R} {D} {D}", "width": str(D),
                                          "height": str(D), "style": root.get("style")})
    svg.append(g)
    text = ET.tostring(svg, encoding="unicode")
    black = render_text(text, D, D, fonts, tmp, name + "_n", "#000")
    white = render_text(text, D, D, fonts, tmp, name + "_b", "#fff")
    # Colore non premoltiplicato: le lenti degli occhiali, per esempio, sono semitrasparenti
    out = Image.new("RGBA", (D, D))
    data = []
    for bp, wp in zip(black.getdata(), white.getdata()):
        a = 255 - min(255, max(wp[k] - bp[k] for k in range(3)))
        data.append(tuple(min(255, v * 255 // a) for v in bp) + (a,) if a else (0, 0, 0, 0))
    out.putdata(data)
    return out


def pixel_grid(img: Image.Image):
    """Pixel art disegnata a celle (anche non quadrate) -> un pixel per cella.
    Cerca il numero di celle per cui ingrandendo di nuovo si ottiene l'immagine più simile."""
    w, h = img.size
    best = None
    for nx in range(max(1, w // 14), w // 5 + 2):
        for ny in range(max(1, h // 14), h // 5 + 2):
            small = img.resize((nx, ny), Image.NEAREST)
            diff = ImageChops.difference(small.resize((w, h), Image.NEAREST), img)
            err = sum(ImageStat.Stat(diff).mean)
            if best is None or err < best[0] - 0.3:
                best = (err, small)
    return best[1]


def ascii_art(rows):
    img = Image.new("RGBA", (len(rows[0]), len(rows)))
    for y, row in enumerate(rows):
        for x, ch in enumerate(row):
            if ch != ".":
                img.putpixel((x, y), PALETTE[ch] + (255,))
    return img


def cells(img: Image.Image, cell: float):
    return img.resize((max(1, round(img.width * cell)), max(1, round(img.height * cell))), Image.NEAREST)


def dark_part(img: Image.Image, test):
    """Pixel che soddisfano test -> immagine RGBA quasi nera ritagliata, e il suo rettangolo."""
    mask = Image.new("L", img.size)
    mask.putdata([255 if test(p) else 0 for p in img.getdata()])
    box = mask.getbbox()
    part = Image.new("RGBA", img.size, NEAR_BLACK + (0,))
    part.putalpha(mask)
    return part.crop(box), box


def face_inside(screen: Image.Image, is_body):
    """Viso del Bit disegnato in una tavola: le zone non arancioni chiuse dentro il corpo."""
    body = max(regions(screen, is_body), key=len)
    x0, y0, x1, y1 = bbox(body)
    crop = screen.crop((x0, y0, x1, y1))
    w, h = crop.size
    inside = Image.new("L", crop.size)
    for pts in regions(crop, lambda p: not is_body(p)):
        bx0, by0, bx1, by1 = bbox(pts)
        if bx0 > 0 and by0 > 0 and bx1 < w and by1 < h:
            for p in pts:
                inside.putpixel(p, 255)
    box = inside.getbbox()
    part = Image.new("RGBA", crop.size, NEAR_BLACK + (0,))
    part.putalpha(inside)
    return part.crop(box), (x0 + box[0], y0 + box[1])


def bit_frames_from_animation(fonts: Path, tmp: Path):
    """I dodici fotogrammi di "animazione bit.svg", ognuno su una tela BIT_CANVAS (in basso, centrato)."""
    sheet = render(ANIM_SVG, fonts, tmp, bg="#000")
    w, h = sheet.size
    px = sheet.load()
    cols = [any(max(px[x, y]) > 60 for y in range(h)) for x in range(w)]
    runs, start = [], None
    for x, c in enumerate(cols + [False]):
        if c and start is None:
            start = x
        elif not c and start is not None:
            runs.append((start, x))
            start = None
    frames = []
    cw, ch = BIT_CANVAS
    for a, b in runs:
        crop = sheet.crop((a, 0, b, h))
        crop = crop.crop(crop.point(lambda v: 255 if v > 60 else 0).getbbox())
        canvas = Image.new("RGB", BIT_CANVAS)
        canvas.paste(crop, ((cw - crop.width) // 2, ch - crop.height))
        frames.append(canvas)
    if len(frames) != 12:
        raise SystemExit(f"animazione bit.svg: {len(frames)} fotogrammi invece di 12")
    return frames


def render_glyphs(fonts: Path, tmp: Path, family: str, size: float, name: str):
    """Cifre 0-9 in un font del designer, come maschere A8 (il firmware le colora).
    Restituisce (maschere, passo tra una cifra e l'altra)."""
    url = fonts.resolve().as_uri()
    css = "".join(f"@font-face{{font-family:'{n}';src:url('{url}/{f}')}}" for n, f in FONT_FACES)
    cell = int(size * 1.6) + 10
    css += (f"html,body{{margin:0;background:#000}}div{{position:absolute;top:10px;font-family:'{family}';"
            f"font-size:{size}px;color:#fff;line-height:1;white-space:pre}}")
    texts = [str(d) for d in range(10)] + ["00"]
    html = "".join(f"<div style='left:{10 + i * cell}px'>{t}</div>" for i, t in enumerate(texts))
    sheet = screenshot(f"<!doctype html><meta charset=utf-8><style>{css}</style>{html}",
                       20 + len(texts) * cell, cell + 20, tmp, name)
    boxes = []
    for i in range(len(texts)):
        crop = sheet.crop((10 + i * cell - 4, 0, 10 + (i + 1) * cell - 4, cell + 20))
        b = crop.convert("L").point(lambda v: 255 if v > 60 else 0).getbbox()
        boxes.append((crop, b))
    # Stessa fascia verticale per tutte le cifre, così stanno allineate
    top = min(b[1] for _, b in boxes[:10])
    bottom = max(b[3] for _, b in boxes[:10])
    digits = [crop.crop((b[0], top, b[2], bottom)).convert("L") for crop, b in boxes[:10]]
    w00 = boxes[10][1][2] - boxes[10][1][0]
    return digits, w00 - digits[0].width


def slider_parts(img: Image.Image):
    """Slider in fondo alle sottopagine Luce/Suono: (rettangolo dello slider, rettangolo del cursore).
    Il cursore è la parte che sporge sopra la barra."""
    track = max(components(img, lambda p: max(p) > 60, join=2), key=lambda b: b[2] - b[0])
    x0, y0, x1, y1 = track
    px = img.load()
    knob_cols = [x for x in range(x0, x1) if max(px[x, y0]) > 60 or max(px[x, y0 + 1]) > 60]
    return track, (min(knob_cols), y0, max(knob_cols) + 1, y1)


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--fonts", type=Path, default=ASSETS / "fonts", help="cartella con i font del designer")
    args = ap.parse_args()

    tmp = Path(tempfile.mkdtemp(prefix="bit_svg_"))
    svg = ASSETS / "interfacce.svg"
    root = ET.parse(svg).getroot()
    centers = dict(screen_centers(svg))
    sheet = render(svg, args.fonts, tmp)
    # Seconda versione delle tavole senza le parti che ridisegna il firmware (testi, accessori)
    clean_root = copy.deepcopy(root)
    for el in hidden_elements(clean_root):
        el.set("style", (el.get("style") or "") + ";display:none")
    clean_sheet = render_text(svg_text(clean_root), *svg_size(svg), args.fonts, tmp, "pulite")

    screens, originals = {}, {}
    for board, name in NAMES.items():
        if board not in centers:
            raise SystemExit(f"tavola {board} ({name}) non trovata in interfacce.svg")
        screens[name] = cut(clean_sheet if board in CLEAN else sheet, *centers[board])
        if board in CLEAN:
            originals[name] = mark_details(cut(sheet, *centers[board]))
    for file, names in ORDERED.items():
        path = ASSETS / file
        found = sorted((c for _, c in screen_centers(path)), key=lambda c: (round(c[1] / 100), c[0]))
        if len(found) != len(names):
            raise SystemExit(f"{file}: {len(found)} schermate invece di {len(names)}")
        other = render(path, args.fonts, tmp)
        for name, c in zip(names, found):
            screens[name] = cut(other, *c)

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
    hud_family, hud_size = HUD_FONT
    digits, digit_advance = render_glyphs(args.fonts, tmp, hud_family, hud_size, "cifre")

    # Onda sonora delle sessioni: il gruppo largo sotto il Bit. Diventa una "piastrella" che si ripete
    # (dalla prima all'ultima colonna in cui la linea di base è piena: le estremità sono piatte), la
    # linea piatta della stessa larghezza e le due estremità smussate, che restano ferme ai lati.
    waves = {}
    for kind, names in WAVES.items():
        img = screens[names[0]]
        box = max((b for b in components(img, lambda p: max(p) > 40, join=6) if b[1] > 240),
                  key=lambda b: b[2] - b[0])
        strip = img.crop(box)
        sw, sh = strip.size
        px = strip.load()
        lit = lambda x, y: max(px[x, y]) > 40
        mid = 2 * BIT_CELL * 2  # una colonna dentro il primo tratto piatto
        base_rows = [y for y in range(sh) if lit(mid, y)]
        y0, y1 = base_rows[0], base_rows[-1] + 1
        full = [x for x in range(sw) if all(lit(x, y) for y in range(y0, y1))]
        cell = round(sh / pixel_grid(strip.convert("RGBA")).height)
        a = full[0]
        b = a + (full[-1] + 1 - a) // cell * cell  # piastrella larga un numero intero di pixel del disegno
        tile = strip.crop((a, 0, b, sh))
        flat = Image.new("RGB", (b - a, y1 - y0))
        for x in range(b - a):
            for y in range(y1 - y0):
                flat.putpixel((x, y), px[a, y0 + y])
        waves[kind] = dict(x=box[0] + a, y=box[1], w=b - a, h=sh, flat_y=y0, cell=cell)
        save_wave = [(f"onda_{kind}", tile, None), (f"onda_piatta_{kind}", flat, None),
                     (f"onda_sx_{kind}", strip.crop((0, 0, a, sh)), (box[0], box[1])),
                     (f"onda_dx_{kind}", strip.crop((b, 0, sw, sh)), (box[0] + b, box[1]))]
        waves[kind]["images"] = save_wave
        for name in names:
            ImageDraw.Draw(screens[name]).rectangle((box[0] - 1, box[1] - 1, box[2], box[3]), fill=0)

    # Bit disegnato nelle schermate: il gruppo arancione con più pixel (la forma d'onda è più sottile)
    def is_body(p):
        return p[0] > 200 and 100 < p[1] < 170 and p[2] < 80

    # Espressioni (prima di cancellare il Bit dalle tavole dell'accordatore)
    expressions = {name: face_inside(screens[src], is_body) for name, src in ESPRESSIONI.items()}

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
    extra = []    # immagini senza posizione fissa (Bit, occhi, bocche, cifre, accessori)

    def save_extra(name, img):
        img.save(OUT / f"{name}.png")
        extra.append(name)

    for d, mask in enumerate(digits):
        save_extra(f"cifra_{d}_a8", mask)
    for kind, wave in waves.items():
        for name, img, pos in wave["images"]:
            img.save(OUT / f"{name}.png")
            if pos:
                layout[name] = pos
            else:
                extra.append(name)

    def save(name, img, box):
        img.crop(box).save(OUT / f"{name}.png")
        layout[name] = box[:2]

    # Creazione (prima costruzione.svg) e Cosmetici: si toglie il Bit disegnato (il firmware mette quello
    # animato). Restano frecce e pulsante OK: le frecce sono tutte uguali, quindi si salvano una freccia
    # a sinistra e una a destra e la loro posizione; la tavola diventa solo il pulsante OK.
    def bit_and_arrows(name, count):
        drawn = max(components(screens[name], lambda p: max(p) > 40), key=area)
        ImageDraw.Draw(screens[name]).rectangle((drawn[0], drawn[1], drawn[2] - 1, drawn[3] - 1), fill=0)
        found = sorted((b for b in components(screens[name], lambda p: max(p) > 40, join=8)
                        if b[2] - b[0] <= 40 and b[3] - b[1] <= 60), key=lambda b: (b[1], b[0]))
        if len(found) != count:
            raise SystemExit(f"{name}: {len(found)} frecce invece di {count}")
        return drawn, found

    drawn_colore, arrows = bit_and_arrows("colore", 8)
    drawn, arrows_cosmetici = bit_and_arrows("cosmetici", 10)
    save_extra("freccia_sx", screens["cosmetici"].crop(arrows_cosmetici[0]))
    save_extra("freccia_dx", screens["cosmetici"].crop(arrows_cosmetici[1]))
    for name, found in (("colore", arrows), ("cosmetici", arrows_cosmetici)):
        for b in found:
            ImageDraw.Draw(screens[name]).rectangle((b[0] - 2, b[1] - 2, b[2] + 1, b[3] + 1), fill=0)
    ok_boxes = {n: screens[n].getbbox() for n in ("colore", "cosmetici")}
    ok_shift = (ok_boxes["colore"][0] - ok_boxes["cosmetici"][0], ok_boxes["colore"][1] - ok_boxes["cosmetici"][1])

    # Pulsante vuoto (normale e premuto) per i pulsanti con il testo scritto dal firmware: l'OK senza "OK"
    ok = even_box(ok_boxes["cosmetici"])
    button = screens["cosmetici"].crop(ok)
    frame = max(components(button, lambda p: max(p) > 40), key=area)
    for b in components(button, lambda p: max(p) > 40):
        if b != frame:
            ImageDraw.Draw(button).rectangle((b[0], b[1], b[2] - 1, b[3] - 1), fill=0)
    pressed = screens["cosmetici_ok"].crop(ok)
    bw, bh = pressed.size
    letters = [bbox(pts) for pts in regions(pressed, lambda p: max(p) < 100)]
    letters = [b for b in letters if b[0] > 4 and b[1] > 4 and b[2] < bw - 4 and b[3] < bh - 4]  # non il nero attorno
    lx0, ly0 = min(b[0] for b in letters) - 3, min(b[1] for b in letters) - 3
    lx1, ly1 = max(b[2] for b in letters) + 2, max(b[3] for b in letters) + 2
    ImageDraw.Draw(pressed).rectangle((lx0, ly0, lx1, ly1), fill=(244, 129, 0))
    save_extra("pulsante", button)
    save_extra("pulsante_premuto", pressed)

    # Bit animato: maschere senza viso, appoggiate in basso e centrate dove stava il Bit della tavola
    frames = [bit_frame(f) for f in bit_frames_from_animation(args.fonts, tmp)]
    fw, fh = frames[0][0].size
    layout["bit"] = (((drawn[0] + drawn[2]) // 2 - fw // 2) & ~1, (drawn[3] - fh) & ~1)
    bit_colore = (((drawn_colore[0] + drawn_colore[2]) // 2 - fw // 2) & ~1, (drawn_colore[3] - fh) & ~1)
    anchors, heads = [], []
    # Sagome diverse del corpo (molti fotogrammi hanno la stessa): frame_mask[i] = sagoma del fotogramma i
    masks, frame_mask = [], []
    for mask, *_rest in frames:
        k = next((j for j, m in enumerate(masks) if m.size == mask.size and m.tobytes() == mask.tobytes()), None)
        if k is None:
            masks.append(mask)
            k = len(masks) - 1
            save_extra(f"bit_{k}_a8", mask)
        frame_mask.append(k)
    for i, (mask, eyes_box, mouth_box, _) in enumerate(frames):
        ex, ey = (eyes_box[0] + eyes_box[2]) // 2, (eyes_box[1] + eyes_box[3]) // 2
        anchors.append(((ex, ey), ((mouth_box[0] + mouth_box[2]) // 2, (mouth_box[1] + mouth_box[3]) // 2)))
        heads.append((ex, next(y for y in range(fh) if mask.getpixel((ex, y)) > 128)))

    # Palpebre: i fotogrammi in cui gli occhi hanno una forma diversa dal primo (il Bit sbatte le palpebre)
    def eyes_shape(i):
        img, box = frames[i][3], frames[i][1]
        return dark_part(img.crop(box), lambda p: max(p) < 100)[0]

    blinks, blink_of = [], []
    first = eyes_shape(0)
    for i in range(len(frames)):
        shape = eyes_shape(i)
        same = shape.size == first.size and list(shape.getdata()) == list(first.getdata())
        if same or abs(shape.height - first.height) <= 2 and shape.height > 6:
            blink_of.append(0)
            continue
        k = next((j for j, b in enumerate(blinks) if b.size == shape.size and list(b.getdata()) == list(shape.getdata())),
                 None)
        if k is None:
            blinks.append(shape)
            k = len(blinks) - 1
        blink_of.append(k + 1)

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

    def scaled(img, k):
        return img.resize((max(1, round(img.width * size_scales[k])), max(1, round(img.height * size_scales[k]))),
                          Image.NEAREST)

    def sized(name, img):
        """Salva l'immagine per ogni dimensione del Bit: nome, nome_s1, nome_s2..."""
        for k in range(len(size_scales)):
            save_extra(name if k == 0 else f"{name}_s{k}", img if k == 0 else scaled(img, k))

    for _, name, part in eyes + mouths:
        sized(name, part)
    for k in range(1, len(size_scales)):
        for i, mask in enumerate(masks):
            save_extra(f"bit_{i}_s{k}_a8", scaled(mask, k))
    default_eyes = next((i for i, (_, _, p) in enumerate(eyes) if same_shape(p, face_eyes)), 0)
    default_mouth = next((i for i, (_, _, p) in enumerate(mouths) if same_shape(p, face_mouth)), 0)

    # Palpebre chiuse ed espressioni
    for i, b in enumerate(blinks):
        sized(f"palpebre_{i + 1}", b)
    spot_accorda = spots["accorda"]
    expr_pos = {}
    for name, (part, (x, y)) in expressions.items():
        sized(f"faccia_{name}", part)
        # posizione rispetto al Bit della tavola, cioè al primo fotogramma
        expr_pos[name] = (x - spot_accorda[0], y - spot_accorda[1])

    # Accessori: quelli della tavola 38 (disegnati da soli, ricostruendo la griglia dei pixel) e quelli in più
    shop_board = board_element(root, 38)
    alone = [render_alone(root, el, centers[38], args.fonts, tmp, f"acc{i}")
             for i, el in enumerate(shop_item_elements(shop_board))]
    alone.sort(key=lambda im: im.getbbox()[1])
    shop_slots = []
    items = {}
    for (name, *_rest), img in zip(ACCESSORI, alone):
        a = img.getchannel("A").point(lambda v: 255 if v > 200 else v if v > 40 else 0)
        box = a.getbbox()
        img.putalpha(a)
        crop = img.crop(box)
        logical = pixel_grid(crop)
        items[name] = (logical, logical.resize(crop.size, Image.NEAREST))  # nel negozio: come nella tavola
        shop_slots.append(((box[0] + box[2]) // 2, (box[1] + box[3]) // 2))
    if len(shop_slots) != 3:
        raise SystemExit(f"negozio: {len(shop_slots)} accessori invece di 3")
    for name, rows in ACCESSORI_EXTRA.items():
        art = ascii_art(rows)
        items[name] = (art, cells(art, SHOP_EXTRA_CELL))
    item_offsets = {}
    for name, label, price, level, where, dx, dy in ACCESSORI:
        logical, shop = items[name]
        save_extra(f"acc_{name}_negozio", shop)
        bit_img = cells(logical, BIT_CELL)
        sized(f"acc_{name}", bit_img)
        w, h = bit_img.size
        ox, oy = {"occhi": (-w // 2, -h // 2), "bocca": (0, -h // 2), "testa": (-w // 2, -h)}[where]
        item_offsets[name] = (ox + dx * BIT_CELL, oy + dy * BIT_CELL)

    # Livelli: posizione dei numeri delle caselle (differenza tra la tavola con e senza testi)
    level_slots = {}
    for name in ("livelli_0", "livelli_4"):
        diff = ImageChops.difference(originals[name], screens[name]).convert("L").point(lambda v: 255 if v > 60 else 0)
        boxes = sorted(components(diff, lambda v: v > 0, join=6), key=lambda b: -b[1])  # dal basso: casella 1, 2, 3
        if len(boxes) != 3:
            raise SystemExit(f"{name}: {len(boxes)} numeri invece di 3")
        level_slots[name] = [((b[0] + b[2]) // 2, (b[1] + b[3]) // 2) for b in boxes]
    level_px = text_px(root, 301)
    num_in, num_in_adv = render_glyphs(args.fonts, tmp, "8-bit-Arcade-In-Medium", level_px, "num_in")
    num_out, num_out_adv = render_glyphs(args.fonts, tmp, "8-bit-Arcade-Out-Medium", level_px, "num_out")
    for d in range(10):
        save_extra(f"num_vuoto_{d}_a8", num_in[d])
        save_extra(f"num_pieno_{d}_a8", num_out[d])

    # Dove scrivere livello e punti mancanti: il quarto di schermo più vuoto di ogni disegno
    def emptiest_quarter(img):
        quarters = [(x, y) for y in (R - 105, R + 105) for x in (R - 105, R + 105)]
        return min(quarters, key=lambda c: sum(ImageStat.Stat(img.crop((c[0] - 70, c[1] - 50, c[0] + 70, c[1] + 50))
                                                              .convert("L")).sum))
    level_text = {n: emptiest_quarter(screens[n]) for n in ("livelli_0", "livelli_4")}

    # Finestra di dialogo (tavola 39 senza testo): zona del testo e riquadro senza pulsanti
    dialog_font_px = text_px(root, 39)
    diff = ImageChops.difference(originals["acquisto"], screens["acquisto"]).convert("L").point(
        lambda v: 255 if v > 60 else 0)
    dialog_text = diff.getbbox()

    # Luce e Suono: icona per livello, slider fatto di tre pezzi (barra vuota, barra piena, cursore)
    slider = {}
    for kind in ("luce", "suono"):
        for i in range(3):
            img = screens.pop(f"{kind}_{i}")
            track, knob = slider_parts(img)
            icon = img.copy()
            ImageDraw.Draw(icon).rectangle((0, track[1] - 6, D, D), fill=0)
            save(f"{kind}_icona_{i}", icon, even_box(icon.getbbox()))
            if kind == "luce":
                if i == 0:
                    save("slider_vuoto", img, even_box(track))
                    knob_min = knob[0]
                elif i == 1:
                    save("slider_cursore", img, even_box(knob))
                else:
                    save("slider_pieno", img, even_box(track))
                    knob_max = knob[0]
            slider[f"{kind}_y"] = even_box(track)[1]

    # Batteria (batteria.svg, sopra le impostazioni): icona piena a quadretti con il polo a sinistra e la
    # percentuale a destra. La batteria vuota è il contorno di un quadretto; il firmware ci mette dentro
    # la parte piena, a colonne, dal lato opposto al polo. La percentuale la scrive il firmware.
    batt_img = screens.pop("batteria")
    top = [b for b in components(batt_img, lambda p: max(p) > 40, join=3) if b[3] < 85]
    icon_box = min(top, key=lambda b: b[0])
    text_boxes = [b for b in top if b[0] > icon_box[2]]
    batt_text = (min(b[0] for b in text_boxes), min(b[1] for b in text_boxes),
                 max(b[2] for b in text_boxes), max(b[3] for b in text_boxes))
    full_icon = batt_img.crop(icon_box)
    batt_cell = round(full_icon.height / pixel_grid(full_icon.convert("RGBA")).height)
    x0, y0, x1, y1 = icon_box
    batt_inner = (x0 + 2 * batt_cell, y0 + batt_cell, x1 - batt_cell, y1 - batt_cell)  # dentro il contorno
    empty_icon = batt_img.copy()
    ImageDraw.Draw(empty_icon).rectangle((batt_inner[0], batt_inner[1], batt_inner[2] - 1, batt_inner[3] - 1), fill=0)
    save("batteria_piena", batt_img, icon_box)
    save("batteria_vuota", empty_icon, icon_box)

    # Negozio: una fila per ogni freccia a sinistra
    shop_arrows = [b for b in components(screens["negozio"], lambda p: max(p) > 40, join=8) if b[2] < D // 2 - 40]
    rects["shop_rows"] = sorted((0, b[1] - 20, D, b[3] + 20) for b in shop_arrows if 40 <= b[3] - b[1] < 60)

    # Voci del menu: l'icona diventa un'immagine a parte, così il firmware la fa saltare;
    # il salto è di un "pixel" del disegno dell'icona
    icon_cells = []
    for item in MENU_ICONS:
        img = screens[f"menu_{item}"]
        button = max(components(img, lambda p: max(p) > 40, join=3), key=lambda b: b[3])
        icon = img.copy()
        ImageDraw.Draw(icon).rectangle((0, button[1] - 4, D, D), fill=0)
        box = even_box(icon.getbbox())
        save(f"icona_{item}", icon, box)
        crop = icon.crop(box).convert("RGBA")
        icon_cells.append(round(crop.height / pixel_grid(crop).height))
        ImageDraw.Draw(img).rectangle((0, 0, D, button[1] - 4), fill=0)
    icon_bob = max(set(icon_cells), key=icon_cells.count)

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

    def c_imgs(base):
        return ", ".join(f"&img_{base}{'' if k == 0 else f'_s{k}'}" for k in range(len(size_scales)))

    def c_point(p, k=0):
        return f"{{{round(p[0] * size_scales[k])}, {round(p[1] * size_scales[k])}}}"

    lines = ["// Generato da tools/estrai_interfacce.py a partire dalle tavole del designer - non modificare a mano.",
             "#pragma once", "", "typedef struct {", "    int x, y, w, h;", "} round_rect_t;", "",
             "typedef struct {", "    int x, y;", "} round_point_t;", ""]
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
    lines.append("#define ARROWS_INIT {" + ", ".join(c_rect(b) for b in arrows) + "}")
    lines.append(f"#define ARROW_COSMETICI_COUNT {len(arrows_cosmetici)}")
    lines.append(f"// Il pulsante OK della creazione è spostato così rispetto a quello dei Cosmetici")
    lines.append(f"#define COLORE_OK_SHIFT {ok_shift[0]}, {ok_shift[1]}")
    lines.append("#define ARROWS_COSMETICI_INIT {" + ", ".join(c_rect(b) for b in arrows_cosmetici) + "}")
    lines.append("")
    lines.append("// Bit animato: fotogrammi (maschere A8 colorate dal firmware), occhi e bocche, in più dimensioni")
    lines.append("// (0 = personalizzazione, le altre per le schermate in cui il designer ha disegnato il Bit).")
    lines.append("// face: centro degli occhi (x, y) e della bocca (w, h) in ogni fotogramma, dal suo angolo in alto a sinistra")
    lines.append("// head: punto più alto della testa sopra gli occhi; blink: palpebre del fotogramma (0 = occhi aperti)")
    lines.append(f"#define BIT_FRAME_COUNT {len(frames)}")
    lines.append(f"#define EYES_COUNT {len(eyes)}")
    lines.append(f"#define MOUTH_COUNT {len(mouths)}")
    lines.append(f"#define BLINK_COUNT {len(blinks)}")
    lines.append(f"#define BIT_SIZE_COUNT {len(size_scales)}")
    lines.append("#define BIT_COLOR_LIST {" + ", ".join(f"0x{c:06X}" for c in BIT_COLORS) + "}")
    lines.append("#define BIT_BLINK_INIT {" + ", ".join(map(str, blink_of)) + "}")
    lines.append("#define BIT_SIZES_INIT { \\")
    for k, sc in enumerate(size_scales):
        suf = "" if k == 0 else f"_s{k}"
        fr = ", ".join(f"&img_bit_{frame_mask[i]}{suf}_a8" for i in range(len(frames)))
        ey = ", ".join(f"&img_{n}{suf}" for _, n, _ in eyes)
        mo = ", ".join(f"&img_{n}{suf}" for _, n, _ in mouths)
        bl = ", ".join(f"&img_palpebre_{i + 1}{suf}" for i in range(len(blinks))) or "NULL"
        fa = ", ".join(f"{{{round(e[0] * sc)}, {round(e[1] * sc)}, {round(m[0] * sc)}, {round(m[1] * sc)}}}"
                       for e, m in anchors)
        he = ", ".join(c_point(p, k) for p in heads)
        lines.append(f"    {{{{{fr}}}, {{{ey}}}, {{{mo}}}, {{{bl}}}, {{{fa}}}, {{{he}}}}}, \\")
    lines.append("}")
    lines.append("")
    lines.append("// Visi speciali per dimensione: espressioni delle tavole dell'accordatore (con la posizione rispetto")
    lines.append("// al Bit nel primo fotogramma), solo per l'accordatore")
    for name in ESPRESSIONI:
        lines.append(f"#define FACE_{name.upper()}_IMGS {{{c_imgs('faccia_' + name)}}}")
        lines.append(f"#define FACE_{name.upper()}_POS {{"
                     + ", ".join(c_point(expr_pos[name], k) for k in range(len(size_scales))) + "}")
    lines.append("")
    lines.append("// Dove mettere il Bit personalizzato: x, y e dimensione (indice in BIT_SIZES_INIT)")
    lines.append(f"#define BIT_SPOT_COLORE {{{bit_colore[0]}, {bit_colore[1]}, 0}}")
    lines.append(f"#define BIT_SPOT_COSMETICI {{{layout['bit'][0]}, {layout['bit'][1]}, 0}}")
    for spot, (x, y, k) in spots.items():
        lines.append(f"#define BIT_SPOT_{spot.upper()} {{{x}, {y}, {k}}}")
    lines.append(f"#define DEFAULT_EYES {default_eyes}   // il viso disegnato sul Bit nella tavola")
    lines.append(f"#define MENU_ICON_BOB {icon_bob}   // salto delle icone del menu: un pixel del loro disegno")
    lines.append(f"#define DEFAULT_MOUTH {default_mouth}")
    lines.append("")
    lines.append("// Accessori del negozio (tools/estrai_interfacce.py, ACCESSORI): immagine nel negozio, immagini sul Bit")
    lines.append("// per dimensione, aggancio (0 occhi, 1 bocca, 2 testa) e spostamento dall'aggancio per dimensione")
    lines.append(f"#define ITEM_COUNT {len(ACCESSORI)}")
    lines.append("#define ITEMS_INIT { \\")
    for name, label, price, level, where, dx, dy in ACCESSORI:
        anchor = {"occhi": 0, "bocca": 1, "testa": 2}[where]
        offs = ", ".join(c_point(item_offsets[name], k) for k in range(len(size_scales)))
        lines.append(f'    {{"{label}", {price}, {level}, {anchor}, &img_acc_{name}_negozio, '
                     f'{{{c_imgs("acc_" + name)}}}, {{{offs}}}}}, \\')
    lines.append("}")
    lines.append("")
    lines.append("// Negozio: file da toccare e centro dell'accessorio in ogni fila")
    lines.append(f"#define SHOP_ROW_COUNT {len(rects['shop_rows'])}")
    lines.append("#define SHOP_ROWS_INIT {" + ", ".join(c_rect(b) for b in rects["shop_rows"]) + "}")
    lines.append("#define SHOP_SLOTS_INIT {" + ", ".join(f"{{{x}, {y}}}" for x, y in shop_slots) + "}")
    lines.append("")
    lines.append("// Contatore dei punti accanto all'icona della moneta: rettangolo del testo \"001\" nelle tavole")
    lines.append("// (il firmware ci scrive i punti con le cifre img_cifra_N_a8, allineate a sinistra)")
    for name in ["sessione_libero", "sessione_tempo_0", "negozio"]:
        lines.append(f"#define HUD_PUNTI_{name.upper()} {c_rect(hud[name])}")
    lines.append(f"#define DIGIT_ADVANCE {digit_advance}   // passo tra due cifre, in pixel")
    lines.append("")
    lines.append("// Onda sonora delle sessioni: zona in cui scorre (x, y, w = larghezza della piastrella, h),")
    lines.append("// riga della linea piatta dentro la zona, passo (un pixel del disegno)")
    for kind, wave in waves.items():
        lines.append(f"#define WAVE_{kind.upper()} {{{wave['x']}, {wave['y']}, {wave['w']}, {wave['h']}}}")
        lines.append(f"#define WAVE_{kind.upper()}_FLAT_Y {wave['flat_y']}")
    lines.append(f"#define WAVE_STEP {waves['libero']['cell']}")
    lines.append("")
    lines.append("// Batteria in cima alle impostazioni: zona da riempire dentro il contorno, quadretto, zona della percentuale")
    lines.append(f"#define BATT_INNER {c_rect(batt_inner)}")
    lines.append(f"#define BATT_CELL {batt_cell}")
    lines.append(f"#define BATT_TEXT {c_rect(batt_text)}")
    lines.append("#define DIGIT_COLOR 0xF48100      // arancione delle grafiche")
    lines.append("#define DIGITS_INIT {" + ", ".join(f"&img_cifra_{d}_a8" for d in range(10)) + "}")
    lines.append("")
    lines.append("// Livelli: centro del numero delle tre caselle (dal basso) nei due disegni del percorso,")
    lines.append("// cifre per le caselle vuote (arancioni) e piene (nere), dove scrivere livello e punti mancanti")
    for name, key in (("livelli_0", "A"), ("livelli_4", "B")):
        lines.append(f"#define LEVEL_SLOTS_{key} {{" + ", ".join(f"{{{x}, {y}}}" for x, y in level_slots[name]) + "}")
        lines.append(f"#define LEVEL_TEXT_{key} {{{level_text[name][0]}, {level_text[name][1]}}}")
    lines.append(f"#define LEVEL_DIGIT_ADVANCE {num_in_adv}")
    lines.append("#define LEVEL_DIGITS_EMPTY {" + ", ".join(f"&img_num_vuoto_{d}_a8" for d in range(10)) + "}")
    lines.append("#define LEVEL_DIGITS_FULL {" + ", ".join(f"&img_num_pieno_{d}_a8" for d in range(10)) + "}")
    lines.append("")
    lines.append("// Finestra di dialogo (tavola 39): rettangolo del testo, font Pixel Operator, zona dei pulsanti")
    lines.append(f"#define DIALOG_TEXT {c_rect(dialog_text)}")
    lines.append(f"#define DIALOG_FONT_PX {round(dialog_font_px)}")
    lines.append(f"#define DIALOG_BUTTONS {c_rect((rects['acquisto_no'][0] - 4, rects['acquisto_no'][1] - 4, rects['acquisto_si'][2] + 4, rects['acquisto_si'][3] + 4))}")
    lines.append("")
    lines.append("// Slider di Luce e Suono: barra (vuota e piena) e cursore, che va da KNOB_MIN a KNOB_MAX")
    lines.append(f"#define SLIDER_LUCE_Y {slider['luce_y']}")
    lines.append(f"#define SLIDER_SUONO_Y {slider['suono_y']}")
    lines.append(f"#define SLIDER_KNOB_MIN {knob_min & ~1}")
    lines.append(f"#define SLIDER_KNOB_MAX {knob_max & ~1}")
    HEADER.write_text("\n".join(lines) + "\n", encoding="utf-8")

    (OUT / "elenco.json").write_text(json.dumps({"immagini": sorted(sizes), "byte_rgb565": total}, indent=1),
                                     encoding="utf-8")
    print(f"{len(sizes)} immagini, {total / 1024:.0f} KB in RGB565; frecce {len(arrows)}, "
          f"occhi {len(eyes)} (iniziale {default_eyes}), bocche {len(mouths)} (iniziale {default_mouth}), "
          f"palpebre {blink_of}, accessori {len(ACCESSORI)}")


if __name__ == "__main__":
    main()
