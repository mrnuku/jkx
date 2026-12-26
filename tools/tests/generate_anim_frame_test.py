"""Extract the game module's pose sampling and channel mixing for the native fixture."""
from pathlib import Path
import sys


def method(source, signature):
    start = source.index(signature)
    end = source.index("{", start) + 1
    depth = 1
    while depth:
        depth += (source[end] == "{") - (source[end] == "}")
        end += 1
    return source[start:end]


anim, blend, library, header, output = map(Path, sys.argv[1:])
sampling = anim.read_text(encoding="utf-8")
mixing = blend.read_text(encoding="utf-8")
clips = library.read_text(encoding="utf-8")
methods = [
    "namespace jkx {",
    method(clips, "constexpr int LibraryFrameMsec("),
    method(clips, "template<class Frame>\ninline void SampleLibraryAnim("),
    "}",
    method(header.read_text(encoding="utf-8"), "bool IsAuthoredOneShot(").replace(
        "bool IsAuthoredOneShot(", "bool idAnim::IsAuthoredOneShot("),
    method(sampling, "void idMD5Anim::ConvertTimeToFrame("),
    method(sampling, "void idMD5Anim::ApplyFrameComponents("),
    method(sampling, "void idMD5Anim::GetSingleFrame("),
    method(sampling, "void idMD5Anim::GetInterpolatedFrame("),
    method(mixing, "const idMD5Anim *idAnim::MD5Anim("),
    method(mixing, "bool idAnimBlend::BlendAnim("),
]
output.write_text("\n\n".join(methods) + "\n", encoding="utf-8")
