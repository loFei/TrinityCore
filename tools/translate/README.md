# WoW 4.3.4 中文本地化工具

调用本地 AI (`http://127.0.0.1:8080`, OpenAI 兼容接口)，把服务端数据库里缺失的 zhCN 文本翻译并写回数据库。

## 特点

- 16 并发（默认 `--workers 16`），按 16k 上下文配置单请求预算（`--batch-chars 24000` + `--max-output-tokens 6144`）
- SQLite 断点缓存：`tools/translate/cache/translations.sqlite`，中断后重跑自动续传
- 占位符保护：`$B/$N/$C/$R/$g male:female;`、`%s/%d/%1$s/%2.2f`、`|cAARRGGBB`、`|H...|h`、`|T...|t`、字面 `\n` 等先替换为 `⟦N⟧` 标记，翻译后原样还原；校验标记数量不一致会自动重试/拆分批次
- 生成 SQL 到 `tools/translate/sql/<job>.sql`，默认直接应用到 `tc-database`
- 只补缺失/无中文的字段；已有中文不会覆盖
- `cache/`、`sql/` 为本地生成产物，已在 `tools/translate/.gitignore` 中忽略；需要随仓库保留的翻译请合并进 `sql/updates/`

## 覆盖率

覆盖 `world` / `hotfixes` 中需要中文的文本表：任务、NPC 名字/头衔、游戏物体名、broadcast_text、creature_text、对话选项、NPC 对话、书籍、兴趣点、训练师、成就奖励邮件、trinity_string、command help、hotfix 物品。

## 用法

```bash
cd /home/necatail/Games/wow-ctm/server

# 查看各任务待翻译字段数（不调用 AI）
python3 tools/translate/translate_wow.py --list

# 小批量冒烟测试，不改数据库
python3 tools/translate/translate_wow.py --jobs creature_name,creature_title --limit 20 --no-apply

# 只翻译某几类并写入数据库
python3 tools/translate/translate_wow.py --jobs quests,creature_name,gameobject_name

# 全量翻译并写回数据库（可随时中断，重跑续传）
python3 tools/translate/translate_wow.py
```

常用参数：

- `--api http://127.0.0.1:8080` / `--model Qwen4-35B-A3B`
- `--workers 16`
- `--batch-chars 24000`、`--max-output-tokens 6144`
- `--no-apply` 只生成 SQL 不写库
- `--dry-run` 只统计不翻译
- `--jobs quests,creature_name` 选择类别

SQL 文件在 `tools/translate/sql/<job>.sql`，也可以手工导入：

```bash
cd /home/necatail/Games/wow-ctm/server
docker compose exec -T tc-database mysql -uroot -ppassword --default-character-set=utf8mb4 world < tools/translate/sql/quests.sql
```

应用后重载或重启 worldserver：

```bash
cd /home/necatail/Games/wow-ctm/server
./apps/docker/tc-down.sh && ./apps/docker/tc-up.sh
```

首次部署时 `tc-db-init` 会导入 TDB 自带的 zhCN 基础翻译；工具补充的翻译行已整理进
`sql/updates/world/4.3.4/2026_12_29_04_world.sql` 和
`sql/updates/hotfixes/4.3.4/2026_12_29_00_hotfixes.sql`，worldserver 启动时会自动执行。
