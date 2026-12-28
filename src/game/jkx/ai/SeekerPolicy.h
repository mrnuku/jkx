// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr float SEEKER_RADIUS		 = 1024.0f;
constexpr float SEEKER_BEST_DISTANCE = SEEKER_RADIUS * SEEKER_RADIUS + 1.0f;

constexpr bool SeekerCandidate( bool friendly, bool neutral, float distanceSquaredXY, float best ) {
	return !friendly && !neutral && distanceSquaredXY <= best;
}

constexpr bool SeekerStrafe( float fraction ) {
	return fraction > 0.9f;
}

constexpr float SeekerHeight( float velocity, float difference ) {
	return difference >= -2.0f && difference <= 2.0f ? velocity
													 : ( velocity + ( difference < -24.0f  ? -24.0f
																	  : difference > 24.0f ? 24.0f
																						   : difference ) ) *
														   0.5f;
}

// Only a chasing Seeker breaks off its ranged decision on loss of sight.
// An exhausted one destroys itself on the next ranged tick, even during cooldown.
enum class seekerShot_t {
	WAIT,
	FIRE,
	EXHAUSTED
};

constexpr seekerShot_t SeekerRanged( bool chase, bool visible, int count, bool ready ) {
	if ( chase && !visible ) {
		return seekerShot_t::WAIT;
	}
	return count <= 0 ? seekerShot_t::EXHAUSTED : ready ? seekerShot_t::FIRE : seekerShot_t::WAIT;
}

constexpr bool SeekerScansActor( bool multiplayer, bool npc, bool playing ) {
	return npc || ( multiplayer && playing );
}

constexpr bool SeekerRetains( bool alive, int number, bool seeker ) {
	// Even the arena's NPC_BSSeeker_Default drops slot zero and other Seekers.
	return alive && number != 0 && !seeker;
}

constexpr bool SeekerOrbit( float distanceSquaredXY ) {
	return distanceSquaredXY < 80.0f * 80.0f;
}

// Outcast and arena hunters use the path direction as an impulse.
// Academy campaign delegates a hidden enemy to the normal goal mover.
constexpr bool SeekerMoveToGoal( bool academyCampaign, bool pursuit ) {
	return !pursuit || academyCampaign;
}

constexpr float SeekerThrust( int skill ) {
	return 10.0f + 2.0f * skill;
}

enum class seekerHunt_t {
	HOLD,
	STRAFE,
	ADVANCE,
	ROUTE
};

constexpr seekerHunt_t SeekerHunt( bool chase, bool visible, int standTime, int now, float distanceSquaredXY ) {
	if ( !chase ) {
		return seekerHunt_t::HOLD;
	}
	if ( standTime < now && visible ) {
		return seekerHunt_t::STRAFE;
	}
	if ( distanceSquaredXY <= 80.0f * 80.0f ) {
		return seekerHunt_t::HOLD;
	}
	return visible ? seekerHunt_t::ADVANCE : seekerHunt_t::ROUTE;
}

}
