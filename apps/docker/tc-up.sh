#!/bin/bash
# Start TrinityCore CTM servers (database, authserver, worldserver).
# Usage: ./apps/docker/tc-up.sh
set -euo pipefail

cd "$(dirname "$0")/../.."
mkdir -p env/etc env/logs data sql/tdb
docker compose up -d tc-database tc-db-init tc-authserver tc-worldserver

echo "Waiting for database to be healthy..."
until docker compose exec -T tc-database mysqladmin ping -h 127.0.0.1 -uroot -ppassword --silent 2>/dev/null; do
    sleep 2
done

echo "Services started. Run './apps/docker/tc-down.sh' to stop."
