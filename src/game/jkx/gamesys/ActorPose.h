// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// CG_FirstAnimFrame only delays an Outcast client changing speed on
// an existing sequence. Q4 reports the first cycling frame as one.
constexpr bool AcceptBodyRateMP( bool academy, bool server, bool starting, int frames, int frame ) {
	return academy || server || starting || frames < 2 || frame == 1;
}

constexpr float BodyRateMP( bool torso, bool rage, float legRate ) {
	if ( torso ) {
		return rage ? 1.7f : 1.0f;
	}
	return rage && legRate != 1.0f ? 1.3f : legRate;
}

// Q3_SetLockAngle samples AUTO once on the receiver. OFF releases the
// override even when the previous absolute yaw happened to be zero.
struct legYawLockSP_t {
	bool  locked;
	float yaw;

	constexpr float Offset( float viewYaw ) const {
		return yaw - viewYaw;
	}
};

constexpr legYawLockSP_t ScriptLegYawSP( bool off, bool automatic, float requested, float viewYaw ) {
	return { !off, automatic ? viewYaw : requested };
}

// CG_PlayerLegsYawFromMovement turns back to forward faster than it
// follows a stride. A nearly straight retreat uses the return rate.
constexpr float LegTurnSP( float previous, float movement, bool moving, bool backwards, float speedScale ) {
	const bool	stride = moving && movement >= -150.0f && movement <= 150.0f;
	const float limit  = ( stride ? 5.0f : 10.0f ) * speedScale;
	const float yaw	   = movement < -60.0f ? -60.0f : movement > 60.0f ? 60.0f : movement;
	const float delta  = ( stride ? ( backwards ? -yaw : yaw ) : 0.0f ) - previous;
	const float next   = previous + ( delta < -limit ? -limit : delta > limit ? limit : delta );
	return next < -60.0f ? -60.0f : next > 60.0f ? 60.0f : next;
}

constexpr bool PelvisCompensationSP( bool academy, int compensation ) {
	return academy && compensation > 2;
}

constexpr bool CorrectMotionSP( int compensation, bool split, bool flipping, bool legsSpin, bool torsoSpin ) {
	return compensation != 0 && split && !flipping && !legsSpin && !torsoSpin;
}

} // namespace jkx
