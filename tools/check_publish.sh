#!/bin/sh
set -eu
ROOT=$(git rev-parse --show-toplevel)
cd "$ROOT"
if [ -n "${PYTHON:-}" ]; then
  exec "$PYTHON" tools/check_publish.py "$@"
elif command -v python3 >/dev/null 2>&1; then
  exec python3 tools/check_publish.py "$@"
else
  exec python tools/check_publish.py "$@"
fi
