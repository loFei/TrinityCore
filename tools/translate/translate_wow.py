#!/usr/bin/env python3
"""
Translate WoW 4.3.4 (Cataclysm) server database texts to zhCN using the local
OpenAI-compatible AI at localhost:8080.

- 16 concurrent requests, 16k context per request
- resumable SQLite cache
- protects WoW/printf/color/link placeholders and restores them verbatim
- writes SQL files under tools/translate/sql/ and applies them to MySQL by default

Usage:
  python3 tools/translate/translate_wow.py --list
  python3 tools/translate/translate_wow.py --limit 20 --no-apply        # smoke test
  python3 tools/translate/translate_wow.py --apply                      # all missing texts
  python3 tools/translate/translate_wow.py --jobs quests,creature_name  # subset
"""
from __future__ import annotations

import argparse
import collections
import concurrent.futures
import hashlib
import json
import os
import re
import shlex
import sqlite3
import subprocess
import sys
import time
import urllib.error
import urllib.request
from pathlib import Path

SERVER_DIR = Path(__file__).resolve().parents[2]
TOOLS_DIR = Path(__file__).resolve().parent
CACHE_DB = TOOLS_DIR / "cache" / "translations.sqlite"
SQL_DIR = TOOLS_DIR / "sql"

CJK_RE = re.compile(r"[\u4e00-\u9fff]")
SENTINEL_RE = re.compile(r"⟦(\d+)⟧")

# WoW 4.3.4 placeholders and formatting tokens.
GENDER_RE = re.compile(r"\$([gG])([^;:]*):([^;]*);")
PLACEHOLDER_RE = re.compile(
    "|".join(
        [
            r"\|c[0-9a-fA-F]{8}",          # |cAARRGGBB
            r"\|c%[-0-9.]*[xX]",          # dynamic |c%08x
            r"\|[rR]",                     # color end
            r"\|H[^|]*\|h",               # hyperlink start
            r"\|T[^|]*\|t",               # texture
            r"\|A[^|]*\|a",               # atlas
            r"\|h",
            r"\|n",
            r"</?[A-Za-z][^>]*>",         # HTML tags in page_text
            r"\$[A-Za-z]",                 # $B $N $C $R $g ...
            r"%(?:\d+\$)?[-+#0 ']*\d*(?:\.\d+)?[diuoxXfFeEgGaAcspn%]",
            r"\\[nrt]",                    # literal \n \r \t in DB strings
        ]
    )
)

CATEGORY_HINTS = {
    "quests": "quest text: titles, descriptions, objectives, completion/reward dialogue, NPC quest window text",
    "creature_name": "creature and NPC names (use official WoW zhCN names)",
    "creature_title": "creature/NPC titles and subtitles",
    "creature_female_name": "female creature/NPC names",
    "gameobject_name": "game object names (chests, doors, herbs, ore, signs, etc.)",
    "broadcast_text": "NPC dialogue, gossip, broadcast and overhead text",
    "creature_text": "creature combat yells, says, whispers and emotes",
    "gossip_option": "NPC gossip/quest menu option labels and popup box text",
    "npc_text": "NPC gossip greeting/body text",
    "page_text": "in-game books, letters, scrolls and sign text",
    "points_of_interest": "map points-of-interest names",
    "trainer_greeting": "class/profession trainer greetings",
    "achievement_reward": "achievement reward mail subject and body text",
    "trinity_string": "server UI/system messages (preserve %s %d etc. placeholders)",
    "command_help": "in-game command help text",
    "hotfix_item": "item names and descriptions (use official WoW zhCN item terminology)",
}


def system_prompt(job: str) -> str:
    hint = CATEGORY_HINTS.get(job, "World of Warcraft 4.3.4 game text")
    return (
        "You are a professional Simplified Chinese (zh-CN) game localizer for "
        "World of Warcraft: Cataclysm 4.3.4 (build 15595). "
        f"Translate the values of the input JSON object from English into natural Simplified Chinese. "
        f"Context/category: {hint}. Use official WoW zh-CN terminology and style for WoW 4.3.4. "
        "Protected tokens like ⟦0⟧ are placeholders/formatting codes. Keep every token EXACTLY "
        "as-is: do not translate, delete, duplicate, or change them. You may move tokens to fit "
        "natural Chinese word order. Preserve numbers and meaning. "
        "Return ONLY a valid JSON object with the same keys and translated string values; "
        "no markdown fences, no explanation."
    )


def run_mysql(args: list[str], *, db: str | None = None, sql: str | None = None,
              stdin: str | None = None) -> str:
    base = os.environ.get("TC_MYSQL_CMD")
    cmd = shlex.split(base) if base else [
        "docker", "compose", "exec", "-T", "tc-database",
        "mysql", "-uroot", "-ppassword",
    ]
    cmd += ["--default-character-set=utf8mb4", "-N", "--raw"]
    if sql is not None:
        cmd += ["-e", sql]
    if db:
        cmd.append(db)
    p = subprocess.run(
        cmd, cwd=str(SERVER_DIR), input=stdin if stdin is not None else sql,
        capture_output=True, text=True, encoding="utf-8", errors="replace",
    )
    if p.returncode != 0:
        raise RuntimeError(f"mysql failed ({p.returncode}): {p.stderr.strip()[:2000]}")
    return p.stdout


def query_json(sql: str) -> list[dict]:
    out = run_mysql([], db="world", sql=sql)
    rows = []
    for line in out.splitlines():
        line = line.strip()
        if line:
            rows.append(json.loads(line))
    return rows


def apply_sql(db: str, sql_text: str) -> None:
    run_mysql([], db=db, stdin=sql_text)


def has_cjk(text: str | None) -> bool:
    return bool(text and CJK_RE.search(text))


def sql_str(value: str) -> str:
    value = (
        value.replace("\\", "\\\\")
        .replace("'", "''")
        .replace("\0", "\\0")
        .replace("\r", "\\r")
        .replace("\n", "\\n")
        .replace("\t", "\\t")
    )
    return "'" + value + "'"


def sql_value(value) -> str:
    if value is None:
        return "NULL"
    if isinstance(value, bool):
        return "1" if value else "0"
    if isinstance(value, (int, float)):
        return str(value)
    return sql_str(str(value))


def quote_ident(name: str) -> str:
    return "`" + name.replace("`", "``") + "`"


# ---------------------------------------------------------------------------
# Placeholder protection
# ---------------------------------------------------------------------------

def protect(text: str) -> tuple[str, list[str]]:
    placeholders: list[str] = []

    def token(raw: str) -> str:
        placeholders.append(raw)
        return f"⟦{len(placeholders) - 1}⟧"

    def gender_sub(m: re.Match) -> str:
        # Keep $g / : / ; as protected tokens, but leave the male/female
        # words between them translatable.
        return (
            token(m.group(0)[:2])
            + m.group(2)
            + token(":")
            + m.group(3)
            + token(";")
        )

    out = GENDER_RE.sub(gender_sub, text)
    out = PLACEHOLDER_RE.sub(lambda m: token(m.group(0)), out)
    return out, placeholders


def restore(protected_text: str, placeholders: list[str]) -> str:
    def repl(m: re.Match) -> str:
        idx = int(m.group(1))
        return placeholders[idx]

    return SENTINEL_RE.sub(repl, protected_text)


def tokens_ok(protected_src: str, translated: str) -> bool:
    if "⟦" in SENTINEL_RE.sub("", translated) or "⟧" in SENTINEL_RE.sub("", translated):
        return False
    return collections.Counter(SENTINEL_RE.findall(protected_src)) == collections.Counter(
        SENTINEL_RE.findall(translated)
    )


def valid_final(source: str, translated: str) -> bool:
    if not translated or not translated.strip():
        return False
    if "⟦" in translated or "⟧" in translated:
        return False
    _, ph = protect(source)
    src_plain = source
    for raw in sorted(set(ph), key=len, reverse=True):
        src_plain = src_plain.replace(raw, " ")
    # Reject an English echo when the source actually contains an English word.
    if re.search(r"[A-Za-z]{2,}", src_plain) and not CJK_RE.search(translated):
        return False
    return True


# ---------------------------------------------------------------------------
# AI API
# ---------------------------------------------------------------------------

class AI:
    def __init__(self, base_url: str, model: str | None, timeout: float, max_tokens: int):
        self.base_url = base_url.rstrip("/")
        self.timeout = timeout
        self.max_tokens = max_tokens
        self.model = model or self._detect_model()
        print(f"AI endpoint: {self.base_url}  model: {self.model}", flush=True)

    def _detect_model(self) -> str:
        try:
            with urllib.request.urlopen(self.base_url + "/v1/models", timeout=10) as r:
                data = json.load(r)
            models = data.get("data") or data.get("models") or []
            if models:
                return models[0]["id"]
        except Exception:
            pass
        return "Qwen4-35B-A3B"

    def chat(self, job: str, payload: dict[str, str]) -> tuple[str, str]:
        body = {
            "model": self.model,
            "messages": [
                {"role": "system", "content": system_prompt(job)},
                {"role": "user", "content": json.dumps(payload, ensure_ascii=False)},
            ],
            "temperature": 0.2,
            "top_p": 0.9,
            "max_tokens": self.max_tokens,
            "reasoning_effort": "none",
        }
        req = urllib.request.Request(
            self.base_url + "/v1/chat/completions",
            data=json.dumps(body, ensure_ascii=False).encode("utf-8"),
            headers={"Content-Type": "application/json"},
        )
        with urllib.request.urlopen(req, timeout=self.timeout) as r:
            resp = json.load(r)
        choice = (resp.get("choices") or [{}])[0]
        content = ((choice.get("message") or {}).get("content") or "")
        finish = choice.get("finish_reason") or ""
        return content, finish


def parse_json_object(content: str) -> dict | None:
    content = content.strip()
    if "<|im_start|>" in content or "<|im_end|>" in content:
        return None
    if content.startswith("```"):
        content = re.sub(r"^```(?:json)?\s*", "", content)
        content = re.sub(r"\s*```$", "", content)
    # Strict: the whole response must be a JSON object. Do not fish for an
    # embedded JSON fragment, otherwise an echoed prompt could be accepted.
    if not (content.startswith("{") and content.endswith("}")):
        return None
    try:
        value = json.loads(content)
        return value if isinstance(value, dict) else None
    except Exception:
        return None


def translate_one_batch(ai: AI, job: str, items: list[tuple[str, str]]) -> dict[str, str]:
    """Translate a batch of (source_hash, source) items. Returns hash -> final translation."""
    if not items:
        return {}
    if len(items) > 1:
        # Guard against batches that are too large for output limits: split on retries.
        pass

    protected = []
    for idx, (src_hash, source) in enumerate(items):
        p, ph = protect(source)
        protected.append((str(idx), src_hash, p, ph))

    payload = {idx: p for idx, _, p, _ in protected}
    last_error = None
    for attempt in range(4):
        try:
            content, finish = ai.chat(job, payload)
            if finish == "length":
                if len(items) > 1:
                    mid = len(items) // 2
                    return {
                        **translate_one_batch(ai, job, items[:mid]),
                        **translate_one_batch(ai, job, items[mid:]),
                    }
                raise RuntimeError("single item exceeded max_tokens")
            parsed = parse_json_object(content)
            if parsed is None:
                raise RuntimeError("invalid JSON response")
            good: dict[str, str] = {}
            bad: list[tuple[str, str]] = []
            for idx, src_hash, p, ph in protected:
                val = parsed.get(idx)
                source = dict(items)[src_hash]
                final = restore(val.strip(), ph) if isinstance(val, str) and val.strip() else ""
                if (isinstance(val, str) and val.strip() and tokens_ok(p, val)
                        and valid_final(source, final)):
                    good[src_hash] = final
                else:
                    bad.append((src_hash, source))
            if not bad:
                return good
            if len(items) > 1:
                # Retry only the failed items split into halves.
                mid = max(1, len(bad) // 2)
                good.update(translate_one_batch(ai, job, bad[:mid]))
                good.update(translate_one_batch(ai, job, bad[mid:]))
                return good
            last_error = f"bad response for single item: {content[:300]!r}"
        except Exception as e:
            last_error = e
            if len(items) > 1:
                mid = len(items) // 2
                return {
                    **translate_one_batch(ai, job, items[:mid]),
                    **translate_one_batch(ai, job, items[mid:]),
                }
        time.sleep(min(8, 1.5 * (attempt + 1)))

    print(f"  [WARN] {job}: failed translation for {items[0][0]}: {last_error}", flush=True)
    return {}


# ---------------------------------------------------------------------------
# Cache
# ---------------------------------------------------------------------------

def init_cache() -> sqlite3.Connection:
    CACHE_DB.parent.mkdir(parents=True, exist_ok=True)
    con = sqlite3.connect(CACHE_DB, timeout=60)
    con.execute(
        """
        CREATE TABLE IF NOT EXISTS translations (
            job TEXT NOT NULL,
            src_hash TEXT NOT NULL,
            source TEXT NOT NULL,
            translation TEXT NOT NULL,
            model TEXT,
            updated_at INTEGER,
            PRIMARY KEY (job, src_hash)
        )
        """
    )
    con.commit()
    return con


def load_cache(con: sqlite3.Connection, job: str) -> dict[str, str]:
    rows = con.execute(
        "SELECT src_hash, source, translation FROM translations WHERE job=?", (job,)
    ).fetchall()
    good = {}
    for h, source, translation in rows:
        if valid_final(source, translation):
            good[h] = translation
        else:
            con.execute("DELETE FROM translations WHERE job=? AND src_hash=?", (job, h))
    con.commit()
    return good


def save_cache(con: sqlite3.Connection, job: str, src_hash: str, source: str, translation: str, model: str) -> None:
    con.execute(
        """
        INSERT INTO translations(job, src_hash, source, translation, model, updated_at)
        VALUES (?, ?, ?, ?, ?, ?)
        ON CONFLICT(job, src_hash) DO UPDATE SET
            source=excluded.source,
            translation=excluded.translation,
            model=excluded.model,
            updated_at=excluded.updated_at
        """,
        (job, src_hash, source, translation, model, int(time.time())),
    )
    con.commit()


def src_hash(text: str) -> str:
    return hashlib.sha1(text.encode("utf-8")).hexdigest()


# ---------------------------------------------------------------------------
# Record builders
# ---------------------------------------------------------------------------

def record(job: str, db: str, table: str, keys: dict, column: str, source: str | None,
           mode: str = "upsert") -> dict | None:
    if not source or not source.strip() or has_cjk(source):
        return None
    plain = source.strip()
    if plain.startswith("Doodad_"):
        return None
    if re.fullmatch(r"<[^>]+>", plain):
        return None
    if re.search(r"\[DO NOT LOCALIZE\]|\[DND\]", plain, re.IGNORECASE):
        return None
    # Image-only HTML pages have no translatable text; leave them verbatim.
    if "<" in plain and ">" in plain and not re.search(
        r"[A-Za-z\u4e00-\u9fff]", re.sub(r"<[^>]*>", "", plain)
    ):
        return None
    # Internal command/debug format templates: keep them verbatim.
    if job == "trinity_string":
        if "[OPCODE]" in plain or "[VALUE]" in plain:
            return None
        if re.fullmatch(r"\s*GUID\s*:\s*%[su]\s*", plain):
            return None
        if re.fullmatch(r"\s*%s\s*\(GUID %u\)\s*", plain):
            return None
        if re.fullmatch(r'\s*\|"%s"\[ID:%u\]\(%ux%u\)\|\s*', plain):
            return None
    if plain == "TODO":
        return None
    if len(source) > 12000:
        print(f"  [WARN] {job}: long text ({len(source)} chars) for {keys}; kept whole", flush=True)
    return {
        "job": job, "db": db, "table": table, "keys": keys,
        "column": column, "source": source, "mode": mode,
        "hash": src_hash(source),
    }


def job_quests() -> list[dict]:
    rows = query_json(
        """
        SELECT JSON_OBJECT(
            'ID', q.ID,
            'LogTitle', q.LogTitle,
            'QuestDescription', q.QuestDescription,
            'LogDescription', q.LogDescription,
            'AreaDescription', q.AreaDescription,
            'QuestCompletionLog', q.QuestCompletionLog,
            'OfferRewardText', r.RewardText,
            'RequestItemsText', i.CompletionText,
            'ObjectiveText1', q.ObjectiveText1,
            'ObjectiveText2', q.ObjectiveText2,
            'ObjectiveText3', q.ObjectiveText3,
            'ObjectiveText4', q.ObjectiveText4,
            'QuestGiverTextWindow', q.QuestGiverTextWindow,
            'QuestGiverTargetName', q.QuestGiverTargetName,
            'QuestTurnTextWindow', q.QuestTurnTextWindow,
            'QuestTurnTargetName', q.QuestTurnTargetName,
            'zh_Title', l.Title,
            'zh_Details', l.Details,
            'zh_Objectives', l.Objectives,
            'zh_EndText', l.EndText,
            'zh_CompletedText', l.CompletedText,
            'zh_OfferRewardText', l.OfferRewardText,
            'zh_RequestItemsText', l.RequestItemsText,
            'zh_ObjectiveText1', l.ObjectiveText1,
            'zh_ObjectiveText2', l.ObjectiveText2,
            'zh_ObjectiveText3', l.ObjectiveText3,
            'zh_ObjectiveText4', l.ObjectiveText4,
            'zh_QuestGiverTextWindow', l.QuestGiverTextWindow,
            'zh_QuestGiverTargetName', l.QuestGiverTargetName,
            'zh_QuestTurnTextWindow', l.QuestTurnTextWindow,
            'zh_QuestTurnTargetName', l.QuestTurnTargetName
        )
        FROM quest_template q
        LEFT JOIN quest_offer_reward r ON r.ID = q.ID
        LEFT JOIN quest_request_items i ON i.ID = q.ID
        LEFT JOIN quest_template_locale l ON l.ID = q.ID AND l.locale = 'zhCN'
        """
    )
    # locale column -> base field (columns follow ObjectMgr::LoadQuestLocales)
    mapping = {
        "Title": "LogTitle",
        "Details": "QuestDescription",
        "Objectives": "LogDescription",
        # ObjectMgr reads the EndText column into QuestLocale::AreaDescription
        "EndText": "AreaDescription",
        "CompletedText": "QuestCompletionLog",
        "OfferRewardText": "OfferRewardText",
        "RequestItemsText": "RequestItemsText",
        "ObjectiveText1": "ObjectiveText1",
        "ObjectiveText2": "ObjectiveText2",
        "ObjectiveText3": "ObjectiveText3",
        "ObjectiveText4": "ObjectiveText4",
        "QuestGiverTextWindow": "QuestGiverTextWindow",
        "QuestGiverTargetName": "QuestGiverTargetName",
        "QuestTurnTextWindow": "QuestTurnTextWindow",
        "QuestTurnTargetName": "QuestTurnTargetName",
    }
    out = []
    for row in rows:
        qid = int(row["ID"])
        for col, base in mapping.items():
            if has_cjk(row.get("zh_" + col)):
                continue
            rec = record("quests", "world", "quest_template_locale",
                         {"ID": qid, "locale": "zhCN"}, col, row.get(base))
            if rec:
                out.append(rec)
    return out


def job_creature_name() -> list[dict]:
    rows = query_json(
        """
        SELECT JSON_OBJECT('entry', c.entry, 'name', c.name, 'zh', l.Name)
        FROM creature_template c
        LEFT JOIN creature_template_locale l ON l.entry = c.entry AND l.locale = 'zhCN'
        WHERE c.name <> '' AND NOT (COALESCE(l.Name, '') REGEXP '[一-龥]')
        """
    )
    return [
        r for row in rows
        if (r := record("creature_name", "world", "creature_template_locale",
                        {"entry": int(row["entry"]), "locale": "zhCN"}, "Name", row.get("name")))
    ]


def job_creature_title() -> list[dict]:
    rows = query_json(
        """
        SELECT JSON_OBJECT('entry', c.entry, 'title', c.subname, 'zh', l.Title)
        FROM creature_template c
        LEFT JOIN creature_template_locale l ON l.entry = c.entry AND l.locale = 'zhCN'
        WHERE c.subname <> '' AND NOT (COALESCE(l.Title, '') REGEXP '[一-龥]')
        """
    )
    return [
        r for row in rows
        if (r := record("creature_title", "world", "creature_template_locale",
                        {"entry": int(row["entry"]), "locale": "zhCN"}, "Title", row.get("title")))
    ]


def job_creature_female_name() -> list[dict]:
    rows = query_json(
        """
        SELECT JSON_OBJECT('entry', c.entry, 'name', c.femaleName, 'zh', l.FemaleName)
        FROM creature_template c
        LEFT JOIN creature_template_locale l ON l.entry = c.entry AND l.locale = 'zhCN'
        WHERE c.femaleName <> '' AND NOT (COALESCE(l.FemaleName, '') REGEXP '[一-龥]')
        """
    )
    return [
        r for row in rows
        if (r := record("creature_female_name", "world", "creature_template_locale",
                        {"entry": int(row["entry"]), "locale": "zhCN"}, "FemaleName", row.get("name")))
    ]


def job_gameobject_name() -> list[dict]:
    rows = query_json(
        """
        SELECT JSON_OBJECT('entry', g.entry, 'name', g.name, 'zh', l.Name)
        FROM gameobject_template g
        LEFT JOIN gameobject_template_locale l ON l.entry = g.entry AND l.locale = 'zhCN'
        WHERE g.name <> '' AND NOT (COALESCE(l.Name, '') REGEXP '[一-龥]')
        """
    )
    return [
        r for row in rows
        if (r := record("gameobject_name", "world", "gameobject_template_locale",
                        {"entry": int(row["entry"]), "locale": "zhCN"}, "Name", row.get("name")))
    ]


def job_broadcast_text() -> list[dict]:
    rows = query_json(
        """
        SELECT JSON_OBJECT(
            'ID', b.ID, 'Text', b.Text, 'zh_Text', l.Text,
            'Text1', b.Text1, 'zh_Text1', l.Text1
        )
        FROM broadcast_text b
        LEFT JOIN broadcast_text_locale l ON l.ID = b.ID AND l.locale = 'zhCN'
        WHERE (b.Text <> '' AND NOT (COALESCE(l.Text, '') REGEXP '[一-龥]'))
           OR (b.Text1 <> '' AND NOT (COALESCE(l.Text1, '') REGEXP '[一-龥]'))
        """
    )
    out = []
    for row in rows:
        bid = int(row["ID"])
        for col in ("Text", "Text1"):
            if has_cjk(row.get("zh_" + col)):
                continue
            rec = record("broadcast_text", "world", "broadcast_text_locale",
                         {"ID": bid, "locale": "zhCN"}, col, row.get(col))
            if rec:
                out.append(rec)
    return out


def job_creature_text() -> list[dict]:
    rows = query_json(
        """
        SELECT JSON_OBJECT('CreatureID', ct.CreatureID, 'GroupID', ct.GroupID,
                           'ID', ct.ID, 'Text', ct.Text, 'zh', l.Text)
        FROM creature_text ct
        LEFT JOIN creature_text_locale l
          ON l.CreatureID = ct.CreatureID AND l.GroupID = ct.GroupID
         AND l.ID = ct.ID AND l.Locale = 'zhCN'
        WHERE ct.Text <> ''
          AND NOT (COALESCE(l.Text, '') REGEXP '[一-龥]')
          AND (ct.BroadcastTextId = 0 OR NOT EXISTS (
                SELECT 1 FROM broadcast_text b WHERE b.ID = ct.BroadcastTextId))
        """
    )
    return [
        r for row in rows
        if (r := record("creature_text", "world", "creature_text_locale",
                        {"CreatureID": int(row["CreatureID"]), "GroupID": int(row["GroupID"]),
                         "ID": int(row["ID"]), "Locale": "zhCN"}, "Text", row.get("Text")))
    ]


def job_gossip_option() -> list[dict]:
    rows = query_json(
        """
        SELECT JSON_OBJECT(
            'MenuID', g.MenuID, 'OptionID', g.OptionID,
            'OptionText', g.OptionText, 'zh_opt', l.OptionText,
            'BoxText', g.BoxText, 'zh_box', l.BoxText,
            'has_opt_bct', g.OptionBroadcastTextID <> 0 AND EXISTS (
                SELECT 1 FROM broadcast_text b WHERE b.ID = g.OptionBroadcastTextID),
            'has_box_bct', g.BoxBroadcastTextID <> 0 AND EXISTS (
                SELECT 1 FROM broadcast_text b WHERE b.ID = g.BoxBroadcastTextID)
        )
        FROM gossip_menu_option g
        LEFT JOIN gossip_menu_option_locale l
          ON l.MenuID = g.MenuID AND l.OptionID = g.OptionID AND l.Locale = 'zhCN'
        """
    )
    out = []
    for row in rows:
        keys = {"MenuID": int(row["MenuID"]), "OptionID": int(row["OptionID"]), "Locale": "zhCN"}
        if not row.get("has_opt_bct") and not has_cjk(row.get("zh_opt")):
            rec = record("gossip_option", "world", "gossip_menu_option_locale",
                         keys, "OptionText", row.get("OptionText"))
            if rec:
                out.append(rec)
        if row.get("BoxText") and not row.get("has_box_bct") and not has_cjk(row.get("zh_box")):
            rec = record("gossip_option", "world", "gossip_menu_option_locale",
                         keys, "BoxText", row.get("BoxText"))
            if rec:
                out.append(rec)
    return out


def job_npc_text() -> list[dict]:
    fields = [f"text{i}_{g}" for i in range(8) for g in (0, 1)]
    json_parts = ["'ID', n.ID"] + [f"'{f}', n.{f}" for f in fields] + [f"'zh_{f}', l.{f}" for f in fields]
    where = " OR ".join(
        f"(n.{f} <> '' AND NOT (COALESCE(l.{f}, '') REGEXP '[一-龥]'))" for f in fields
    )
    sql = f"""
        SELECT JSON_OBJECT({', '.join(json_parts)})
        FROM npc_text n
        LEFT JOIN npc_text_locale l ON l.ID = n.ID AND l.Locale = 'zhCN'
        WHERE {where}
    """
    rows = query_json(sql)
    out = []
    for row in rows:
        nid = int(row["ID"])
        for f in fields:
            if has_cjk(row.get("zh_" + f)):
                continue
            col = f[0].upper() + f[1:]  # Text0_0 ... Text7_1
            rec = record("npc_text", "world", "npc_text_locale",
                         {"ID": nid, "Locale": "zhCN"}, col, row.get(f))
            if rec:
                out.append(rec)
    return out


def job_page_text() -> list[dict]:
    rows = query_json(
        """
        SELECT JSON_OBJECT('ID', p.ID, 'Text', p.Text, 'zh', l.Text)
        FROM page_text p
        LEFT JOIN page_text_locale l ON l.ID = p.ID AND l.locale = 'zhCN'
        WHERE p.Text <> '' AND NOT (COALESCE(l.Text, '') REGEXP '[一-龥]')
        """
    )
    return [
        r for row in rows
        if (r := record("page_text", "world", "page_text_locale",
                        {"ID": int(row["ID"]), "locale": "zhCN"}, "Text", row.get("Text")))
    ]


def job_points_of_interest() -> list[dict]:
    rows = query_json(
        """
        SELECT JSON_OBJECT('ID', p.ID, 'Name', p.Name, 'zh', l.Name)
        FROM points_of_interest p
        LEFT JOIN points_of_interest_locale l ON l.ID = p.ID AND l.locale = 'zhCN'
        WHERE p.Name <> '' AND NOT (COALESCE(l.Name, '') REGEXP '[一-龥]')
        """
    )
    return [
        r for row in rows
        if (r := record("points_of_interest", "world", "points_of_interest_locale",
                        {"ID": int(row["ID"]), "locale": "zhCN"}, "Name", row.get("Name")))
    ]


def job_trainer_greeting() -> list[dict]:
    rows = query_json(
        """
        SELECT JSON_OBJECT('Id', t.Id, 'Greeting', t.Greeting, 'zh', l.Greeting_lang)
        FROM trainer t
        LEFT JOIN trainer_locale l ON l.Id = t.Id AND l.locale = 'zhCN'
        WHERE t.Greeting <> '' AND NOT (COALESCE(l.Greeting_lang, '') REGEXP '[一-龥]')
        """
    )
    return [
        r for row in rows
        if (r := record("trainer_greeting", "world", "trainer_locale",
                        {"Id": int(row["Id"]), "locale": "zhCN"}, "Greeting_lang", row.get("Greeting")))
    ]


def job_achievement_reward() -> list[dict]:
    rows = query_json(
        """
        SELECT JSON_OBJECT(
            'ID', a.ID, 'Subject', a.Subject, 'Text', a.Text,
            'zh_Subject', l.Subject, 'zh_Text', l.Text
        )
        FROM achievement_reward a
        LEFT JOIN achievement_reward_locale l ON l.ID = a.ID AND l.Locale = 'zhCN'
        """
    )
    out = []
    for row in rows:
        aid = int(row["ID"])
        for col in ("Subject", "Text"):
            if has_cjk(row.get("zh_" + col)):
                continue
            rec = record("achievement_reward", "world", "achievement_reward_locale",
                         {"ID": aid, "Locale": "zhCN"}, col, row.get(col))
            if rec:
                out.append(rec)
    return out


def job_trinity_string() -> list[dict]:
    rows = query_json(
        """
        SELECT JSON_OBJECT('entry', entry, 'text', content_default, 'zh', content_loc4)
        FROM trinity_string
        WHERE content_default <> '' AND NOT (COALESCE(content_loc4, '') REGEXP '[一-龥]')
        """
    )
    out = []
    for row in rows:
        rec = record("trinity_string", "world", "trinity_string",
                     {"entry": int(row["entry"])}, "content_loc4", row.get("text"), mode="update")
        if rec:
            out.append(rec)
    return out


def job_command_help() -> list[dict]:
    rows = query_json(
        """
        SELECT JSON_OBJECT('name', name, 'help', help)
        FROM command
        WHERE help <> '' AND NOT (help REGEXP '[一-龥]')
        """
    )
    out = []
    for row in rows:
        rec = record("command_help", "world", "command",
                     {"name": row["name"]}, "help", row.get("help"), mode="update")
        if rec:
            out.append(rec)
    return out


def job_hotfix_item() -> list[dict]:
    base_fields = ["Display", "Description", "Display1", "Display2", "Display3"]
    json_parts = ["'ID', i.ID"] + [f"'{f}', i.{f}" for f in base_fields] + []
    # Add locale columns via COALESCE (locale column has _lang suffix)
    select_parts = ["i.ID AS ID"]
    for f in base_fields:
        select_parts.append(f"i.{f} AS `{f}`")
        select_parts.append(f"COALESCE(l.`{f}_lang`, '') AS `zh_{f}`")
    sql = f"""
        SELECT JSON_OBJECT({', '.join(["'ID', ID"] + [f"'{f}', `{f}`" for f in base_fields]
                                       + [f"'zh_{f}', `zh_{f}`" for f in base_fields])})
        FROM (
            SELECT {', '.join(select_parts)}
            FROM hotfixes.item_sparse i
            LEFT JOIN hotfixes.item_sparse_locale l ON l.ID = i.ID AND l.locale = 'zhCN'
        ) x
    """
    rows = query_json(sql)
    out = []
    for row in rows:
        iid = int(row["ID"])
        for f in base_fields:
            if has_cjk(row.get("zh_" + f)):
                continue
            rec = record("hotfix_item", "hotfixes", "item_sparse_locale",
                         {"ID": iid, "locale": "zhCN"}, f + "_lang", row.get(f))
            if rec:
                out.append(rec)
    return out


JOBS = {
    "quests": job_quests,
    "creature_name": job_creature_name,
    "creature_title": job_creature_title,
    "creature_female_name": job_creature_female_name,
    "gameobject_name": job_gameobject_name,
    "broadcast_text": job_broadcast_text,
    "creature_text": job_creature_text,
    "gossip_option": job_gossip_option,
    "npc_text": job_npc_text,
    "page_text": job_page_text,
    "points_of_interest": job_points_of_interest,
    "trainer_greeting": job_trainer_greeting,
    "achievement_reward": job_achievement_reward,
    "trinity_string": job_trinity_string,
    "command_help": job_command_help,
    "hotfix_item": job_hotfix_item,
}


# ---------------------------------------------------------------------------
# Runner
# ---------------------------------------------------------------------------

def make_batches(items: list[tuple[str, str]], max_chars: int) -> list[list[tuple[str, str]]]:
    batches, cur, cur_len = [], [], 0
    for h, source in items:
        # rough overhead for JSON key/quotes/commas
        add = len(source.encode("utf-8")) + 32
        if cur and cur_len + add > max_chars:
            batches.append(cur)
            cur, cur_len = [], 0
        cur.append((h, source))
        cur_len += add
    if cur:
        batches.append(cur)
    return batches


def build_sql(job: str, records: list[dict], translations: dict[str, str]) -> tuple[str, str] | None:
    grouped: dict[tuple, dict] = {}
    for rec in records:
        tr = translations.get(rec["hash"])
        if tr is None:
            continue
        gkey = (rec["db"], rec["table"], rec["mode"], tuple(rec["keys"].items()))
        g = grouped.setdefault(gkey, {"db": rec["db"], "table": rec["table"],
                                      "mode": rec["mode"], "keys": rec["keys"], "values": {}})
        g["values"][rec["column"]] = tr

    if not grouped:
        return None

    by_db_table: dict[tuple[str, str], list[dict]] = {}
    for g in grouped.values():
        by_db_table.setdefault((g["db"], g["table"]), []).append(g)

    # All normal jobs are single-db; if mixed, write world file only (none currently).
    dbs = {db for db, _ in by_db_table}
    db = next(iter(dbs)) if len(dbs) == 1 else "world"
    lines = ["SET NAMES utf8mb4;", "START TRANSACTION;"]
    for (gdb, table), groups in by_db_table.items():
        for g in groups:
            keys = g["keys"]
            cols = g["values"]
            if g["mode"] == "update":
                sets = ", ".join(f"{quote_ident(c)} = {sql_str(v)}" for c, v in cols.items())
                where = " AND ".join(f"{quote_ident(k)} = {sql_value(v)}" for k, v in keys.items())
                lines.append(f"UPDATE {quote_ident(table)} SET {sets} WHERE {where};")
            else:
                all_cols = list(keys.keys()) + list(cols.keys())
                all_vals = [sql_value(v) for v in keys.values()] + [sql_str(v) for v in cols.values()]
                upd = ", ".join(f"{quote_ident(c)} = VALUES({quote_ident(c)})" for c in cols)
                lines.append(
                    f"INSERT INTO {quote_ident(table)} "
                    f"({', '.join(quote_ident(c) for c in all_cols)}) "
                    f"VALUES ({', '.join(all_vals)}) "
                    f"ON DUPLICATE KEY UPDATE {upd};"
                )
    lines.append("COMMIT;")
    return db, "\n".join(lines) + "\n"


def process_job(job: str, args, ai: AI, con: sqlite3.Connection, model: str) -> None:
    t0 = time.time()
    print(f"\n=== job: {job} ===", flush=True)
    records = JOBS[job]()
    print(f"  pending fields: {len(records)} (extract {time.time() - t0:.1f}s)", flush=True)
    if args.limit and len(records) > args.limit:
        records = records[:args.limit]
        print(f"  limited to: {len(records)}", flush=True)
    if not records:
        print("  nothing to do", flush=True)
        return

    cache = load_cache(con, job)
    unique: dict[str, str] = {}
    for rec in records:
        unique.setdefault(rec["hash"], rec["source"])
    missing = [(h, s) for h, s in unique.items() if h not in cache]
    print(f"  unique texts: {len(unique)}, cached: {len(unique) - len(missing)}, to translate: {len(missing)}",
          flush=True)
    if args.dry_run:
        return

    batches = make_batches(missing, args.batch_chars)
    print(f"  batches: {len(batches)}, concurrency: {args.workers}, "
          f"max output tokens: {args.max_output_tokens}", flush=True)
    done_items = 0
    translations = dict(cache)

    if batches:
        t1 = time.time()
        with concurrent.futures.ThreadPoolExecutor(max_workers=args.workers) as pool:
            future_map = {
                pool.submit(translate_one_batch, ai, job, batch): batch for batch in batches
            }
            for fut in concurrent.futures.as_completed(future_map):
                batch = future_map[fut]
                try:
                    result = fut.result()
                except Exception as e:
                    print(f"  [ERROR] batch failed ({len(batch)} items): {e}", flush=True)
                    result = {}
                for h, tr in result.items():
                    src = unique.get(h)
                    if src is not None:
                        save_cache(con, job, h, src, tr, model)
                        translations[h] = tr
                done_items += len(batch)
                if done_items % max(1, args.progress_every) < len(batch) or done_items >= len(missing):
                    elapsed = max(0.1, time.time() - t1)
                    rate = done_items / elapsed
                    print(f"  progress: {done_items}/{len(missing)} texts  "
                          f"({rate:.1f} texts/s, {elapsed:.0f}s)", flush=True)

    missing_after = sum(1 for h, _ in unique.items() if h not in translations)
    if missing_after:
        print(f"  [WARN] {missing_after} texts still untranslated (will be left untouched)", flush=True)

    built = build_sql(job, records, translations)
    if not built:
        print("  no SQL generated", flush=True)
        return
    db, sql_text = built
    SQL_DIR.mkdir(parents=True, exist_ok=True)
    sql_path = SQL_DIR / f"{job}.sql"
    sql_path.write_text(sql_text, encoding="utf-8")
    print(f"  SQL written: {sql_path} ({len(sql_text):,} bytes)", flush=True)
    if args.apply:
        apply_sql(db, sql_text)
        print(f"  applied to database `{db}`", flush=True)
    print(f"  done in {time.time() - t0:.1f}s", flush=True)


def parse_args(argv=None):
    parser = argparse.ArgumentParser(description="Translate WoW 4.3.4 DB texts to zhCN using local AI.")
    parser.add_argument("--api", default=os.environ.get("TC_AI_API", "http://127.0.0.1:8080"),
                        help="OpenAI-compatible API base URL (default http://127.0.0.1:8080)")
    parser.add_argument("--model", default=os.environ.get("TC_AI_MODEL"),
                        help="model id (default: auto-detect from /v1/models)")
    parser.add_argument("--workers", type=int, default=16, help="concurrent requests (default 16)")
    parser.add_argument("--batch-chars", type=int, default=24000,
                        help="max source chars per request (keeps request+output within 16k context)")
    parser.add_argument("--max-output-tokens", type=int, default=6144,
                        help="max_tokens per request (default 6144; total context <= 16384)")
    parser.add_argument("--timeout", type=float, default=300.0, help="HTTP timeout seconds")
    parser.add_argument("--jobs", default="all",
                        help="comma-separated job names, or 'all' (use --list to see jobs)")
    parser.add_argument("--limit", type=int, default=0, help="limit pending fields per job (smoke test)")
    parser.add_argument("--apply", dest="apply", action="store_true", default=True,
                        help="apply generated SQL to MySQL (default)")
    parser.add_argument("--no-apply", dest="apply", action="store_false",
                        help="only write SQL files, do not modify DB")
    parser.add_argument("--dry-run", action="store_true", help="extract/filter only, no AI calls")
    parser.add_argument("--list", action="store_true", help="list jobs and pending field counts")
    parser.add_argument("--progress-every", type=int, default=400,
                        help="print progress every N completed texts")
    return parser.parse_args(argv)


def main(argv=None) -> int:
    args = parse_args(argv)

    if args.list:
        print(f"{'job':24s} {'pending_fields':>14s} {'unique_texts':>13s}")
        total_fields = total_unique = 0
        con = init_cache()
        for job in JOBS:
            recs = JOBS[job]()
            uniq = {r["hash"] for r in recs}
            cache = load_cache(con, job)
            pending = len([h for h in uniq if h not in cache])
            print(f"{job:24s} {len(recs):14d} {pending:13d}")
            total_fields += len(recs)
            total_unique += pending
        print(f"{'TOTAL':24s} {total_fields:14d} {total_unique:13d}")
        return 0

    job_names = list(JOBS) if args.jobs == "all" else [j.strip() for j in args.jobs.split(",") if j.strip()]
    unknown = [j for j in job_names if j not in JOBS]
    if unknown:
        print(f"Unknown job(s): {', '.join(unknown)}. Use --list.", file=sys.stderr)
        return 2

    ai = AI(args.api, args.model, args.timeout, args.max_output_tokens)
    con = init_cache()
    t0 = time.time()
    for job in job_names:
        process_job(job, args, ai, con, ai.model)
    print(f"\nAll done in {time.time() - t0:.1f}s", flush=True)
    con.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
