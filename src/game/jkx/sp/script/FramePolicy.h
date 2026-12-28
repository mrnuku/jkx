// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Preserve the conservative actor radius even if the script requests a
// smaller sphere. The submission must still contain the full skinned pose.
constexpr float PresentationRadiusSP( int actorRadius, float scriptRadius ) {
	return scriptRadius > actorRadius && scriptRadius <= 65536.0f ? scriptRadius : float( actorRadius );
}


// Converted campaign materials use a separate clock switch because MD3
// already owns parms 8..10 and brush frame selection owns 8 and 9.
constexpr int SHADERPARM_DISABLE_SHADER_ANIM = 11;

// EF_ANIM_ALLFAST samples the same clock for every prop, including
// models first shown by a later USE. Never accumulate event drift.
constexpr int FastModelFrameSP( int now, int frames ) {
	return now >= 0 && frames > 1 ? ( now / 100 ) % frames : 0;
}

constexpr int FastModelDelaySP( int now ) {
	return now >= 0 ? 100 - now % 100 : 100;
}

// Raven G_Animate advances one MD3 frame per SP simulation interval.
constexpr int NextModelFrame( int frame, int start, int end, bool loop = false ) {
	if ( frame == end ) {
		return loop ? start : end;
	}
	if ( start == end ) {
		return end;
	}
	if ( start < end ) {
		return frame < start || frame > end ? start : frame + 1;
	}
	return frame > start || frame < end ? start : frame - 1;
}

constexpr int SetAnimFrame( int frame, int start, int end, int requested ) {
	if ( requested >= end ) {
		return end;
	}
	return requested >= start ? requested : frame;
}

// G_Animate releases TID_ANIM_BOTH on the tick *after* reaching the
// endpoint, even for a loop which immediately wraps to the first frame.
constexpr bool ModelFramePendingSP( int current, int end, bool advancing ) {
	return current != end || advancing;
}

// Ghoul2 uses an exclusive endpoint. In contrast, an MD3 end is a
// directly addressable frame. A start must always be a real sample.
constexpr bool ModelFrameValidSP( int mode, float value, int frames, bool root ) {
	return mode == 0 || value < frames || ( root && mode == 2 && value == frames );
}

constexpr bool RootFrameCompleteSP( int sampled, int end ) {
	return sampled + 1 >= end;
}

// G_Animate samples EF_SHADER_ANIM before the frame or loop flag. A
// manual shader frame may sit at the endpoint without releasing a WAIT.
struct modelFrameTickSP_t {
	int	 frame;
	bool suspended;
	bool complete;
};

constexpr modelFrameTickSP_t ModelFrameTickSP( int frame, int start, int end, bool loop, bool shader ) {
	if ( shader ) {
		return { frame, true, false };
	}
	return { NextModelFrame( frame, start, end, loop ), false, frame == end };
}
}
