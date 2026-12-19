#pragma once

namespace jkx {
// A model can add frame commands to a library clip without replacing
// its timing. Raven freezes -1 clips and loops clips marked zero.
inline bool BindLibraryTiming( int numAnims, const char *path, const char *libraryPath, int loopFrames ) {
	return loopFrames >= -1 && numAnims == 1 && idStr::Cmp( path, libraryPath ) == 0;
}

// Keep frame commands in the same suffix as ConvertTimeToFrame. A seek
// back into the introduction must still be able to reach its target.
constexpr int CommandLoopStart( int numFrames, int loopFrames, int target ) {
	return loopFrames > 0 && loopFrames < numFrames && target >= numFrames - loopFrames ? numFrames - loopFrames : 0;
}
} // namespace jkx
