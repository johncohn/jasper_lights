#!/usr/bin/env bash
# Makes PDFs of the docs:
#   Jasper_Light_USER_GUIDE.pdf     from USER_GUIDE.md
#   Gizzo_Lights_Setup_and_Use.pdf  from GIZZO_GUIDE.md
#   BUILDIT.pdf, BUILDIT_GIZZO.pdf, README.pdf  from the .md files of the same name
# Links to other .md files point to them on GitHub, so they work from a PDF.
# Needs uv (for the markdown package) and Google Chrome.
#
# Usage: ./make_guides.sh [jasper|gizzo|all]   (all if not given)
set -euo pipefail
cd "$(dirname "$0")"
CHROME="/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT

make_pdf() {  # markdown file, pdf file
  uv run -q --with markdown python - "$1" "$WORK/guide.html" <<'PY'
import markdown, os, sys
import re
body = markdown.markdown(open(sys.argv[1]).read(), extensions=["tables", "fenced_code"])
repo = "https://github.com/johncohn/jasper_lights/blob/main/"
body = re.sub(r'href="([A-Za-z0-9_]+\.md)', lambda m: 'href="' + repo + m.group(1), body)
css = """@page{size:A4;margin:16mm 16mm}body{font-family:-apple-system,Helvetica,Arial,sans-serif;font-size:11pt;line-height:1.45;color:#222}
h1{font-size:20pt;border-bottom:2px solid #333;padding-bottom:4px}h2{font-size:14pt;margin-top:18px;break-after:avoid}
table{border-collapse:collapse;width:100%;break-inside:avoid}th,td{border:1px solid #999;padding:5px 7px;text-align:left;vertical-align:top}th{background:#eee}
ul{break-inside:avoid}li{margin:3px 0}pre{background:#f4f4f4;padding:6px 8px;font-size:9pt;white-space:pre-wrap}code{font-size:9.5pt}img.qr{float:right;width:28mm;margin:0 0 4mm 6mm}"""
base = "file://" + os.getcwd() + "/"  # So images/ resolves from the repo folder
open(sys.argv[2], "w").write(f"<!DOCTYPE html><html><head><meta charset='utf-8'><base href='{base}'><style>{css}</style></head><body>{body}</body></html>")
PY
  "$CHROME" --headless --disable-gpu --no-pdf-header-footer --print-to-pdf="$2" "$WORK/guide.html" 2>/dev/null
  echo "Made $2"
}

WHICH="${1:-all}"
if [[ "$WHICH" == "jasper" || "$WHICH" == "all" ]]; then
  make_pdf USER_GUIDE.md Jasper_Light_USER_GUIDE.pdf
fi
if [[ "$WHICH" == "gizzo" || "$WHICH" == "all" ]]; then
  make_pdf GIZZO_GUIDE.md Gizzo_Lights_Setup_and_Use.pdf
fi
if [[ "$WHICH" == "all" ]]; then
  for doc in BUILDIT BUILDIT_GIZZO README; do make_pdf "$doc.md" "$doc.pdf"; done
fi
