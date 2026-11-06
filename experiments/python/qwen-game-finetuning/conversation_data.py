"""Import local conversation messages; never import reasoning, tools or system prompts."""

import hashlib
import json
from pathlib import Path
import re

INJECTED = ("# AGENTS.md", "<environment_context>", "<system-reminder>", "<external_codex_apps_", "<permissions", "<skills_instructions>")
SECRET = re.compile(r"sk-[A-Za-z0-9_-]{16,}|(?:Bearer\s+)[A-Za-z0-9_.-]{16,}|-----BEGIN .*PRIVATE KEY-----|(?:password|api_key|access_token|secret_key)\s*[:=]\s*[\"']?[^\s\"']{6,}", re.I)
CORRECTION = re.compile(r"아니|아닌|말고|말라|하지마|하지 마|내가.*(?:원한|말한|한게|한 게)|왜.*(?:했|한거|한 거|넣|바꿨)|원문|그대로|담당|직접.*(?:작성|구현)|너무.*(?:길|많)|간단|간결|내.*(?:생각|경험)|멋대로|확인.*(?:묻|그만)")


def clean_message(text):
    text = text.strip()
    if "## My request:" in text:
        text = text.split("## My request:", 1)[1].strip()
    text = re.sub(r"<image\b[^>]*>[\s\S]*?</image>", "", text).strip()
    if not text or len(text) > 16000 or any(marker in text for marker in INJECTED):
        return None
    if SECRET.search(text):
        return None
    if "<send_user_message_question_reply>" in text:
        try:
            rows = json.loads(text.split(">", 1)[1].rsplit("</", 1)[0])
            text = "\n".join(str(row["answer"]) for row in rows)
        except (ValueError, KeyError, TypeError):
            return None
    return text


def read_conversation(path):
    messages, errors = [], 0
    thread, cwd = path.stem, ""
    # Snapshot the length so an actively written file cannot grow this import forever.
    length = path.stat().st_size
    with path.open("rb") as stream:
        line_number = 0
        while stream.tell() < length:
            raw = stream.readline()
            line_number += 1
            try:
                row = json.loads(raw)
            except (ValueError, UnicodeDecodeError):
                errors += 1
                continue
            payload = row.get("payload", {})
            if row.get("role") in ("user", "assistant") and isinstance(row.get("text"), str):
                # Native companion transcript, including candidate corrections.
                text = clean_message(row["text"])
                if text:
                    native_thread = "companion-" + path.parent.name
                    key = hashlib.sha256((native_thread + row["role"] + text).encode()).hexdigest()
                    messages.append({"id": key, "thread": native_thread, "cwd": "", "role": row["role"], "text": text,
                                     "timestamp": row.get("timestamp"), "source": f"{path}:{line_number}"})
                continue
            if row.get("type") == "session_meta":
                thread = payload.get("id", thread)
                cwd = payload.get("cwd", "")
            if row.get("type") != "response_item" or payload.get("type") != "message":
                continue
            role = payload.get("role")
            if role not in ("user", "assistant"):
                continue
            if role == "assistant" and payload.get("phase") not in (None, "final", "final_answer"):
                continue
            blocks = [item.get("text", "") for item in payload.get("content", [])
                      if item.get("type") in ("input_text", "output_text", "text")]
            # User context attachments may be separate blocks; reject only those blocks.
            cleaned = [value for block in blocks if (value := clean_message(block))]
            if not cleaned:
                continue
            text = "\n".join(cleaned)
            key = hashlib.sha256((thread + role + text).encode()).hexdigest()
            messages.append({"id": key, "thread": thread, "cwd": cwd, "role": role, "text": text,
                             "timestamp": row.get("timestamp"), "source": f"{path}:{line_number}"})
    return messages, errors


def collect(root, output):
    root, output = Path(root).resolve(), Path(output).resolve()
    if output.is_relative_to(root):
        raise ValueError("Collection output must be outside the source directory")
    if output.exists():
        raise FileExistsError(output)
    files = sorted(root.rglob("*.jsonl"))
    if not files:
        raise ValueError("No conversation JSONL files found")
    messages, seen, errors, manifest = [], set(), 0, []
    candidates = []
    for path in files:
        rows, failed = read_conversation(path)
        errors += failed
        manifest.append({"path": str(path), "bytes": path.stat().st_size, "messages": len(rows), "parse_errors": failed})
        previous = ""
        for index, row in enumerate(rows):
            if row["id"] in seen:
                continue
            seen.add(row["id"])
            messages.append(row)
            if row["role"] == "user" and CORRECTION.search(row["text"]):
                following = rows[index + 1] if index + 1 < len(rows) else None
                candidates.append({**row, "previous_answer": previous[-2500:],
                                   "following_answer": following["text"][:2500] if following and following["role"] == "assistant" else None,
                                   "status": "candidate_only", "accepted_by_user": False})
            if row["role"] == "assistant":
                previous = row["text"]
    output.mkdir(parents=True)
    for name, rows in (("messages.jsonl", messages), ("correction-candidates.jsonl", candidates)):
        with (output / name).open("x", encoding="utf-8") as stream:
            for row in rows:
                stream.write(json.dumps(row, ensure_ascii=False) + "\n")
    report = {"local_files": len(files), "threads": len({row["thread"] for row in messages}),
              "user_messages": sum(row["role"] == "user" for row in messages),
              "assistant_final_messages": sum(row["role"] == "assistant" for row in messages),
              "correction_candidates": len(candidates), "parse_errors": errors,
              "scope": "Local cached Codex response_item messages only; not all account history",
              "excluded": "system/developer, tools, reasoning, commentary, injected context, likely credential-containing messages",
              "files": manifest}
    (output / "collection.json").write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
    return {key: value for key, value in report.items() if key != "files"}
