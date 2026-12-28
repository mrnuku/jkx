#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Exercise bounded JPEG loading/upload and malformed-image recovery in one hidden engine session."""
from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[2]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runtime", type=Path, required=True)
    parser.add_argument("--generator", type=Path, required=True)
    parser.add_argument("--q4-base", type=Path, required=True)
    parser.add_argument("--test-cfg", type=Path, required=True)
    args = parser.parse_args()
    runtime = args.runtime.resolve()
    if runtime != ROOT / ".tmp/runtime/baseline" or runtime.is_symlink():
        raise ValueError("Use the reusable baseline runtime; playable runtime paths are protected")
    profile = ROOT / ".tmp/jkx/test-profiles/image-decode"
    game = profile / "jkx"
    scratch = ROOT / ".tmp/jkx-rebuild/image-decode-runtime"
    textures = runtime / "jkx/textures/native_codec_fixture"
    materials = runtime / "jkx/materials"
    for path in (game, scratch, textures, materials):
        path.mkdir(parents=True, exist_ok=True)
        if path.is_symlink() or not path.resolve().is_relative_to(ROOT / ".tmp"):
            raise ValueError("Unexpected fixture output directory")
    options = {"creationflags": subprocess.CREATE_NO_WINDOW} if os.name == "nt" else {}
    source = textures / "valid.jpg"
    subprocess.run([str(args.generator.resolve()), "--write-fixture", str(source)], check=True, **options)
    (textures / "invalid.jpg").write_bytes(b"\xff\xd8\xff\xd9")
    declarations = ""
    for name in ("valid", "invalid"):
        declarations += (f"textures/native_codec_fixture/{name}\n{{\n{{\n"
                         f"map textures/native_codec_fixture/{name}.jpg\n}}\n}}\n")
    (materials / "native_codec_fixture.mtr").write_text(declarations, encoding="ascii")
    (game / "image_decode_test.cfg").write_bytes(args.test_cfg.read_bytes())
    client = runtime / ("jkx.exe" if os.name == "nt" else "openQ4-client_x64")
    command = [str(client), "+set", "fs_basepath", str(args.q4_base.resolve()), "+set", "fs_savepath", str(profile),
               "+set", "fs_cachepath", str(ROOT / ".tmp/jkx/runtime-cache"), "+set", "fs_game", "jkx",
               "+set", "r_hiddenWindow", "1", "+set", "r_fullscreen", "0", "+set", "win_viewlog", "0",
               "+set", "ui_autoJoin", "0", "+set", "logFile", "2", "+set", "logFileName", "logs/image-decode.log",
               "+exec", "image_decode_test.cfg", "+set", "image_writeGeneratedImages", "0",
               "+set", "image_showGeneratedImageWrites", "1"]
    for name in ("valid", "invalid"):
        command += ["+rendererMaterialImageInfo", "textures/native_codec_fixture/"+name, "0"]
    command += ["+quit"]
    with (scratch / "process.log").open("w", encoding="utf-8") as output:
        process = subprocess.Popen(command, cwd=runtime, stdout=output, stderr=subprocess.STDOUT, **options)
        print(f"Native image fixture process {process.pid}", flush=True)
        code = process.wait()
    text = (game / "logs/image-decode.log").read_text(encoding="utf-8", errors="replace")
    (scratch / "engine.log").write_text(text, encoding="utf-8")
    if code or "Ignoring fs_game" in text or "execing image_decode_test.cfg" not in text:
        raise AssertionError(f"Engine image fixture launch/configuration failed ({code})")
    if "generated cache hit textures/native_codec_fixture/" in text:
        raise AssertionError("Fixture reused a generated cache; source decode qualification is unperformed")
    records = re.findall(r"IMAGE_RESULT stage=0 width=(\d+) height=(\d+) type=(\d+) defaulted=(\d+) image=([^\r\n]+)", text)
    if len(records) != 2:
        raise AssertionError("Native image diagnostics did not exercise both cases")
    valid, invalid = records
    if int(valid[0]) not in (7, 8) or int(valid[1]) not in (5, 8) or valid[2:4] != ("1", "0") or "/valid.jpg" not in valid[4]:
        raise AssertionError(f"Progressive JPEG did not load/upload as a real 2D image: {valid}")
    if invalid[3] != "1" or "/invalid.jpg" not in invalid[4] or "decode failed" not in text:
        raise AssertionError("Malformed JPEG did not recover through explicit default substitution")
    report = {"schema": 1, "passed": True,
              "scope": "Native JPEG source load/upload and malformed-image recovery; no map/rendered color qualification",
              "clientSha256": hashlib.sha256(client.read_bytes()).hexdigest(),
              "sourceSha256": hashlib.sha256(source.read_bytes()).hexdigest(), "images": records}
    (scratch / "report.json").write_text(json.dumps(report, indent=2)+"\n", encoding="utf-8")
    print("Native progressive JPEG upload and malformed-image recovery passed", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
