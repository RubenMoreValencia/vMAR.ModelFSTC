#!/usr/bin/env python3
"""Audita archivos y evidencia local. No ejecuta Git ni accede a la red."""
import argparse
import hashlib
import json
import platform
import re
import shutil
from pathlib import Path


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def manifest(root):
    result = []
    for line in (root / "SHA256SUMS").read_text().splitlines():
        digest, name = line.split("  ", 1)
        rel = Path(name)
        if not re.fullmatch(r"[0-9a-f]{64}", digest) or rel.is_absolute() or ".." in rel.parts:
            raise ValueError("Entrada SHA256SUMS invalida")
        path = root / rel
        if path.is_symlink() or not path.is_file() or not path.resolve().is_relative_to(root):
            raise ValueError(f"Archivo invalido: {name}")
        if sha(path) != digest:
            raise ValueError(f"SHA256 distinto: {name}")
        result.append(rel)
    if len(set(result)) != len(result):
        raise ValueError("Entradas SHA256SUMS duplicadas")
    return result


def provider(path, label):
    result = {"provider": label, "local_commit": None, "github_identity": "unverified"}
    if not path or not (Path(path) / "CMakeLists.txt").is_file():
        result["source_status"] = "unavailable"
        return result
    root = Path(path).resolve()
    cmake = (root / "CMakeLists.txt").read_text(errors="replace")
    match = re.search(r"project\s*\([^)]*?VERSION\s+([0-9.]+)", cmake, re.I | re.S)
    result["declared_version"] = match.group(1) if match else None
    files = [root / "CMakeLists.txt"]
    for name in ("src", "include", "cmake"):
        base = root / name
        if base.is_dir():
            files += [p for p in base.rglob("*") if p.is_file() and not p.is_symlink()
                      and not any(part.startswith(("build", "cmake-build", "."))
                                  for part in p.relative_to(base).parts)]
    for name in ("LICENSE", "LICENSE.md", "LICENSE.txt"):
        if (root / name).is_file():
            files.append(root / name)
    entries = [(str(p.relative_to(root)), sha(p)) for p in sorted(set(files))]
    encoded = "".join(f"{digest}  {name}\n" for name, digest in entries).encode()
    result.update(source_status="fingerprinted", source_files=len(entries),
                  source_sha256=hashlib.sha256(encoded).hexdigest(),
                  scope="CMakeLists.txt, src, include, cmake, license files")
    return result


def tests(log, required):
    text = log.read_text(errors="replace")
    match = re.search(r"100% tests passed, 0 tests failed out of (\d+)", text)
    if not match or not all(name in text for name in required):
        raise ValueError(f"CTest incompleto o fallido: {log.name}")
    return int(match.group(1))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--project", required=True)
    ap.add_argument("--verify-only", action="store_true")
    ap.add_argument("--evidence")
    ap.add_argument("--vmar-source", default="")
    ap.add_argument("--equdif-source", default="")
    ap.add_argument("--equdif", choices=["true", "false"], default="false")
    args = ap.parse_args()
    root = Path(args.project).resolve()
    files = manifest(root)
    if args.verify_only:
        print(f"SHA256 PASS: {len(files)} archivos")
        return
    if not args.evidence:
        ap.error("--evidence requerido")
    ev = Path(args.evidence).resolve()
    required = ["scientific_bank", "convergence_contract", "vmar_integration", "session_contract"]
    if args.equdif == "true":
        required.append("equdif_linear_contract")
    release = tests(ev / "release_ctest.log", required + ["r_binding", "python_binding"])
    san = tests(ev / "san_ctest.log", required)
    if "dV/dt=1.000000" not in (ev / "consumer_run.log").read_text():
        raise ValueError("Consumidor C instalado sin resultado esperado")
    locks = [provider(args.vmar_source, "vMAR")]
    if args.equdif == "true":
        locks.append(provider(args.equdif_source, "vMAR.EQUDIF"))
    summary = {
        "milestone": "H12", "technical_status": "pass-local",
        "owner_approval": "pending", "platform": platform.system(),
        "machine": platform.machine(), "release_tests": release, "san_tests": san,
        "equdif_enabled": args.equdif == "true", "installed_consumer": "pass",
        "G0": "review: upstream identity and license require owner verification",
        "G1": "pass tested contracts; automatic dimensional analysis not implemented",
        "G2": "pass analytical, local sensitivity and convergence tests",
        "G3": "pass on this platform; R/Python tested in Release only",
        "G4": "source hashes and local evidence checked",
        "providers": locks
    }
    dest = root / "build-h12-distribution" / ev.name / "vMAR.ModelFSTC"
    if dest.exists():
        raise ValueError("La distribucion ya existe; use una nueva ejecucion")
    dest.mkdir(parents=True)
    for rel in files:
        target = dest / rel
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(root / rel, target)
    acceptance = dest / "acceptance" / "H12"
    acceptance.mkdir(parents=True)
    (acceptance / "summary.json").write_text(json.dumps(summary, indent=2) + "\n")
    for profile in ("release", "san"):
        source = root / f"build-h12-{profile}" / "scientific_bank.csv"
        shutil.copyfile(source, acceptance / f"scientific_bank_{profile}.csv")
    release_id = json.loads((dest / "RELEASE_ID.json").read_text())
    release_id.update(release_state="validated-local-candidate",
                      acceptance="technical-local-pass-owner-approval-pending")
    (dest / "RELEASE_ID.json").write_text(json.dumps(release_id, indent=2) + "\n")
    allfiles = sorted(p for p in dest.rglob("*") if p.is_file() and p.name != "SHA256SUMS")
    (dest / "SHA256SUMS").write_text("".join(
        f"{sha(p)}  {p.relative_to(dest)}\n" for p in allfiles))
    manifest(dest)
    print(f"Contratos locales PASS; G0 y alcance dimensional G1 requieren revision")
    print(f"Distribucion local: {dest}")


if __name__ == "__main__":
    main()
