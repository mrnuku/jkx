# Copyright (C) 2026 JKX
"""Compile the CL7 production writers and SDK bit packing with an isolated network sink."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]


def source(name):
    return (ROOT / "src" / name).read_text(encoding="utf-8")


def function(text, signature):
    start = text.index(signature)
    return text[start:text.index("\n}", start) + 2] + "\n"


def producers():
    # Keep the actual bit writer, payload producers and replay order under test.
    bits = source("idlib/BitMsg.h")
    sdk = source("idlib/BitMsg.cpp")
    yield function(source("idlib/math/Math.h"), "ID_INLINE int idMath::BitsForInteger(")
    for name in ("void idBitMsg::Init( byte", "const byte *idBitMsg::GetData(", "int idBitMsg::GetSize(",
                 "void idBitMsg::BeginWriting(", "void idBitMsg::WriteByteAlign(",
                 "void idBitMsg::WriteByte(", "void idBitMsg::WriteLong("):
        yield function(bits, "ID_INLINE " + name)
    for name in ("byte *idBitMsg::GetByteSpace(", "void idBitMsg::WriteBits(", "void idBitMsg::WriteData("):
        yield function(sdk, name)
    local = source("game/Game_local.h")
    start = local.index("const int MAX_EVENT_PARAM_SIZE")
    yield local[start:local.index(";", start) + 1]
    end = local.index("GAME_RELIABLE_MESSAGE_EVENT,")
    yield local[local.rindex("enum {", 0, end):end] + "GAME_RELIABLE_MESSAGE_EVENT };"
    for channel in ("Drain", "Enhancement"):
        text = source(f"game/jkx/mp/{channel}Network.inl")
        yield text[:text.index(f"void jkxMultiplayerPlayer::Send{channel}MP(")]
    yield function(source("game/jkx/mp/Corpse.cpp"), "void jkxCorpse::SendBodyEventMP(")
    yield function(source("game/jkx/jk3mp/vehicle/Seat.cpp"), "void jkxMount::SendInstrumentJK3MP(")
    network = source("game/Game_network.cpp")
    yield "void Join(jkxMultiplayerPlayer *actor, int clientNum, idBitMsg &outMsg) {"
    yield network[network.index("if ( actor->WriteInitialEnhancementMP"):network.index("if ( actor->WriteInitialGrappleMP")]
    yield "}"
    player = source("game/jkx/mp/Player.cpp")
    start, stop = (player.rindex("if (", 0, player.index(f"actor->WriteInitial{kind}MP"))
                   for kind in ("Enhancement", "Grapple"))
    yield "void Transfer(jkxMultiplayerPlayer *actor, idEntity &viewer, idBitMsg &msg) {"
    yield player[start:stop]
    yield "}"


def main():
    compiler = os.environ.get("CXX") or shutil.which("clang++") or shutil.which("g++")
    if not compiler:
        raise RuntimeError("Set CXX or put clang++ on PATH")
    (ROOT / ".tmp").mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="jkx-initial-", dir=ROOT / ".tmp") as directory:
        path = Path(directory)
        (path / "Producers.inl").write_text("\n".join(producers()), encoding="utf-8")
        exe = path / ("events.exe" if os.name == "nt" else "events")
        subprocess.run([compiler, "-std=c++17", "-Isrc", "-Isrc/game/jkx/mp", f"-I{path}",
                        "tools/tests/native/InitialEventTest.cpp", "-o", str(exe)], cwd=ROOT, check=True)
        subprocess.run([str(exe)], cwd=ROOT, check=True)
    print("jkx_initial_event_contract: PASS")


if __name__ == "__main__":
    main()
