#!/usr/bin/env python3
"""Local Cross-Origin-Isolated (COOP/COEP) HTTP server for Shift Engine /play."""
from __future__ import annotations

import argparse
import functools
import http.server
import pathlib


class CoiHandler(http.server.SimpleHTTPRequestHandler):
    extensions_map = {
        **http.server.SimpleHTTPRequestHandler.extensions_map,
        ".wasm": "application/wasm",
        ".js": "text/javascript; charset=utf-8",
        ".mjs": "text/javascript; charset=utf-8",
        ".svg": "image/svg+xml",
        ".css": "text/css; charset=utf-8",
        ".html": "text/html; charset=utf-8",
    }

    def end_headers(self) -> None:
        self.send_header("Cross-Origin-Opener-Policy", "same-origin")
        self.send_header("Cross-Origin-Embedder-Policy", "require-corp")
        self.send_header("Cross-Origin-Resource-Policy", "cross-origin")
        self.send_header("Cache-Control", "no-store")
        super().end_headers()


def main() -> int:
    parser = argparse.ArgumentParser(description="Serve Shift Engine docs + /play with COOP/COEP headers.")
    parser.add_argument("--dir", type=pathlib.Path, default=pathlib.Path("site/_build"))
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8090)
    args = parser.parse_args()

    root = args.dir.resolve()
    handler = functools.partial(CoiHandler, directory=str(root))
    with http.server.ThreadingHTTPServer((args.host, args.port), handler) as srv:
        print(f"Serving {root} at http://{args.host}:{args.port}/play/ (COOP/COEP enabled)", flush=True)
        srv.serve_forever()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
