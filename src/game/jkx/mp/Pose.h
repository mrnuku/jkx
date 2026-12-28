// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// G_G2PlayerAngles and CG_G2PlayerAngles calculate the lean before
// setting leg yaw. Thus the forward axis is still world X. Both clear
// roll afterwards, but only Academy also discards the pitch.
constexpr float LegPitchJK2MP( float velocityX ) {
	return velocityX * 0.05f;
}

// CG_SwingAngles gives an idle Outcast torso a dead band. Running and
// attacking start the swing even if the player only nudges the view.
struct torsoPitchJK2MP_t {
	float angle	   = 0.0f;
	bool  swinging = false;

	constexpr void Update( float pitch, bool idle, int msec ) {
		const float destination = pitch * 0.75f;
		const float delta		= destination - angle;
		const float distance	= delta < 0.0f ? -delta : delta;
		if ( !idle || distance > 15.0f ) {
			swinging = true;
		}
		if ( !swinging ) {
			return;
		}
		const float scale = distance < 7.5f ? 0.5f : distance < 15.0f ? 1.0f : 2.0f;
		const float step  = msec * scale * 0.1f;
		if ( step >= distance ) {
			angle	 = destination;
			swinging = false;
		} else if ( distance - step > 30.0f ) {
			angle = destination + ( delta < 0.0f ? 29.0f : -29.0f );
		} else {
			angle += delta < 0.0f ? -step : step;
		}
	}
};

// Both G_G2ClientSpineAngles and CG_G2ClientSpineAngles limit just the
// positive turn, before adding the independent torso direction.
constexpr float SpineYawJK2MP( float pitch, float yaw, bool chest ) {
	const float angle = yaw * ( chest ? 0.20f : 0.25f ) - pitch * ( yaw * ( chest ? 0.020f : 0.0005f ) );
	return angle > 20.0f ? 20.0f : angle;
}

constexpr float LookAngleJK3MP( float previous, float delta, float limit, bool smoothing ) {
	if ( !smoothing ) {
		return delta;
	}
	const float goal	   = delta < -limit ? -limit : delta > limit ? limit : delta;
	float		difference = goal - previous;
	if ( difference > 180.0f ) {
		difference -= 360.0f;
	} else if ( difference < -180.0f ) {
		difference += 360.0f;
	}
	return previous + difference * 0.1f * 1.5f;
}

constexpr float ChestAngleJK3MP( float spine, float turn ) {
	return spine ? ( spine + turn ) * 0.5f : turn;
}

struct lookYawJK3MP_t {
	float chest;
	float neck;
	float head;
};

// BG_G2ClientNeckAngles limits only the pose. Feeding these tighter
// asymmetric bounds back into BG_UpdateLookAngles changes the return.
constexpr lookYawJK3MP_t LookYawJK3MP( float smoothed, float spine ) {
	const float yaw = smoothed < -55.0f ? -55.0f : smoothed > 50.0f ? 50.0f : smoothed;
	return { ChestAngleJK3MP( spine, yaw * 0.1f ), yaw * 0.3f, yaw * 0.6f };
}

struct lookTargetJK3MP_t {
	int life	   = 0;
	int spawnId	   = 0;
	int targetLife = 0;

	// A player can respawn without changing its entity. NPCs instead have
	// a fresh spawn ID for each life and need no additional generation.
	constexpr bool CanResolve( int owner, bool npc, int generation ) const {
		return spawnId != 0 && life == owner && ( npc ? targetLife == 0 : targetLife > 0 && targetLife == generation );
	}

	constexpr bool Matches( int owner, int spawn, int target ) const {
		return life == owner && spawnId == spawn && targetLife == target;
	}
};

}
