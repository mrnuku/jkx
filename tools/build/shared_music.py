# Copyright (C) 2026 JKX
"""Validate the title-specific sample declared by native crawl exports."""
import wave


def crawl_sample(title):
    if title not in ("jk2", "jk3"):
        raise ValueError(title)
    return f"sound/{title}/music/cinematic_1.wav"


def validate_crawl(game, title, *, sample_root=None):
    key = crawl_sample(title)
    shader = game / ("sound/jk2_crawl.sndshd" if title == "jk2" else "sound/jk3_opening.sndshd")
    sample = (sample_root or game) / key
    for path in (shader, sample):
        if path.resolve() != path or path.is_symlink():
            raise ValueError(f"Redirected crawl output {path}")
        if not path.is_file():
            raise FileNotFoundError(path)
    lines = shader.read_text(encoding="ascii").splitlines()
    if lines[:5] != [f"{title}/crawl_music", "{", "global", key, "}"]:
        raise ValueError(f"Invalid crawl music binding in {shader}")
    try:
        with wave.open(str(sample)) as audio:
            frames = audio.getnframes()
            size = frames * audio.getnchannels() * audio.getsampwidth()
            if (not frames or audio.getnchannels() not in (1, 2) or audio.getsampwidth() != 2
                    or not 0 < audio.getframerate() <= 48000 or sample.stat().st_size != size + 44
                    or size + 44 > 64 * 1024 * 1024):
                raise ValueError(f"Invalid native PCM in {sample}")
    except (wave.Error, EOFError) as error:
        raise ValueError(f"Invalid native PCM in {sample}") from error
