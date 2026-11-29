#!/usr/bin/env bash

(return 0 2>/dev/null) && SOURCED=1 || SOURCED=0

finish() {
    local code=${1:-0}
    if [[ $SOURCED -eq 1 ]]; then return "$code"; else exit "$code"; fi
}

TOOLS="tools"
VENV="$TOOLS/.venv"

on_cancel() {
    echo
    echo "Operation cancelled by the user."
    trap - INT TERM
    finish 130
}
trap on_cancel INT TERM

echo "Running device configurator"

if [[ ! -x "$VENV/bin/python" ]]; then
    python3 -m venv "$VENV" || { echo "Failed to create venv."; finish 1; }
fi

source "$VENV/bin/activate"
python3 "$TOOLS/configure.py" set
status=$?
deactivate 2>/dev/null

trap - INT TERM
[[ $status -eq 130 ]] && echo "Configuration cancelled."
finish $status