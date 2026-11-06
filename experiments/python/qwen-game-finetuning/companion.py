"""Local conversation with automatic, conservative capture of explicit preferences."""

from datetime import datetime, timezone
from contextlib import nullcontext
import hashlib
import json
from pathlib import Path
import re
import uuid

from conversation_data import clean_message, CORRECTION
from decision_memory import list_records, save_record, recall, memory_context, MEMORY_RULES
from work_context import WorkContext, CONTEXT_RULES, pack_work_context, select_conversation_memories


def capture_feedback(text, store, scope, source):
    text = clean_message(text)
    if not text:
        return {"classification": "excluded", "memory": None}
    ambiguous = bool(re.search(r"할까|아닌가|모르겠|같아|같은데|왜.*(?:했|이렇게)|어떨까", text))
    persistent = bool(re.search(r"앞으로|항상|기본으로|기본은|기억해", text))
    instruction = bool(re.search(r"해줘|해 줘|하지\s*마|쓰지\s*마|넣지\s*마|말고|할게|하자|정했|결정했|유지해", text))
    choice = bool(re.search(r"(?:로|으로)\s*(?:정했|결정했|하자|할게)", text))
    if ambiguous or not ((persistent and instruction) or choice):
        return {"classification": "candidate" if CORRECTION.search(text) or persistent else "conversation", "memory": None}
    reason = None
    marker = next((word for word in ("왜냐하면", "이유는") if word in text), None)
    if marker:
        reason = text.split(marker, 1)[1].strip() or None
    else:
        causal = re.match(r"^(.{3,120}?(?:때문에|위해서|니까))\s", text)
        if causal:
            reason = causal.group(1)
    # Persist the user's literal sentence, not an inferred personality trait.
    identifier = "auto-" + hashlib.sha256(text.encode()).hexdigest()[:24]
    # One deliberately narrow replacement rule; conditional preferences stay distinct.
    if (persistent and not re.search(r"때|경우|에서는", text)
            and re.search(r"답변|설명", text) and re.search(r"짧게|간결|자세히|길게", text)):
        identifier = "auto-response-length"
    existing = list_records(store, scope) if Path(store).is_file() else []
    previous = next((record for record in existing if record["id"] == identifier), None)
    if previous and (previous["quote"] == text or identifier != "auto-response-length"):
        # Do not resurrect a manually retracted memory or overwrite an edited record.
        return {"classification": "already_seen", "memory": None}
    record = {"id": identifier, "scope": scope, "kind": "decision", "statement": text,
              "reason": reason, "reason_quote": reason, "source": source, "quote": text,
              "tags": list(dict.fromkeys(re.findall(r"[A-Za-z_가-힣]{2,20}", text)))[:20]}
    saved = save_record(store, record, previous["version"] if previous else 0,
                        "새로운 명시적 응답 길이 요청으로 갱신" if previous else "")
    return {"classification": "explicit_decision", "memory": saved}


def append_event(path, value):
    with Path(path).open("a", encoding="utf-8") as stream:
        stream.write(json.dumps(value, ensure_ascii=False) + "\n")


def clarification_for(text, classification):
    if classification == "candidate" and re.search(r"내가.*아닌|내\s*생각.*아니|나랑.*안\s*맞|내\s*말.*아니", text):
        return "어떤 표현이나 판단이 네 생각과 다른지 짚어줘. 현재 말만으로 기존 기록의 출처나 네 의도를 바꾸어 해석하지 않고, 네가 원한 방향을 확인한 뒤 반영할게."
    return None


def generation_result(token_ids, eos_token_id, limit):
    ended = bool(token_ids) and token_ids[-1] == eos_token_id
    return {"output_tokens": len(token_ids), "ended_with_eos": ended,
            "finish_reason": "eos" if ended else "length" if len(token_ids) >= limit else "stopped"}


def talk(args, config, load_model):
    context = WorkContext(args.work_context_config) if args.work_context_config else None
    with context if context else nullcontext():
        _talk(args, config, load_model, context)


def _talk(args, config, load_model, context):
    run = Path(args.output or Path(__file__).parent / "runs" / ("talk-" + uuid.uuid4().hex[:12]))
    if run.exists():
        raise FileExistsError(run)
    run.mkdir(parents=True)
    metadata = {"status": "started", "scope": args.scope, "adapter": args.adapter,
                "lab_version": (Path(__file__).parent / "VERSION").read_text(encoding="utf-8").strip(),
                "memory_store": str(Path(args.memory_store).resolve()), "config": config,
                "capture_only": args.capture_only, "work_context_config": args.work_context_config,
                "agent_config": getattr(args, "agent_config", None),
                "max_new_tokens": args.max_new_tokens, "context_tokens": args.context_tokens}
    (run / "run.json").write_text(json.dumps(metadata, ensure_ascii=False, indent=2), encoding="utf-8")
    transcript = run / "conversation.jsonl"
    model = tokenizer = None
    if not args.capture_only:
        model, tokenizer = load_model(config)
        if args.adapter:
            from peft import PeftModel
            model = PeftModel.from_pretrained(model, args.adapter)
        model.eval()
        model.config.use_cache = True
    inputs = None
    if args.input_file:
        inputs = iter(Path(args.input_file).read_text(encoding="utf-8-sig").splitlines())
    history = []
    last_project = None
    event_count = 0
    print(f"Conversation: {run}\nScope: {args.scope}. Enter /exit to stop.", flush=True)
    if context:
        print("작업 맥락 연결됨: /context 확인, /project 목록, /project ID 고정, /project auto 자동, /context off 중지", flush=True)
    agent_config = getattr(args, "agent_config", None)
    if agent_config:
        agent_root = json.loads(Path(agent_config).read_text(encoding="utf-8-sig"))["root"]
        print("파일/빌드 도구 연결됨: /agent 요청내용\n쓰기 대상: " + agent_root, flush=True)
    while True:
        try:
            text = next(inputs) if inputs is not None else input("You> ")
        except (StopIteration, EOFError, KeyboardInterrupt):
            break
        text = text.strip()
        command_name = text.split(maxsplit=1)[0].casefold() if text else ""
        if command_name == "/exit":
            break
        if not text.strip():
            continue
        if command_name == "/agent":
            if not agent_config or args.capture_only:
                print("실행 모델과 --agent-config 설정이 필요합니다.", flush=True)
                continue
            request = clean_message(text[len("/agent"):].strip())
            if not request:
                print("/agent 뒤에 실제 작업 요청을 입력해 주세요.", flush=True)
                continue
            from code_agent import CodeWorkspace, run_agent, model_generator
            task = run / ("agent-" + uuid.uuid4().hex[:12])
            try:
                workspace = CodeWorkspace(agent_config, task)
                result = run_agent(request, workspace, model_generator(model, tokenizer, args.context_tokens, args.max_new_tokens))
                append_event(transcript, {"role": "user", "text": text, "mode": "agent"})
                append_event(transcript, {"role": "assistant", "text": "파일/빌드 실행 결과: " + result["status"],
                                         "mode": "agent", "result_file": str(task / "result.json")})
                event_count += 2
                history.clear()
            except (OSError, ValueError) as error:
                print("Agent error> " + str(error), flush=True)
            continue
        if command_name in {"/context", "/project"}:
            if not context:
                print("--work-context-config 설정으로 실행해야 작업 맥락을 사용할 수 있습니다.", flush=True)
                continue
            command = [part.casefold() for part in text.split()]
            if command == ["/context"]:
                print(json.dumps(context.snapshot(), ensure_ascii=False, indent=2), flush=True)
            elif command in (["/context", "off"], ["/context", "on"]):
                context.set_enabled(command[1] == "on")
                history.clear()  # Old observations must not leak after disabling or changing scope.
                print("작업 맥락 " + command[1], flush=True)
            elif command == ["/project"]:
                print("프로젝트: " + ", ".join(context.projects) + "; auto: 최근 편집기 관측 또는 기본값", flush=True)
            elif len(command) == 2 and command[0] == "/project":
                try:
                    context.select(command[1])
                    history.clear()
                    print("프로젝트 선택: " + command[1], flush=True)
                except ValueError as error:
                    print(str(error), flush=True)
            else:
                print("명령: /context [on|off], /project [ID|auto]", flush=True)
            continue
        if text.startswith("/"):
            print("알 수 없는 명령입니다. /context, /project, /agent 요청내용, /exit를 사용해 주세요.", flush=True)
            continue
        cleaned = clean_message(text)
        if not cleaned:
            print("입력에 비밀정보 또는 지원하지 않는 문맥이 있어 저장/전달하지 않았습니다.", flush=True)
            continue
        source = f"{transcript.resolve()}:{event_count + 1}"
        feedback = capture_feedback(cleaned, args.memory_store, args.scope, source)
        append_event(transcript, {"role": "user", "text": cleaned, "timestamp": datetime.now(timezone.utc).isoformat(), **feedback})
        event_count += 1
        snapshot = context.snapshot(cleaned) if context else None
        if snapshot is not None:
            if snapshot.get("project") != last_project:
                history.clear()
            last_project = snapshot.get("project")
            (run / "context-latest.json").write_text(json.dumps(snapshot, ensure_ascii=False, indent=2), encoding="utf-8")
        if feedback["memory"]:
            print(f"기억에 추가: {feedback['memory']['id']} (이유: {feedback['memory']['reason'] or '미기록'})", flush=True)
        elif feedback["classification"] == "candidate":
            print("정정/질문 후보로 기록했습니다. 확정된 선호로 저장하지 않았습니다.", flush=True)
        if args.capture_only:
            continue
        clarification = clarification_for(cleaned, feedback["classification"])
        if clarification:
            append_event(transcript, {"role": "assistant", "text": clarification,
                                     "response_mode": "clarification", "memories": [], "adapter": args.adapter})
            event_count += 1
            history.extend([{"role": "user", "content": cleaned}, {"role": "assistant", "content": clarification}])
            print("Qwen> " + clarification, flush=True)
            continue
        memories = recall(args.memory_store, args.scope, cleaned) if Path(args.memory_store).is_file() else []
        if context:
            memories = select_conversation_memories(memories, cleaned, snapshot, context.projects)
        system = ("한국어로 간결하게 대화하세요. 사용자의 정정을 반영하되 틀린 사실에 동의하지 마세요. "
                  "질문을 불만으로 단정하지 말고, 모호한 정정은 필요한 부분만 물으세요. "
                  "코드 구현 요청에는 짧게 전제를 밝히고 파일명과 실제 코드를 먼저 제시하세요. "
                  "요청 요약이나 할 일 목록만 반복하지 마세요. 사용자가 계속이라고 하면 직전 잘린 지점부터 이어 쓰세요. "
                  "도구 실행 기능이 없으므로 파일 변경이나 외부 작업을 완료했다고 말하지 마세요.\n" + MEMORY_RULES)
        if agent_config:
            system = system.replace("도구 실행 기능이 없으므로 파일 변경이나 외부 작업을 완료했다고 말하지 마세요.",
                                    "일반 대화에서는 파일을 수정하지 않습니다. 실제 파일 생성/수정/빌드는 /agent 요청내용으로 실행할 수 있다고 안내하세요. 실제 도구 결과 없이 완료했다고 말하지 마세요.")
        context_text, delivered_context = pack_work_context(snapshot, tokenizer, min(1100, args.context_tokens // 3)) if snapshot else ("", None)
        if context_text:
            system += "\n" + CONTEXT_RULES + "\n작업 관측 JSON:\n" + context_text
        def build(selected, recent):
            return [{"role": "system", "content": system + "\n저장된 기록:\n" + memory_context(selected)}, *recent,
                    {"role": "user", "content": cleaned}]
        def encode(messages):
            return tokenizer.apply_chat_template(messages, tokenize=True, add_generation_prompt=True)
        selected = []
        for record in memories:
            if len(encode(build(selected + [record], []))) + args.max_new_tokens <= args.context_tokens:
                selected.append(record)
            if len(selected) == 6:
                break
        recent = history[-6:]
        messages = build(selected, recent)
        while recent and len(encode(messages)) + args.max_new_tokens > args.context_tokens:
            recent = recent[2:]
            messages = build(selected, recent)
        tokens = encode(messages)
        if len(tokens) + args.max_new_tokens > args.context_tokens:
            print("입력 길이가 문맥 한도를 넘었습니다. 질문을 짧게 나눠 주세요.", flush=True)
            continue
        import torch
        ids = torch.tensor([tokens], device=model.device)
        with torch.inference_mode():
            generated = model.generate(input_ids=ids, attention_mask=torch.ones_like(ids), max_new_tokens=args.max_new_tokens,
                                       do_sample=False, pad_token_id=tokenizer.eos_token_id)
        answer = tokenizer.decode(generated[0, len(tokens):], skip_special_tokens=True)
        result = generation_result(generated[0, len(tokens):].tolist(), tokenizer.eos_token_id, args.max_new_tokens)
        append_event(transcript, {"role": "assistant", "text": answer, "input_tokens": len(tokens),
                                 "memories": selected, "adapter": args.adapter, "work_context": delivered_context,
                                 **result})
        event_count += 1
        history.extend([{"role": "user", "content": cleaned}, {"role": "assistant", "content": answer}])
        print("Qwen> " + answer, flush=True)
        if result["finish_reason"] != "eos":
            print(f"[답변이 잘렸습니다: {result['finish_reason']}, {result['output_tokens']}토큰. '계속'을 입력하면 이어서 요청합니다.]", flush=True)
    metadata.update(status="completed", events=event_count)
    (run / "run.json").write_text(json.dumps(metadata, ensure_ascii=False, indent=2), encoding="utf-8")
