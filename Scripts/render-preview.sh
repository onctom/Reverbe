#!/usr/bin/env bash
#
# Regenerates the documentation screenshots from the Debug preview renderer.
# Requires a configured "dev" build (./Scripts/build-linux.sh dev or
# ./Scripts/build-macos.sh dev) and an X display on Linux.
#
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$root"

bin=""
for candidate in \
    "build/dev/ReverbePreview_artefacts/Debug/ReverbePreview" \
    "build/dev/ReverbePreview_artefacts/Release/ReverbePreview" \
    "build/dev/ReverbePreview_artefacts/ReverbePreview"
do
    if [[ -x "$candidate" ]]; then
        bin="$candidate"
        break
    fi
done

if [[ -z "$bin" ]]; then
    echo "ReverbePreview was not found. Build the dev preset first." >&2
    exit 1
fi

if [[ -z "${DISPLAY:-}" && "$(uname -s)" == "Linux" ]]; then
    echo "No DISPLAY is set. On a headless Linux machine run under xvfb-run -a." >&2
    exit 1
fi

"$bin" Docs/screenshot.png 1.5 --hall --amount 6.2
"$bin" Docs/screenshot-spring.png 1.5 --spring --amount 7.5
"$bin" Docs/screenshot-plate.png 1.5 --plate --amount 5.0
"$bin" Docs/screenshot-bypass.png 1.5 --hall --amount 6.2 --bypass

echo "==> Documentation screenshots updated in Docs/"
