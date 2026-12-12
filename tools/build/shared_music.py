"""Share the two campaigns' crawl PCM only for the verified retail decode."""
from hashlib import sha256
import json
from pathlib import Path

PCM = "64abd8b39c0976df8ff6736b0c86ad1ca4b52b8099e40662b2e62316f954b8fc"
MEMBER = "music/cinematic_1.mp3"
DESTINATION = "sound/jkx/music/cinematic_1.wav"
BINDINGS = {
    "jk2": ("sound/jk2/jk2_crawl.wav", "sound/jk2_crawl.sndshd"),
    "jk3": ("sound/jk3/crawl.wav", "sound/jk3_opening.sndshd"),
}


def recipe(title):
    from shared_images import manifest
    source = next(h for name, h, kind, size in manifest() if name == MEMBER and kind == "audio")
    sample, shader = BINDINGS[title]
    return dict(member=MEMBER, source=source, sample=sample, shader=shader, output=DESTINATION, pcm=PCM)


def share(game, title, source, receipt=None):
    from shared_images import digest, write
    spec = recipe(title)
    key, declaration = BINDINGS[title]
    old = game / key
    shader = game / declaration
    target = game / DESTINATION
    if sha256(source).hexdigest() != spec["source"]:
        print(f"{title} {MEMBER} differs from shared input, leaving title binding intact")
        return False
    if any(path.is_symlink() or path.resolve() != path for path in (old, shader, target)):
        raise ValueError("Unexpected music path redirection")
    if not old.exists() and target.is_file() and DESTINATION.encode() in shader.read_bytes():
        if digest(target) != PCM:
            raise ValueError(target)
        return True
    if digest(old) != PCM:
        return False
    text = shader.read_bytes()
    if text.count(key.encode()) != 1:
        raise ValueError(shader)
    if target.exists() and digest(target) != PCM:
        raise FileExistsError(target)
    if receipt is not None:
        previous = json.loads(receipt.read_text())
        if previous.get(key) != PCM or previous.get(declaration) != digest(shader):
            raise ValueError(receipt)
    if not target.exists():
        write(target, old.read_bytes())
    write(shader, text.replace(key.encode(), DESTINATION.encode()))
    if receipt is not None:
        del previous[key]
        previous[declaration] = digest(shader)
        write(receipt, (json.dumps(previous, indent=2, sort_keys=True) + "\n").encode())
    old.unlink()
    return True


if __name__ == "__main__":
    import argparse
    from convert_kejim_campaign import ROOT, retail_member
    parser = argparse.ArgumentParser(description=__doc__)
    for title in BINDINGS:
        parser.add_argument("--" + title, type=Path)
    args = parser.parse_args()
    for title in BINDINGS:
        base = getattr(args, title)
        if base:
            source = retail_member(base, MEMBER, 16 * 1024 * 1024)
            receipt = ROOT / ".tmp/jkx/jk3-movies.json" if title == "jk3" else None
            print(title, share(ROOT / ".install/jkx", title, source, receipt))
