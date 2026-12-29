#!/usr/bin/env bash
set -eo pipefail

PROJECT_ROOT=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
EGRABBER_SETUP=${EGRABBER_SETUP:-/opt/euresys/egrabber/shell/setup_gentl_paths.sh}
if [[ ! -r "$EGRABBER_SETUP" ]]; then
    printf 'Cannot read eGrabber environment setup: %s\n' "$EGRABBER_SETUP" >&2
    exit 1
fi
source "$EGRABBER_SETUP"
cd "$PROJECT_ROOT"
exec ./build/live_view "$@"
