#pragma once

namespace jkx {

// Raven G_Animate advances one MD3 frame per SP simulation interval.
constexpr int NextModelFrame( int frame, int start, int end ) {
	if ( frame == end || start == end ) {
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

}
