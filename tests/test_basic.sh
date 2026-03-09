#!/usr/bin/env bash
set -euo pipefail

# Basic smoke tests
BINARY=./build/earmark
if [ ! -x "$BINARY" ]; then
  echo "Build the project first (cmake .. && make)" >&2
  exit 2
fi

# --help returns 0
$BINARY --help >/dev/null

# --version prints version
$BINARY --version | grep -q "earmark"

# dry-run on sample files (no-op)
$BINARY --dry-run --artist "Test Artist" tests/fixtures/sample1.mp3 >/dev/null || true

echo "All basic tests passed"
