#!/bin/bash
# Extract DBC/maps/vmaps/mmaps from the WoW 4.3.4 client into ./data.
# Client directory defaults to ../client (override with TC_CLIENT_DIR).
# Usage: ./apps/docker/tc-extract.sh
set -euo pipefail

cd "$(dirname "$0")/../.."
mkdir -p data
docker compose --profile tools run --rm tc-tools /trinity/extract-data.sh
