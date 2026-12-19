#pragma once

namespace jkx {
// Native voice history is normalized. Keep the existing four mouth levels.
constexpr int FaceTalkLevel( float peak ) {
	return peak < 0.02f ? 0 : peak >= 0.75f ? 4 : 1 + int( peak * 4.0f );
}

// Raven stores a negative deadline while a gesture is active. Equality
// still belongs to that gesture, not to the subsequent rest interval.
constexpr bool FaceActive( int deadline, int now ) {
	return deadline < 0 && -deadline >= now;
}

constexpr float BlinkFraction( bool closing, bool wink, int elapsed ) {
	const int	blend	 = closing && wink ? 80 / 3 : 80;
	const float fraction = elapsed >= blend ? 1.0f : elapsed <= 0 ? 0.0f : float( elapsed ) / blend;
	return closing ? fraction : 1.0f - fraction;
}
} // namespace jkx
