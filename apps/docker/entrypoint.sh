#!/usr/bin/env bash
set -euo pipefail

COMPONENT="${TC_COMPONENT:?TC_COMPONENT is not set}"
ETC_DIR=/trinity/etc
REF_DIR=/trinity/ref/etc

mkdir -p "$ETC_DIR" /trinity/logs

seed_conf() {
    local name="$1"
    local dst="$ETC_DIR/$name.conf"
    local src="$REF_DIR/$name.conf.dist"

    [ -f "$ETC_DIR/$name.conf.dist" ] || cp -n "$src" "$ETC_DIR/$name.conf.dist" || true
    [ -f "$dst" ] && return 0

    cp "$src" "$dst"
    sed -i -E 's|^LogsDir[[:space:]]*=.*|LogsDir = "/trinity/logs"|' "$dst"

    if [ "$name" = "authserver" ]; then
        sed -i -E 's|^LoginDatabaseInfo[[:space:]]*=.*|LoginDatabaseInfo = "tc-database;3306;trinity;trinity;auth"|' "$dst"
    else
        sed -i -E 's|^DataDir[[:space:]]*=.*|DataDir = "/trinity/data"|' "$dst"
        sed -i -E 's|^SourceDirectory[[:space:]]*=.*|SourceDirectory = "/trinity/src"|' "$dst"
        sed -i -E 's|^MySQLExecutable[[:space:]]*=.*|MySQLExecutable = "mysql"|' "$dst"
        sed -i -E 's|^LoginDatabaseInfo[[:space:]]*=.*|LoginDatabaseInfo = "tc-database;3306;trinity;trinity;auth"|' "$dst"
        sed -i -E 's|^WorldDatabaseInfo[[:space:]]*=.*|WorldDatabaseInfo = "tc-database;3306;trinity;trinity;world"|' "$dst"
        sed -i -E 's|^CharacterDatabaseInfo[[:space:]]*=.*|CharacterDatabaseInfo = "tc-database;3306;trinity;trinity;characters"|' "$dst"
        sed -i -E 's|^HotfixDatabaseInfo[[:space:]]*=.*|HotfixDatabaseInfo = "tc-database;3306;trinity;trinity;hotfixes"|' "$dst"
        sed -i -E 's|^DBC.Locale[[:space:]]*=.*|DBC.Locale = 4|' "$dst"
    fi
}

case "$COMPONENT" in
    authserver)
        seed_conf authserver
        ;;
    worldserver)
        seed_conf worldserver
        ;;
    *)
        echo "Unknown TC_COMPONENT: $COMPONENT" >&2
        exit 1
        ;;
esac

echo "Starting $COMPONENT..."
exec "/trinity/bin/$COMPONENT"
