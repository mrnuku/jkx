#!/usr/bin/env python3
"""Execute production subtitle selection and bounded font-measured pagination."""
from pathlib import Path
import os
import subprocess
from sound_settings import body

ROOT = Path(__file__).resolve().parents[2]


def main():
    target = ROOT / '.tmp/audio/subtitle-tests'
    target.mkdir(parents=True, exist_ok=True)
    source = (ROOT / 'src/sound/snd_emitter.cpp').read_text()
    # The transcript lookup the overlay and the s_logSpeech audit share, then the cue selection.
    (target / 'SoundSubtitlesUnderTest.inc').write_text('\n'.join(body(source, signature) for signature in (
        'static const rvDeclLipSync* SoundDeclaredLipSync(', 'static const char* SoundTranscriptText(',
        'int idSoundWorldLocal::GetSubtitles(')))
    # Keep this standalone test on the production idStr, idList and idMath.
    # Only the idLib service hooks needed by the string code live in the test.
    strings = (ROOT / 'src/idlib/Str.cpp').read_text(encoding='latin-1')
    (target / 'SubtitlePagingStringsUnderTest.inc').write_text('\n'.join(body(strings, signature) for signature in (
        'void idStr::ReAllocate(', 'void idStr::FreeData(', 'int idStr::Cmp(')), encoding='utf-8')
    compiler = os.environ.get('CXX', 'clang++')
    for name in ('SoundSubtitlesTest', 'SubtitlePagingTest'):
        exe = target / (name + ('.exe' if os.name == 'nt' else ''))
        subprocess.run([compiler, '-std=c++17', '-O2', '-I', str(ROOT), '-I', str(target),
                        str(ROOT / 'tools/tests/native' / (name + '.cpp')), '-o', str(exe)], check=True, cwd=ROOT)
        subprocess.run([str(exe)], check=True, cwd=ROOT)


if __name__ == '__main__':
    main()
