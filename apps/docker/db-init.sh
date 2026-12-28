#!/bin/bash
set -euo pipefail

DB_HOST="${DB_HOST:-tc-database}"
ROOT_PASSWORD="${MYSQL_ROOT_PASSWORD:-password}"

db() {
    mysql -h "$DB_HOST" -uroot -p"$ROOT_PASSWORD" "$@"
}

echo "Waiting for database..."
until mysqladmin ping -h "$DB_HOST" -uroot -p"$ROOT_PASSWORD" --silent 2>/dev/null; do
    sleep 2
done

db <<'SQL'
CREATE DATABASE IF NOT EXISTS `auth` DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;
CREATE DATABASE IF NOT EXISTS `world` DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;
CREATE DATABASE IF NOT EXISTS `characters` DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;
CREATE DATABASE IF NOT EXISTS `hotfixes` DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;
CREATE USER IF NOT EXISTS 'trinity'@'%' IDENTIFIED BY 'trinity';
GRANT ALL PRIVILEGES ON `auth`.* TO 'trinity'@'%';
GRANT ALL PRIVILEGES ON `world`.* TO 'trinity'@'%';
GRANT ALL PRIVILEGES ON `characters`.* TO 'trinity'@'%';
GRANT ALL PRIVILEGES ON `hotfixes`.* TO 'trinity'@'%';
FLUSH PRIVILEGES;
SQL

import_if_empty() {
    local database="$1"
    local file="$2"
    local tables
    tables="$(db -Nse "SELECT COUNT(*) FROM information_schema.tables WHERE table_schema='$database'")"
    if [ "$tables" -eq 0 ]; then
        echo "Importing $database from $file..."
        db "$database" < "$file"
    else
        echo "Database $database already initialized, skipping."
    fi
}

import_if_empty auth /sql/base/auth_database.sql
import_if_empty characters /sql/base/characters_database.sql
import_if_empty world /sql/tdb/TDB_full_world_434.22011_2022_01_09.sql
import_if_empty hotfixes /sql/tdb/TDB_full_hotfixes_434.22011_2022_01_09.sql

echo "Database initialization complete."
