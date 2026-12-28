#!/bin/bash
# Stop TrinityCore CTM servers.
# Usage: ./apps/docker/tc-down.sh
set -euo pipefail

cd "$(dirname "$0")/../.."
docker compose stop tc-worldserver tc-authserver tc-db-init tc-database

echo "Services stopped. Run './apps/docker/tc-up.sh' to start."
