// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Outcast plays custom speech directly even in a cinematic. Academy
// suppresses it only while skipping that cinematic.
constexpr bool SkipSpeechSP( bool academy, bool camera, bool skipping ) {
	return academy && camera && skipping;
}

// VoiceVolume is -1 in a pause between syllables. Only silence releases
// the target and lets the head settle back on its original line of sight.
constexpr int SpeechVolumeSP( bool playing, int level ) {
	return !playing ? 0 : level ? level : -1;
}

constexpr float SpeechTargetSP( float target, int volume, int rise, float draw ) {
	if ( !volume ) {
		return 0.0f;
	}
	const float next = target + ( rise > 2 ? draw * rise : 0.0f );
	return next < -7.0f ? -7.0f : next > 7.0f ? 7.0f : next;
}

constexpr float SpeechStepSP( float current, float target, int elapsed ) {
	return current + ( target - current ) * ( elapsed / 150.0f );
}
} // namespace jkx
