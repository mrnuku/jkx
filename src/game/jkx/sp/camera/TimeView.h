// Copyright (C) 2026 JKX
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

// CG_CalcIdealThirdPersonViewLocation and CG_ForceSpeedFOV share the
// attack and release ramps. The last half second takes precedence.
constexpr float SpeedViewFractionSP( int duration, int remaining ) {
	if ( remaining <= 0 ) {
		return 0.0f;
	}
	if ( remaining < 500 ) {
		return remaining / 500.0f;
	}
	const int elapsed = duration - remaining;
	return elapsed < 1000 ? elapsed / 1000.0f : 1.0f;
}

struct speedViewSP_t {
	float range;
	float fov;
};

constexpr speedViewSP_t SpeedViewSP( int rank, int duration, int remaining ) {
	if ( rank < 1 || rank > 3 ) {
		return { };
	}
	const float scale = ( rank + 1 ) * SpeedViewFractionSP( duration, remaining );
	return { 15.0f * scale, 10.0f * scale };
}

constexpr float ChaseIntervalSP( int elapsed, float timeScale ) {
	return elapsed > 0 && timeScale > 0.0f ? elapsed / timeScale : float( elapsed );
}

constexpr float RemoteEyeFovSP( float horizontal ) {
	return horizontal < 10.0f ? 10.0f : horizontal > 120.0f ? 120.0f : horizontal;
}

constexpr float SaberEyeBlendSP( float pitch ) {
	const float amount = pitch < 0.0f ? -pitch : pitch;
	return amount < 90.0f ? amount / 90.0f : 1.0f;
}

enum class captureView_t {
	Free,
	Sand,
	Wampa,
	Rancor
};

constexpr float HeldRangeJK3SP( captureView_t kind, float scale, float range ) {
	return kind == captureView_t::Sand	   ? 180.0f
		   : kind == captureView_t::Wampa  ? 120.0f * scale
		   : kind == captureView_t::Rancor ? 180.0f * scale
										   : range;
}

constexpr float HeldHeightJK3SP( captureView_t kind, float height ) {
	return kind == captureView_t::Sand ? 192.0f : kind == captureView_t::Wampa ? -48.0f : height;
}

constexpr float SpeedCameraBlendSP( int remaining ) {
	return remaining >= 100 ? 0.75f : remaining > 0 ? 1.0f - 0.25f * remaining / 100.0f : 1.0f;
}
}
