#!/usr/bin/env python3
"""Simulatore: trasforma file binari (i font TTF) in array C, al posto di EMBED_FILES di ESP-IDF.

Uso: python sim/embed_file.py OUT.c nome1=file1 nome2=file2 ...
Per ogni file nascono `const uint8_t <nome>_start[]` e `const size_t <nome>_size`.
"""

import sys
from pathlib import Path


def main() -> None:
    out = Path(sys.argv[1])
    lines = ["// Generato da sim/embed_file.py - non modificare a mano.", "#include <stddef.h>", "#include <stdint.h>", ""]
    for arg in sys.argv[2:]:
        name, path = arg.split("=", 1)
        data = Path(path).read_bytes()
        lines.append(f"const uint8_t {name}_start[{len(data)}] = {{")
        for i in range(0, len(data), 24):
            lines.append("    " + ",".join(str(b) for b in data[i:i + 24]) + ",")
        lines.append("};")
        lines.append(f"const size_t {name}_size = {len(data)};")
        lines.append("")
    out.write_text("\n".join(lines), encoding="utf-8")


if __name__ == "__main__":
    main()
