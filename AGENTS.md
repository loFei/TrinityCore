# AGENTS.md — TrinityCore 4.3.4 (loFei fork)

本仓库是 [The-Cataclysm-Preservation-Project/TrinityCore](https://github.com/The-Cataclysm-Preservation-Project/TrinityCore)
4.3.4.15595 的 fork（`origin = https://github.com/loFei/TrinityCore.git`），在其上维护本地 bug 修复、Docker 部署和中文汉化。

## 目录结构

- `src/server/` — authserver / worldserver 及脚本源码（C++）
- `src/tools/` — mapextractor / vmap4extractor / mmaps_generator 等工具源码
- `sql/base/` — auth / characters 基础表结构
- `sql/updates/{world,hotfixes,auth,characters}/4.3.4/` — 增量 SQL，worldserver 启动时按文件名自动执行
- `sql/tdb/` — TDB 基础数据（**未纳入 git**，首次部署需手工放入）
- `apps/docker/` — 本地 Docker 构建、数据库初始化、启停、数据提取脚本
- `docker-compose.yml` — 本地开发栈定义
- `tools/translate/` — 数据库 zhCN 翻译工具与说明
- `env/`、`data/` — 本机运行配置、日志、提取出的 DBC/maps/vmaps/mmaps（**均在 .gitignore 中**）
- `../client` — 同级目录的 WoW 4.3.4 客户端，供 `tc-extract.sh` 提取数据和放插件

## 本地 Docker 运行方式

所有命令在仓库根目录（`server/`）执行：

```bash
./apps/docker/tc-up.sh       # 启动 tc-database / tc-db-init / tc-authserver / tc-worldserver
./apps/docker/tc-down.sh     # 停止
./apps/docker/tc-extract.sh  # 从 ../client（或 TC_CLIENT_DIR）提取 DBC/maps/vmaps/mmaps 到 ./data
docker compose build         # C++ 改动后重建 trinitycore-ctm:local 镜像
```

- 服务与端口：`tc-database`（MySQL 8.4，宿主机 3306）、`tc-authserver`（3724）、`tc-worldserver`（8085/8086）。
- 数据库账号：root / password；游戏库账号 trinity / trinity。库名 `auth`、`world`、`characters`、`hotfixes`。
- `tc-db-init` 仅在库为空时导入 `sql/base/*` 与 `sql/tdb/TDB_full_*_434.22011_2022_01_09.sql`，不会重复导入。
- 首次启动时 `apps/docker/entrypoint.sh` 从镜像内 `*.conf.dist` 生成 `env/etc/authserver.conf` 和 `env/etc/worldserver.conf`（已配好容器内 DB、`DataDir`、`SourceDirectory`、`DBC.Locale = 4` zhCN），之后修改 `env/etc/*.conf` 生效且不会进 git。
- 日志在 `env/logs/`（`Server.log`、`Auth.log`、`DBErrors.log`）。
- C++ 改动后的完整生效流程：`docker compose build && ./apps/docker/tc-down.sh && ./apps/docker/tc-up.sh`（或 `docker compose up -d --force-recreate tc-authserver tc-worldserver`）。
- 重置本地数据库/配置/数据属于破坏性操作，不要在没有用户明确确认时执行 `docker compose down -v` 或删除 `data/`、`env/`、`sql/tdb/`。

常用数据库操作：

```bash
docker compose exec -T tc-database mysql -uroot -ppassword --default-character-set=utf8mb4 world -e "SELECT COUNT(*) FROM quest_template_locale WHERE locale='zhCN'"
docker compose exec -T tc-database mysql -uroot -ppassword --default-character-set=utf8mb4 world < some.sql
```

## SQL 更新约定

- 新增 SQL 放到对应库的 `sql/updates/<db>/4.3.4/YYYY_MM_DD_NN_<db>.sql`（例如 `2026_12_29_04_world.sql`）；文件名日期之后编号递增。
- 语句应尽量幂等（`INSERT ... ON DUPLICATE KEY UPDATE`、`DELETE` 后再 `INSERT` 等），避免重复执行报错或产生脏数据。
- worldserver 的 `Updates.EnableDatabases = 15` 会在启动时自动执行这些更新，可用 `SourceDirectory = "/trinity/src"` 找到挂载的 `sql/` 目录。
- SQL 文件使用 UTF-8；包含中文的导库命令带 `--default-character-set=utf8mb4`。

## 本 fork 的本地改动

### Gilneas 任务链修复

- `src/server/scripts/EasternKingdoms/Gilneas/gilneas_chapter_2.cpp`
  - 新增 `spell_gilneas_throw_keg`（法术 69094）的 `CheckTarget`：目标必须是 Horrid Abomination（NPC 36231），否则 `SPELL_FAILED_BAD_TARGETS`；在 `AddSC_gilneas_chapter_2()` 注册。
- `sql/updates/world/4.3.4/2026_12_29_00_world.sql`
  - 删除 Greymane Manor 重复的挡路门 196399（guid 235520）；
  - 任务 14465~14466 期间为 area 4714/4755 授予 Phase 184 的 `spell_area`（69077）；
  - 让 Phase 183（68483）在 14466 奖励后保留到 24438。
- `2026_12_29_01_world.sql` / `02`：将 Greymane Manor 两道门 196863、196864 的 `gameobject_template.type` 由 BUTTON(1) 改成 DOOR(0)，开门时移除碰撞。
- `2026_12_29_03_world.sql`：注册 `spell_script_names` 69094 -> `spell_gilneas_throw_keg`。

### 中文本地化

- TDB 自带部分 zhCN 翻译；缺失部分由 `tools/translate/translate_wow.py` 调用本地 AI 补齐。
- 本 fork 已将工具生成的翻译 SQL 整理进：
  - `sql/updates/world/4.3.4/2026_12_29_04_world.sql`（world 各 `*_locale`、`command`）
  - `sql/updates/hotfixes/4.3.4/2026_12_29_00_hotfixes.sql`（`item_sparse_locale`）
- 详细用法见 `tools/translate/README.md`。要点：
  - 需要本地 OpenAI 兼容接口（默认 `http://127.0.0.1:8080`），默认 16 并发、`--batch-chars 24000`、`--max-output-tokens 6144`；
  - 只补缺失/无中文的字段，已有中文不会覆盖；可用 `--list`、`--jobs`、`--limit`、`--no-apply`、`--dry-run`；
  - 断点缓存在 `tools/translate/cache/translations.sqlite`，生成 SQL 在 `tools/translate/sql/<job>.sql`；二者已 gitignore，需要进仓库的翻译请合并到 `sql/updates/`；
  - `tools/translate/translate_wow.py` 通过 `docker compose` 连接 `tc-database`（可用 `TC_MYSQL_CMD` 覆盖）。

## 开发与提交注意事项

- 保持改动最小、贴合现有风格；C++ 提交前确认镜像能通过 Docker 构建，SQL 改动确认能被 worldserver 正常执行。
- 不要提交 `env/`、`data/`、`sql/tdb/`、`tools/translate/cache/`、`tools/translate/sql/`、`__pycache__/` 或本机路径配置。
- `origin` 指向 `https://github.com/loFei/TrinityCore.git`（push 使用 SSH）；若需同步上游，可 fetch `https://github.com/The-Cataclysm-Preservation-Project/TrinityCore.git` 的 `master` 后 rebase/merge。本仓当前为浅克隆（shallow），需要完整历史时再 `git fetch --unshallow`。
- 改动游戏数据后的本地验证：重启 worldserver，检查 `env/logs/Server.log` 和 `env/logs/DBErrors.log` 是否有加载/更新报错，再进游戏验证对应任务/NPC/物品文本。
