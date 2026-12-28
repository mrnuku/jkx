# Copyright (C) 2026 JKX
"""Shared OpenJK SP sources with gameplay decisions outside codeJK2."""

# Keep unrelated mixer and device functions outside the gameplay denominator.
SCORE = {
    "client/snd_dma.cpp": {"S_UpdateBackgroundTrack", "S_UpdateBackgroundTrack_Actual"},
    "client/snd_music.cpp": {"Music_AllowedToTransition"},
}
SHARED_SP = set(SCORE) | {f"ui/ui_{name}.cpp" for name in
                          ("atoms", "connect", "main", "saber", "shared", "syscalls")}
