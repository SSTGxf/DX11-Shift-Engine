#!/usr/bin/env python3
"""Embed a WGSL shader text file as a tagged uint32_t C++ array header.

Format:
  word[0] = 0x5747534Cu ('WGSL' magic)
  word[1] = exact UTF-8 byte length of WGSL source
  word[2..] = little-endian packed UTF-8 bytes (zero-padded to 4-byte boundary)
"""
from __future__ import annotations

import pathlib
import struct
import sys


def main() -> int:
    if len(sys.argv) != 4:
        print(f"usage: {sys.argv[0]} <input.wgsl|NONE> <output.h> <symbol_name>", file=sys.stderr)
        return 2
    inp_arg, out_arg, name = sys.argv[1], sys.argv[2], sys.argv[3]
    out_path = pathlib.Path(out_arg)

    if inp_arg == "NONE" or not pathlib.Path(inp_arg).is_file():
        data = b""
        src_label = "stub (unused on WebGPU)"
    else:
        data = pathlib.Path(inp_arg).read_bytes()
        src_label = inp_arg

    padded = data + b"\x00" * ((4 - (len(data) % 4)) % 4)
    words = [0x5747534C, len(data)]
    if padded:
        words.extend(struct.unpack(f"<{len(padded) // 4}I", padded))

    lines = [
        f"// Generated from {src_label}; do not edit.",
        "#pragma once",
        "#include <cstdint>",
        f"inline constexpr uint32_t {name}[] = {{",
    ]
    for i in range(0, len(words), 12):
        chunk = ",".join(f"0x{w:08x}u" for w in words[i : i + 12])
        lines.append(f"  {chunk},")
    lines.append("};")
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
