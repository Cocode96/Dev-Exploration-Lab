import argparse
import hashlib
import json
import shutil
import zipfile
from pathlib import Path


def main():
    root = Path(__file__).resolve().parent
    p = argparse.ArgumentParser()
    p.add_argument("--output", default=str(root.parents[2] / "dist"))
    a = p.parse_args()
    version = (root / "VERSION").read_text().strip()
    dest = Path(a.output).resolve() / f"RealtimeServerBenchmark-v{version}-win64"
    archive = Path(str(dest) + ".zip")
    if dest.exists() or archive.exists():
        raise SystemExit("Preserve existing releases: choose a new version/output directory")
    if not (root / "publish/BenchServer.exe").exists():
        raise SystemExit("Release publish missing")
    dest.mkdir(parents=True)
    hashes = {}
    for source in root.rglob("*"):
        if not source.is_file():
            continue
        rel = source.relative_to(root)
        if any(part in (".venv", "__pycache__", "bin", "obj", "local", ".git") for part in rel.parts):
            continue
        target = dest / rel
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source, target)
        hashes[rel.as_posix()] = hashlib.sha256(target.read_bytes()).hexdigest()
    manifest = dict(version=version, build="Release", platform="win-x64", self_contained=False,
                    required_dotnet_runtime="10.0.12", required_python="3.13.14", sha256=hashes)
    (dest / "manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")
    (dest / "SHA256SUMS.txt").write_text("\n".join(f"{v}  {k}" for k,v in hashes.items())+"\n")
    with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
        for f in dest.rglob("*"):
            if f.is_file():
                z.write(f, f.relative_to(dest))
    archive.with_suffix(".zip.sha256").write_text(hashlib.sha256(archive.read_bytes()).hexdigest()+"  "+archive.name+"\n")
    print(archive)


if __name__ == "__main__":
    main()
