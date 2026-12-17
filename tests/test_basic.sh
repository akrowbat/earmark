#!/usr/bin/env bash
set -euo pipefail

# Basic CLI tests. Fixtures (a tiny WAV file and a PNG image) are generated at
# runtime so no binary files need to be checked into the repository.
BINARY=./build/earmark
if [ ! -x "$BINARY" ]; then
  echo "Build the project first (cmake -S . -B build && cmake --build build)" >&2
  exit 2
fi

TMPDIR_TEST="$(mktemp -d)"
trap 'rm -rf "$TMPDIR_TEST"' EXIT

# --help returns 0 and prints usage
"$BINARY" --help | grep -q "Usage: earmark"

# --version prints version and exits 0
"$BINARY" --version | grep -q "^earmark [0-9]"

# Missing file operand is an error
if "$BINARY" >/dev/null 2>&1; then
  echo "FAIL: expected non-zero exit when no files are given" >&2
  exit 1
fi

# Non-existent input file is an error
if "$BINARY" --dry-run --artist "X" "$TMPDIR_TEST/missing.mp3" >/dev/null 2>&1; then
  echo "FAIL: expected non-zero exit for missing input file" >&2
  exit 1
fi

# Invalid numeric option reports a clean error instead of aborting
if "$BINARY" -k notanumber "$TMPDIR_TEST/whatever.wav" >/dev/null 2>"$TMPDIR_TEST/err.txt"; then
  echo "FAIL: expected non-zero exit for invalid track number" >&2
  exit 1
fi
grep -q "error" "$TMPDIR_TEST/err.txt"

# Config parser tolerates empty values without crashing and keeps defaults
mkdir -p "$TMPDIR_TEST/home/.config/earmark"
printf 'empty_value=\nconfirm_operations = "false"\n' > "$TMPDIR_TEST/home/.config/earmark/config.conf"
HOME="$TMPDIR_TEST/home" "$BINARY" --config > "$TMPDIR_TEST/config.out"
grep -q "default_cover_dir" "$TMPDIR_TEST/config.out"

# Generate a small valid WAV fixture and a PNG fixture
python3 - "$TMPDIR_TEST" <<'PY'
import struct, sys, wave, os
out = sys.argv[1]
with wave.open(os.path.join(out, "sample.wav"), "wb") as w:
    w.setnchannels(1)
    w.setsampwidth(2)
    w.setframerate(44100)
    w.writeframes(struct.pack("<h", 0) * 4410)
with open(os.path.join(out, "cover.png"), "wb") as f:
    f.write(b"\x89PNG\r\n\x1a\n" + b"\x00" * 64)
PY

WAV="$TMPDIR_TEST/sample.wav"

# Tag a WAV file, including characters that need JSON escaping
HOME="$TMPDIR_TEST/home" "$BINARY" --force --artist 'Test "Artist"' \
  --title $'Line1\nLine2' --album "Album" --genre "Rock" --year 2024 --track 3 "$WAV"
OUT="$(HOME="$TMPDIR_TEST/home" "$BINARY" --print "$WAV")"
echo "$OUT" | grep -q 'Test "Artist"'
echo "$OUT" | grep -q "Album"
echo "$OUT" | grep -q "Rock"

# Dry-run must not modify the file
SUM_BEFORE="$(sha256sum "$WAV" | awk '{print $1}')"
HOME="$TMPDIR_TEST/home" "$BINARY" --dry-run --force --artist "Should Not Stick" "$WAV"
SUM_AFTER="$(sha256sum "$WAV" | awk '{print $1}')"
[ "$SUM_BEFORE" = "$SUM_AFTER" ] || { echo "FAIL: --dry-run modified the file" >&2; exit 1; }

# Export metadata as JSON and verify it parses, including escaped characters
HOME="$TMPDIR_TEST/home" "$BINARY" --export-json "$TMPDIR_TEST/meta.json" "$WAV"
python3 - "$TMPDIR_TEST/meta.json" "$WAV" <<'PY'
import json, sys
with open(sys.argv[1]) as f:
    data = json.load(f)
entry = data[sys.argv[2]]
assert entry["artist"] == 'Test "Artist"', entry
assert entry["title"] == "Line1\nLine2", entry
assert entry["year"] == "2024", entry
assert entry["track"] == "3", entry
PY

# Strip metadata and re-import it from the exported JSON
HOME="$TMPDIR_TEST/home" "$BINARY" --force --strip "$WAV"
OUT="$(HOME="$TMPDIR_TEST/home" "$BINARY" --print "$WAV")"
if echo "$OUT" | grep -q "Test \"Artist\""; then
  echo "FAIL: --strip did not clear tags" >&2
  exit 1
fi
HOME="$TMPDIR_TEST/home" "$BINARY" --force --import-json "$TMPDIR_TEST/meta.json" "$WAV"
OUT="$(HOME="$TMPDIR_TEST/home" "$BINARY" --print "$WAV")"
echo "$OUT" | grep -q 'Test "Artist"'
echo "$OUT" | grep -q "Album"

# Add, extract, and strip cover art
HOME="$TMPDIR_TEST/home" "$BINARY" --force --add-cover "$TMPDIR_TEST/cover.png" "$WAV"
HOME="$TMPDIR_TEST/home" "$BINARY" --extract-cover "$TMPDIR_TEST/covers" "$WAV"
[ -f "$TMPDIR_TEST/covers/sample.png" ] || { echo "FAIL: cover art was not extracted" >&2; exit 1; }
HOME="$TMPDIR_TEST/home" "$BINARY" --force --strip-cover "$WAV"
rm -rf "$TMPDIR_TEST/covers"
HOME="$TMPDIR_TEST/home" "$BINARY" --extract-cover "$TMPDIR_TEST/covers" "$WAV"
[ ! -f "$TMPDIR_TEST/covers/sample.png" ] || { echo "FAIL: cover art was not stripped" >&2; exit 1; }

# --strip-cover and --add-cover are mutually exclusive
if "$BINARY" --force --strip-cover --add-cover "$TMPDIR_TEST/cover.png" "$WAV" >/dev/null 2>&1; then
  echo "FAIL: expected error for conflicting cover options" >&2
  exit 1
fi

# Malformed JSON import is rejected cleanly
printf '{not json' > "$TMPDIR_TEST/bad.json"
if "$BINARY" --force --import-json "$TMPDIR_TEST/bad.json" "$WAV" >/dev/null 2>&1; then
  echo "FAIL: expected error for malformed JSON" >&2
  exit 1
fi

# Non-audio files must not kill the whole batch
printf 'hello\n' > "$TMPDIR_TEST/note.txt"
HOME="$TMPDIR_TEST/home" "$BINARY" --force --dry-run --artist "X" "$TMPDIR_TEST/note.txt"
# Multiple files: non-audio skipped, audio still processed
HOME="$TMPDIR_TEST/home" "$BINARY" --force --dry-run --artist "X" \
  "$TMPDIR_TEST/note.txt" "$WAV"

# Interactive mode must not hang when stdin reaches EOF
timeout 5 env HOME="$TMPDIR_TEST/home" "$BINARY" --interactive "$WAV" < /dev/null >/dev/null

echo "All basic tests passed"
