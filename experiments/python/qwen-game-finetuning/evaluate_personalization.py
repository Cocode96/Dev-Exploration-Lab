"""Compare a candidate adapter against its baseline on held-out text tasks."""

import argparse
import json
from pathlib import Path
import time

from lab import ROOT, load_model, read_data, save_json


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--data", required=True)
    parser.add_argument("--adapter", required=True)
    parser.add_argument("--output", required=True)
    args = parser.parse_args()
    output = Path(args.output)
    output.mkdir(parents=True, exist_ok=False)
    config = json.loads((ROOT / "config.json").read_text())
    cases = read_data(args.data)
    cases.append({"prompt": (ROOT / "data/probe.txt").read_text(encoding="utf-8"), "completion": None, "source_id": "cpp-regression-probe"})
    model, tokenizer = load_model(config)
    import torch
    from peft import PeftModel
    results = []
    for variant in ("baseline", "adapter"):
        if variant == "adapter":
            model = PeftModel.from_pretrained(model, args.adapter)
        model.eval()
        model.config.use_cache = True
        loss_sum, target_count = 0.0, 0
        for index, case in enumerate(cases):
            messages = [{"role": "user", "content": case["prompt"]}]
            tokens = tokenizer.apply_chat_template(messages, tokenize=True, add_generation_prompt=True)
            if len(tokens) + 256 > config["max_seq_length"]:
                raise ValueError("Evaluation prompt exceeds context budget")
            inputs = torch.tensor([tokens], device=model.device)
            started = time.perf_counter()
            with torch.inference_mode():
                generated = model.generate(input_ids=inputs, attention_mask=torch.ones_like(inputs), max_new_tokens=256,
                                           do_sample=False, pad_token_id=tokenizer.eos_token_id)
                answer = tokenizer.decode(generated[0, len(tokens):], skip_special_tokens=True)
                loss = None
                if case["completion"]:
                    full = tokenizer.apply_chat_template(messages + [{"role": "assistant", "content": case["completion"]}], tokenize=True)
                    ids = torch.tensor([full], device=model.device)
                    labels = ids.clone()
                    labels[:, :len(tokens)] = -100
                    count = len(full) - len(tokens)
                    loss = model(input_ids=ids, attention_mask=torch.ones_like(ids), labels=labels).loss.item()
                    loss_sum += loss * count
                    target_count += count
            results.append({"variant": variant, "case": index, "source_id": case.get("source_id"),
                            "prompt": case["prompt"], "target": case["completion"], "answer": answer,
                            "loss": loss, "seconds": time.perf_counter() - started,
                            "ended_with_eos": generated[0, -1].item() == tokenizer.eos_token_id})
            save_json(output / "answers.json", results)
            print(f"{variant}: {index + 1}/{len(cases)}", flush=True)
        save_json(output / f"{variant}-metrics.json", {"target_token_nll": loss_sum / target_count,
                  "target_tokens": target_count, "text_cases": len(cases)-1, "cpp_cases": 1,
                  "limitation": "Targets are Codex-authored repairs, not user-approved preferences; semantic review required"})


if __name__ == "__main__":
    main()
