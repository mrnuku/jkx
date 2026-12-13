"""Check ownership of the native converter's shared crawl audio before staging."""
from hashlib import sha256
PCM = "64abd8b39c0976df8ff6736b0c86ad1ca4b52b8099e40662b2e62316f954b8fc"
MEMBER = "music/cinematic_1.mp3"
DESTINATION = "sound/jkx/music/cinematic_1.wav"


def validate_shared(source, installed):
    for path in (source, installed):
        if path.resolve() != path or path.is_symlink():
            raise ValueError(f"Redirected music output {path}")
        if path.exists() and sha256(path.read_bytes()).hexdigest() != PCM:
            raise FileExistsError(path)
    if not source.is_file() and not installed.is_file():
        raise FileNotFoundError(installed)
