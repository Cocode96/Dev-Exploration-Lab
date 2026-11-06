"""Local Qwen QLoRA experiment. Example data verifies execution, not game ability."""

import argparse
import hashlib
import importlib.metadata
import json
import math
import os
import platform
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent
os.environ.setdefault("HF_HOME", str(ROOT / ".cache/huggingface"))
os.environ.setdefault("HF_HUB_DISABLE_TELEMETRY", "1")
os.environ.setdefault("HF_HUB_DISABLE_XET", "1")


def read_data(path):
    rows, seen = [], set()
    for number, line in enumerate(Path(path).read_text(encoding="utf-8-sig").splitlines(), 1):
        if not line.strip():
            continue
        try:
            row = json.loads(line)
        except json.JSONDecodeError as error:
            raise ValueError(f"{path}:{number}: invalid JSON: {error.msg}") from error
        if not isinstance(row, dict):
            raise ValueError(f"{path}:{number}: expected a JSON object")
        for key in ("prompt", "completion"):
            if not isinstance(row.get(key), str) or not row[key].strip():
                raise ValueError(f"{path}:{number}: {key} must be a nonempty string")
        normalized = row["prompt"].strip()
        if normalized in seen:
            raise ValueError(f"{path}:{number}: duplicate prompt")
        seen.add(normalized)
        rows.append(row)
    if not rows:
        raise ValueError(f"{path}: empty dataset")
    return rows


def validate_split(train, evaluation):
    overlap = {r["prompt"].strip() for r in train} & {r["prompt"].strip() for r in evaluation}
    if overlap:
        raise ValueError("Training and evaluation contain the same prompt")
    train_threads = {row["source_thread"] for row in train if row.get("source_thread")}
    eval_threads = {row["source_thread"] for row in evaluation if row.get("source_thread")}
    if train_threads & eval_threads:
        raise ValueError("Training and evaluation share a source conversation")


def save_json(path, value):
    Path(path).write_text(json.dumps(value, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


def versions():
    result = {"lab": (ROOT / "VERSION").read_text(encoding="utf-8").strip(),
              "python": platform.python_version()}
    for name in ("torch", "transformers", "trl", "peft", "bitsandbytes", "accelerate", "datasets"):
        try:
            result[name] = importlib.metadata.version(name)
        except importlib.metadata.PackageNotFoundError:
            result[name] = None
    return result


def load_model(config):
    import torch
    from transformers import AutoModelForCausalLM, AutoTokenizer, BitsAndBytesConfig
    from huggingface_hub import snapshot_download

    if not torch.cuda.is_available():
        raise RuntimeError("CUDA GPU unavailable; run the doctor command first")
    snapshot = snapshot_download(repo_id=config["model"], revision=config["revision"],
                                 allow_patterns=["*.json", "*.safetensors", "*.txt", "*.model", "*.jinja", "LICENSE"])
    dtype = torch.bfloat16 if torch.cuda.is_bf16_supported() else torch.float16
    model = AutoModelForCausalLM.from_pretrained(
        snapshot, device_map={"": 0}, dtype=dtype, trust_remote_code=False,
        quantization_config=BitsAndBytesConfig(load_in_4bit=True, bnb_4bit_quant_type="nf4",
                                               bnb_4bit_use_double_quant=True, bnb_4bit_compute_dtype=dtype),
        attn_implementation="sdpa",
    )
    tokenizer = AutoTokenizer.from_pretrained(snapshot, trust_remote_code=False)
    return model, tokenizer


def make_dataset(rows, tokenizer, max_length):
    from datasets import Dataset

    formatted = []
    for index, row in enumerate(rows, 1):
        item = {
            "prompt": [{"role": "user", "content": row["prompt"]}],
            "completion": [{"role": "assistant", "content": row["completion"]}],
        }
        tokens = tokenizer.apply_chat_template(item["prompt"] + item["completion"], tokenize=True)
        if len(tokens) > max_length:
            raise ValueError(f"Example {index}: {len(tokens)} tokens exceeds {max_length}; shorten the task, not the answer")
        formatted.append(item)
    return Dataset.from_list(formatted)


def train(args, config):
    data_path = ROOT / "data/smoke.jsonl" if args.command == "smoke" else Path(args.data)
    rows = read_data(data_path)
    evaluation = read_data(args.eval_data) if args.eval_data else None
    if evaluation:
        validate_split(rows, evaluation)
    if args.command == "train" and any(r.get("synthetic_smoke") for r in rows):
        raise ValueError("Example data is for the smoke command only; supply reviewed training data")
    output = Path(args.output)
    # Never overwrite previous checkpoints or user training results.
    output.mkdir(parents=True, exist_ok=False)
    save_json(output / "run.json", {"status": "started", "mode": args.command, "config": config,
              "data_sha256": hashlib.sha256(data_path.read_bytes()).hexdigest(), "examples": len(rows)})
    model, tokenizer = load_model(config)
    import torch
    from peft import LoraConfig, get_peft_model, prepare_model_for_kbit_training
    from transformers import set_seed
    from trl import SFTConfig, SFTTrainer

    set_seed(config["seed"])
    model.config.use_cache = False
    model = prepare_model_for_kbit_training(model, use_gradient_checkpointing=True,
                                           gradient_checkpointing_kwargs={"use_reentrant": False})
    model = get_peft_model(model, LoraConfig(
        r=config["lora_rank"], lora_alpha=config["lora_alpha"], lora_dropout=0,
        target_modules=["q_proj", "k_proj", "v_proj", "o_proj", "gate_proj", "up_proj", "down_proj"],
        bias="none", task_type="CAUSAL_LM",
    ))
    dataset = make_dataset(rows, tokenizer, config["max_seq_length"])
    eval_dataset = make_dataset(evaluation, tokenizer, config["max_seq_length"]) if evaluation else None
    bf16 = torch.cuda.is_bf16_supported()
    trainer = SFTTrainer(
        model=model, processing_class=tokenizer, train_dataset=dataset, eval_dataset=eval_dataset,
        args=SFTConfig(
            output_dir=str(output / "checkpoints"), per_device_train_batch_size=1,
            per_device_eval_batch_size=1, gradient_accumulation_steps=config["gradient_accumulation_steps"],
            num_train_epochs=config["epochs"], max_steps=args.steps if args.command == "smoke" else -1,
            learning_rate=config["learning_rate"], max_length=config["max_seq_length"],
            optim="adamw_8bit", bf16=bf16, fp16=not bf16, logging_steps=1,
            save_strategy="no" if args.command == "smoke" else "epoch", report_to="none", seed=config["seed"],
            packing=False, completion_only_loss=True, dataset_num_proc=1,
            gradient_checkpointing=True, gradient_checkpointing_kwargs={"use_reentrant": False},
            dataloader_num_workers=0,
        ),
    )
    torch.cuda.reset_peak_memory_stats()
    result = trainer.train()
    if result.global_step <= 0 or not math.isfinite(result.training_loss):
        raise RuntimeError("No valid training steps completed; adapter was not accepted")
    adapter_updated = any(torch.count_nonzero(parameter.detach()).item() > 0
                          for name, parameter in model.named_parameters() if "lora_B" in name)
    if not adapter_updated:
        raise RuntimeError("LoRA B weights stayed at zero; check completion labels and gradients")
    evaluation_metrics = trainer.evaluate() if evaluation else None
    adapter = output / "adapter"
    # Keep adapters portable: do not persist this machine's snapshot path.
    model.peft_config["default"].base_model_name_or_path = config["model"]
    model.peft_config["default"].revision = config["revision"]
    model.save_pretrained(adapter)
    tokenizer.save_pretrained(adapter)
    save_json(output / "run.json", {
        "status": "completed", "mode": args.command, "config": config, "versions": versions(),
        "gpu": torch.cuda.get_device_name(0), "examples": len(rows),
        "requested_steps": args.steps if args.command == "smoke" else None,
        "adapter_updated": adapter_updated,
        "data_sha256": hashlib.sha256(data_path.read_bytes()).hexdigest(),
        "eval_data_sha256": hashlib.sha256(Path(args.eval_data).read_bytes()).hexdigest() if evaluation else None,
        "metrics": result.metrics, "evaluation": evaluation_metrics,
        "peak_allocated_gib": torch.cuda.max_memory_allocated() / 2**30,
        "peak_reserved_gib": torch.cuda.max_memory_reserved() / 2**30,
        "limitation": "Synthetic smoke run is not a game-development quality evaluation" if args.command == "smoke" else "Evaluate generated code in the target engine separately",
    })
    print((output / "run.json").read_text(encoding="utf-8"), flush=True)


def chat(args, config):
    model, tokenizer = load_model(config)
    if args.adapter:
        from peft import PeftModel
        model = PeftModel.from_pretrained(model, args.adapter)
    model.eval()
    model.config.use_cache = True
    prompt = Path(args.prompt_file).read_text(encoding="utf-8-sig")
    tokens = tokenizer.apply_chat_template([{"role": "user", "content": prompt}],
                                          tokenize=True, add_generation_prompt=True)
    if len(tokens) + args.max_new_tokens > config["max_seq_length"]:
        raise ValueError("Prompt plus requested output exceeds the configured context length")
    import torch
    inputs = torch.tensor([tokens], device=model.device)
    with torch.inference_mode():
        answer = model.generate(input_ids=inputs, attention_mask=torch.ones_like(inputs),
                                max_new_tokens=args.max_new_tokens, do_sample=False,
                                pad_token_id=tokenizer.eos_token_id)
    text = tokenizer.decode(answer[0, inputs.shape[1]:], skip_special_tokens=True)
    print(text, flush=True)
    if args.output:
        path = Path(args.output)
        path.parent.mkdir(parents=True, exist_ok=True)
        with path.open("x", encoding="utf-8") as stream:
            stream.write(text + "\n")


def project_command(args, config):
    from project_context import (project_options, scan_project, inventory, retrieve,
                                 pack_context, check_citations)
    root, source_dirs, exclude = project_options(args)
    root = root.resolve(strict=True)
    output = Path(args.output).resolve()
    if output.is_relative_to(root):
        raise ValueError("Output must be outside the read-only target project")
    if output.exists():
        raise FileExistsError(f"Output already exists: {output}")
    documents, skipped = scan_project(root, source_dirs, exclude)
    report = inventory(documents, skipped)
    report.update(root=str(root), source_dirs=source_dirs, exclude=exclude)
    if args.command == "project-scan":
        output.parent.mkdir(parents=True, exist_ok=True)
        with output.open("x", encoding="utf-8") as stream:
            json.dump(report, stream, ensure_ascii=False, indent=2)
        print(f"Indexed {report['file_count']} files, {report['line_count']} lines; skipped {len(skipped)} files. {output}")
        return
    query = Path(args.question_file).read_text(encoding="utf-8-sig").strip()
    if not query:
        raise ValueError("Question must not be empty")
    candidates = retrieve(documents, query, args.search, args.file)
    if not candidates:
        raise ValueError("No matching source. Try a real C++ identifier with --search")
    from transformers import AutoTokenizer
    tokenizer = AutoTokenizer.from_pretrained(config["model"], revision=config["revision"], trust_remote_code=False)
    memories = []
    if args.memory_scope:
        from decision_memory import recall, pack_memories
        records = recall(args.memory_store, args.memory_scope, query, args.memory_id)
        _, _, memories = pack_memories(query, records, tokenizer, min(1536, args.context_tokens // 2), 128)
    messages, tokens, selected = pack_context(query, candidates, tokenizer, args.context_tokens, args.max_new_tokens, memories)
    output.mkdir(parents=True, exist_ok=False)
    save_json(output / "inventory.json", report)
    save_json(output / "sources.json", selected)
    save_json(output / "memories.json", memories)
    save_json(output / "messages.json", messages)
    (output / "prompt.txt").write_text("\n\n".join(m["content"] for m in messages), encoding="utf-8")
    run = {"status": "prepared", "mode": args.command, "versions": versions(), "config": config,
           "project": str(root), "search": args.search, "files": args.file, "question": query,
           "input_tokens": len(tokens), "context_tokens": args.context_tokens,
           "max_new_tokens": args.max_new_tokens, "excerpt_count": len(selected),
           "adapter": None, "limitation": "Lexical retrieval, not an AST/call graph or whole-project understanding"}
    run["memory_scope"] = args.memory_scope
    save_json(output / "run.json", run)
    if args.prepare_only:
        print(f"Prepared {len(selected)} excerpts, {len(tokens)} input tokens: {output}")
        return
    execute_answer(output, run, tokens, config, lambda answer: check_citations(answer, selected))


def execute_answer(output, run, tokens, config, check_answer):
    try:
        import torch
        model, tokenizer = load_model(config)
        model.eval()
        model.config.use_cache = True
        inputs = torch.tensor([tokens], device=model.device)
        torch.cuda.reset_peak_memory_stats()
        torch.cuda.synchronize()
        started = time.perf_counter()
        with torch.inference_mode():
            answer_ids = model.generate(input_ids=inputs, attention_mask=torch.ones_like(inputs),
                                        max_new_tokens=run["max_new_tokens"], do_sample=False,
                                        pad_token_id=tokenizer.eos_token_id)
        torch.cuda.synchronize()
        answer = tokenizer.decode(answer_ids[0, len(tokens):], skip_special_tokens=True)
        (output / "answer.md").write_text(answer + "\n", encoding="utf-8")
        run.update(status="completed", generation_seconds=time.perf_counter() - started,
                   output_tokens=int(answer_ids.shape[1] - len(tokens)),
                   ended_with_eos=bool(answer_ids[0, -1].item() == tokenizer.eos_token_id),
                   peak_allocated_gib=torch.cuda.max_memory_allocated() / 2**30,
                   peak_reserved_gib=torch.cuda.max_memory_reserved() / 2**30,
                   citations=check_answer(answer))
        print(answer, flush=True)
        print(f"\nEvidence and metrics: {output}", flush=True)
    except Exception as error:
        run.update(status="failed", error=str(error))
        raise
    finally:
        save_json(output / "run.json", run)


def memory_command(args, config):
    from decision_memory import (save_record, list_records, retract_record, recall,
                                 pack_memories, check_memory_citations)
    if args.command == "remember":
        record = json.loads(Path(args.record_file).read_text(encoding="utf-8-sig"))
        result = save_record(args.memory_store, record, args.expected_version, args.note)
    elif args.command == "memory-retract":
        result = retract_record(args.memory_store, args.scope, args.id, args.expected_version, args.note)
    elif args.command == "memory-list":
        result = list_records(args.memory_store, args.scope, args.history)
    elif args.command == "recall":
        result = recall(args.memory_store, args.scope, args.query, args.memory_id)
    else:
        output = Path(args.output)
        if output.exists():
            raise FileExistsError(f"Output already exists: {output}")
        query = Path(args.question_file).read_text(encoding="utf-8-sig").strip()
        if not query:
            raise ValueError("Question must not be empty")
        records = recall(args.memory_store, args.scope, query, args.memory_id)
        if not records:
            raise ValueError("No active decisions in this scope. No model request was made")
        from transformers import AutoTokenizer
        tokenizer = AutoTokenizer.from_pretrained(config["model"], revision=config["revision"], trust_remote_code=False)
        messages, tokens, selected = pack_memories(query, records, tokenizer, args.context_tokens, args.max_new_tokens)
        output.mkdir(parents=True, exist_ok=False)
        save_json(output / "memories.json", selected)
        save_json(output / "messages.json", messages)
        (output / "prompt.txt").write_text("\n\n".join(m["content"] for m in messages), encoding="utf-8")
        run = {"status": "prepared", "mode": args.command, "versions": versions(), "config": config,
               "memory_scope": args.scope, "question": query, "input_tokens": len(tokens),
               "context_tokens": args.context_tokens, "max_new_tokens": args.max_new_tokens,
               "selected_memories": len(selected), "omitted_memories": len(records) - len(selected), "adapter": None}
        save_json(output / "run.json", run)
        if args.prepare_only:
            print(f"Prepared {len(selected)} decisions, {len(tokens)} tokens: {output}")
        else:
            execute_answer(output, run, tokens, config, lambda answer: check_memory_citations(answer, selected))
        return
    print(json.dumps(result, ensure_ascii=False, indent=2))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("doctor")
    check = sub.add_parser("validate")
    check.add_argument("--data", required=True)
    check.add_argument("--eval-data")
    for name in ("smoke", "train"):
        command = sub.add_parser(name)
        command.add_argument("--output", required=True)
        command.add_argument("--eval-data")
        command.add_argument("--config-file")
        if name == "train":
            command.add_argument("--data", required=True)
        else:
            command.add_argument("--steps", type=int, choices=range(1, 11), default=10)
    infer = sub.add_parser("chat")
    infer.add_argument("--adapter")
    infer.add_argument("--prompt-file", required=True)
    infer.add_argument("--output")
    infer.add_argument("--max-new-tokens", type=int, default=256)
    for name in ("project-scan", "ask-project"):
        command = sub.add_parser(name)
        location = command.add_mutually_exclusive_group(required=True)
        location.add_argument("--project")
        location.add_argument("--project-config")
        command.add_argument("--source-dir", action="append")
        command.add_argument("--exclude", action="append", default=[])
        command.add_argument("--output", required=True)
        if name == "ask-project":
            command.add_argument("--question-file", required=True)
            command.add_argument("--search", action="append")
            command.add_argument("--file", action="append", help="Exact project-relative path; repeatable")
            command.add_argument("--context-tokens", type=int, choices=(2048, 4096, 8192), default=4096)
            command.add_argument("--max-new-tokens", type=int, choices=range(1, 2049), default=512)
            command.add_argument("--prepare-only", action="store_true")
            command.add_argument("--memory-store", default=str(ROOT / "data/private/decisions.sqlite3"))
            command.add_argument("--memory-scope")
            command.add_argument("--memory-id", action="append")
    for name in ("remember", "memory-list", "memory-retract", "recall", "ask-memory"):
        command = sub.add_parser(name)
        command.add_argument("--memory-store", default=str(ROOT / "data/private/decisions.sqlite3"))
        if name == "remember":
            command.add_argument("--record-file", required=True)
            command.add_argument("--expected-version", type=int, default=0)
            command.add_argument("--note", default="")
        else:
            command.add_argument("--scope", required=True)
        if name == "memory-list":
            command.add_argument("--history", action="store_true")
        if name == "memory-retract":
            command.add_argument("--id", required=True)
            command.add_argument("--expected-version", type=int, required=True)
            command.add_argument("--note", required=True)
        if name in ("recall", "ask-memory"):
            command.add_argument("--memory-id", action="append")
        if name == "recall":
            command.add_argument("--query", default="")
        if name == "ask-memory":
            command.add_argument("--question-file", required=True)
            command.add_argument("--output", required=True)
            command.add_argument("--context-tokens", type=int, choices=(2048, 4096, 8192), default=4096)
            command.add_argument("--max-new-tokens", type=int, choices=range(1, 2049), default=256)
            command.add_argument("--prepare-only", action="store_true")
    collect = sub.add_parser("collect-conversations")
    collect.add_argument("--sessions-root", required=True)
    collect.add_argument("--output", required=True)
    companion = sub.add_parser("talk")
    companion.add_argument("--scope", required=True)
    companion.add_argument("--memory-store", default=str(ROOT / "data/private/decisions.sqlite3"))
    companion.add_argument("--adapter")
    companion.add_argument("--work-context-config", help="Registered local projects for read-only work context")
    companion.add_argument("--agent-config", help="Explicit writable C++ sandbox profile for /agent tasks")
    companion.add_argument("--input-file", help="One user turn per line; omit for interactive conversation")
    companion.add_argument("--output")
    companion.add_argument("--capture-only", action="store_true", help="Verify automatic capture without GPU inference")
    companion.add_argument("--context-tokens", type=int, choices=(2048, 4096, 8192), default=4096)
    companion.add_argument("--max-new-tokens", type=int, choices=range(1, 2049), default=1024)
    args = parser.parse_args()
    config = json.loads(Path(getattr(args, "config_file", None) or ROOT / "config.json").read_text(encoding="utf-8"))
    if args.command == "validate":
        rows = read_data(args.data)
        if args.eval_data:
            validate_split(rows, read_data(args.eval_data))
        print(f"Valid examples: {len(rows)}; near-duplicate task families require manual review")
    elif args.command == "doctor":
        import torch
        if not torch.cuda.is_available():
            raise RuntimeError("CUDA GPU unavailable")
        # Actual CUDA work catches unsupported GPU architecture builds.
        value = (torch.ones((32, 32), device="cuda") @ torch.ones((32, 32), device="cuda")).mean().item()
        print(json.dumps({"versions": versions(), "gpu": torch.cuda.get_device_name(0),
                          "capability": torch.cuda.get_device_capability(0), "cuda": torch.version.cuda,
                          "vram_gib": torch.cuda.get_device_properties(0).total_memory / 2**30,
                          "cuda_matrix_result": value}, indent=2))
    elif args.command in ("smoke", "train"):
        train(args, config)
    elif args.command in ("project-scan", "ask-project"):
        project_command(args, config)
    elif args.command in ("remember", "memory-list", "memory-retract", "recall", "ask-memory"):
        memory_command(args, config)
    elif args.command == "collect-conversations":
        from conversation_data import collect
        print(json.dumps(collect(args.sessions_root, args.output), ensure_ascii=False, indent=2))
    elif args.command == "talk":
        from companion import talk
        talk(args, config, load_model)
    else:
        chat(args, config)


if __name__ == "__main__":
    main()
