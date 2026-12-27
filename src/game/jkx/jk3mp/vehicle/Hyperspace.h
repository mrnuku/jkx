#pragma once

namespace jkx {
constexpr int	hyperSpaceDuration = 4000;
constexpr int	hyperTransfer	   = 3000;
constexpr int	hyperKnockback	   = 160;
constexpr float hyperSpeed		   = 10000.0f;

constexpr bool BoundaryScanJK3MP( int now, int until ) {
	return until > 0 && now <= until;
}

constexpr bool FlightTransferJK3MP( bool jump, bool ready, int elapsed ) {
	return jump && ready && elapsed >= hyperTransfer && elapsed < hyperSpaceDuration;
}

// The snapshot clears readiness on transfer, but doesn't timestamp the
// touch. Only predict the interval guaranteed even for the earliest exit.
constexpr int HyperKnockbackRemainingJK3MP( int start, bool ready, int now ) {
	const int elapsed = now - start;
	return start > 0 && !ready && elapsed >= hyperTransfer && elapsed < hyperTransfer + hyperKnockback
			   ? hyperTransfer + hyperKnockback - elapsed
			   : 0;
}

constexpr bool InHyperspaceJK3MP( int now, int start ) {
	return start > 0 && now - start < hyperSpaceDuration;
}

constexpr float HyperTurnJK3MP( float delta, float seconds ) {
	const float rate = 90.0f * seconds;
	return delta > rate ? rate : delta < -rate ? -rate : delta;
}

constexpr bool HyperAlignedJK3MP( float delta, float seconds ) {
	return delta > -90.0f * seconds && delta < 90.0f * seconds;
}

constexpr float HyperSpeedJK3MP( int elapsed, bool ready ) {
	if ( elapsed < hyperTransfer ) {
		return ready ? hyperSpeed : 0.0f;
	}
	// The release uses the transfer fraction as divisor even on the short exit leg.
	const float fraction = float( elapsed ) / hyperSpaceDuration;
	return 200.0f + ( 1.0f - fraction ) * ( 1.0f / 0.75f ) * ( hyperSpeed - 200.0f );
}
} // namespace jkx
