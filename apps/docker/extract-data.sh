#!/usr/bin/env bash
set -euo pipefail

cd /data

non_empty() {
    [ -d "$1" ] && [ -n "$(ls -A "$1")" ]
}

if ! non_empty /client/Data; then
    echo "Client Data not found at /client/Data" >&2
    exit 1
fi

if ! non_empty dbc || ! non_empty maps; then
    echo "=== Extracting DBC, maps and cameras ==="
    mapextractor -i /client -o /data
fi

if ! non_empty vmaps; then
    echo "=== Extracting vmaps ==="
    rm -rf Buildings
    vmap4extractor -d /client
    vmap4assembler Buildings vmaps
    rm -rf Buildings
fi

if ! non_empty mmaps; then
    echo "=== Generating mmaps ==="
    mmaps_generator --threads "${MMAP_THREADS:-8}" --silent
fi

echo "=== Extraction complete: /data ==="
