#!/bin/sh
# Builds the Rust code, then runs the automated combat tests with no window.
# Usage: ./run_tests.sh [path-to-godot]
GODOT="${1:-godot}"
DIR="$(cd "$(dirname "$0")" && pwd)"
(cd "$DIR/rust" && cargo build) || { echo "Rust build failed, fix the errors above first."; exit 1; }
"$GODOT" --headless --path "$DIR/godot" --import >/dev/null 2>&1
"$GODOT" --headless --fixed-fps 60 --path "$DIR/godot" -s res://tests/run_tests.gd
