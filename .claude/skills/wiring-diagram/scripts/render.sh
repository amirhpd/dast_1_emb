#!/usr/bin/env bash
# Renders an SVG to PNG with headless Chrome, at the SVG's own size, so the result can be checked
# visually. Usage: render.sh <in.svg> <out.png>
set -euo pipefail

in_svg=$(realpath "$1")
out_png=$2

# 'width="1500" height="980"' on the <svg> line -> "1500,980"
size=$(grep -o -m1 'width="[0-9]*" height="[0-9]*"' "$in_svg" | tr -dc '0-9 ' | tr ' ' ',')

chrome=$(command -v google-chrome || command -v google-chrome-stable || command -v chromium || true)
if [[ -z "$chrome" ]]; then
  echo "render.sh: no Chrome/Chromium found" >&2
  exit 1
fi

"$chrome" --headless=new --disable-gpu --no-sandbox --hide-scrollbars \
  --window-size="$size" --screenshot="$out_png" "file://$in_svg" 2>/dev/null
echo "rendered $in_svg ($size) -> $out_png"
