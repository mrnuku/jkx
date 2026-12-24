#pragma once

namespace jkx {
constexpr bool EvasionShotSP( int level, bool fightingPlayer ) {
	return level > 5 && fightingPlayer;
}

constexpr bool ProbeMatrixJumpJK3SP( int now, int last, float speed, float spin ) {
	return spin == 0.0f && now - last > 5000 && speed > 30.0f;
}

constexpr bool MatrixJumpClearJK3SP( float fraction ) {
	return fraction > 0.75f;
}

constexpr bool SaberDeathViewSP( int level, bool academy, bool saber, bool wampa, bool lastInRoom, bool lastInGroup ) {
	const bool special = saber || ( academy && wampa );
	if ( level >= 4 ) {
		return level > 4 || lastInGroup || ( academy && special );
	}
	return level != 0 && special && ( level > 2 || lastInRoom );
}

constexpr bool DeathViewDoneSP( int elapsed, int duration, bool falling, bool grounded, bool status,
								bool academyCamera ) {
	return elapsed < 0 || elapsed > duration || ( falling && grounded ) || status || academyCamera;
}

// CG_MatrixEffect wraps only after passing the last frame of each orbit.
constexpr int MatrixPhaseSP( int elapsed, int period ) {
	return elapsed > 0 && period > 0 ? 1 + ( elapsed - 1 ) % period : 0;
}

constexpr int MatrixPeriodSP( int duration, bool falling, int grabSpins ) {
	return falling ? 1000 : grabSpins > 0 ? duration / grabSpins : duration;
}

constexpr float DeathScaleSP( int elapsed, bool falling ) {
	// CG_MatrixEffect submits a two-decimal timescale with a minimum of .01.
	return falling ? 0.25f : elapsed < 10 ? 0.01f : float( ( elapsed + 5 ) / 10 ) / 100.0f;
}

constexpr float DeathViewDipSP( int elapsed ) {
	// The final third starts at .66 but Raven divides by .33 on both sides.
	return elapsed < 330 ? elapsed / 330.0f : elapsed > 660 ? ( 1000 - elapsed ) / 330.0f : 1.0f;
}

// MEF_LOOK_AT_ENEMY holds the angle through the first half, then
// releases it linearly while the camera remains at triple range.
constexpr float MatrixFocusScaleJK3SP( int elapsed ) {
	return elapsed <= 500 ? 1.0f : elapsed >= 1000 ? 0.0f : ( 1000 - elapsed ) / 500.0f;
}

constexpr float SpeedCameraBlendSP( int remaining ) {
	return remaining >= 100 ? 0.75f : remaining > 0 ? 1.0f - 0.25f * remaining / 100.0f : 1.0f;
}
}
