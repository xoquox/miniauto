#!/usr/bin/env python3
"""Lokale Wartungsseite ohne CDN als Firmware-Ressource einbetten."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
output=['// Automatisch aus firmware/web erzeugt: python3 tools/embed-web.py', '#pragma once', 'namespace mini_auto_web {']
for ident,name in [('INDEX','index.html'),('STYLE','style.css'),('SCRIPT','app.js')]:
    content=(root/'firmware/web'/name).read_text()
    assert ')MINIAUTO_WEB"' not in content
    output.append(f'inline constexpr char {ident}[] = R"MINIAUTO_WEB({content})MINIAUTO_WEB";')
output.append('}')
(root/'firmware/components/mini_auto/web_assets.h').write_text('\n'.join(output)+'\n')
