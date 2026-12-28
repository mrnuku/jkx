// Copyright (C) 2026 JKX
#pragma once

#include "NPCLoadout.h"

// AI_ImperialProbe.cpp and NPC_AI_ImperialProbe.c, Raven Software and OpenJK contributors.
namespace jkx {
// NPC_BehaviorSet_ImperialProbe delegates every other order to the default set.
constexpr bool IsProbeOrder( const char *behavior ) {
	return !*behavior || NPCNameMatch( behavior, "bs_default" ) || NPCNameMatch( behavior, "bs_stand_guard" ) ||
		   NPCNameMatch( behavior, "bs_stand_and_shoot" ) || NPCNameMatch( behavior, "bs_patrol" ) ||
		   NPCNameMatch( behavior, "bs_hunt_and_kill" );
}

// NPC_RunBehavior handles BS_CINEMATIC before NPC_BehaviorSet_Seeker.
// A camera alone is different. The active drone must still run its death
// check. Outcast delegates other orders to Default, Academy keeps flying.
constexpr bool SeekerOrderSP( bool academy, const char *behavior, bool passive = false ) {
	return !passive && !NPCNameMatch( behavior, "bs_cinematic" ) && ( academy || IsProbeOrder( behavior ) );
}

constexpr bool AirborneStrafe( bool visible, int now, int standTime ) {
	return visible && standTime < now;
}

// NPC_Begin only scales health supplied by the NPC profile. A nonzero
// authored health override wins even when below the normal difficulty floor.
constexpr int ProbeHealth( int profile, int authored, int skill ) {
	return authored ? authored : profile + ( profile / 4 ) * skill;
}

constexpr bool ProbeChatterDue( bool engaged, bool patrolReady, bool angerReady ) {
	return patrolReady && ( !engaged || angerReady );
}

constexpr bool ProbeWaitForDrop( bool enemy, bool look, bool dropping ) {
	return !enemy && !look && dropping;
}

constexpr float ProbeGoalDecay( float velocity, float difference ) {
	if ( difference < -24 || difference > 24 ) {
		return velocity;
	}
	const float reduced = velocity * 0.85f;
	return reduced > -2 && reduced < 2 ? 0 : reduced;
}

constexpr float RemoteIdealSquared( float draw ) {
	return 80 * 80 + 80 * 80 * draw;
}

constexpr float RemoteHeight( float velocity, float difference, bool combat ) {
	const float limit = combat ? 2 : 24;
	if ( difference >= -limit && difference <= limit ) {
		return velocity;
	}
	const float delta = difference < -24 ? -24 : difference > 24 ? 24 : difference;
	return ( velocity + delta * ( combat ? 10 : 1 ) ) * 0.5f;
}

// Remote_Hunt returns early for a visible target inside the advance
// threshold. Outcast and the Academy server retain the reverse impulse on an unseen route.
constexpr int RemoteThrust( float horizontalSquared, float idealSquared, bool visible, int skill ) {
	const int distance = int( horizontalSquared );
	if ( visible && distance <= idealSquared * 1.25f ) {
		return 0;
	}
	const int speed = 10 + 5 * skill;
	return distance < idealSquared * 0.75f ? -speed : speed;
}

constexpr float ProbeDecay( float velocity ) {
	velocity *= 0.85f;
	return velocity > -1.0f && velocity < 1.0f ? 0.0f : velocity;
}

constexpr float ProbeCombatHeight( float velocity, float difference, float limit = 16.0f, float deadZone = 8.0f ) {
	if ( difference >= -deadZone && difference <= deadZone ) {
		return velocity;
	}
	return ( velocity + ( difference < -limit ? -limit : difference > limit ? limit : difference ) ) * 0.5f;
}

// NPC_MoveToGoal sets MT_FLYSWIM vertical velocity from the next navigation step.
constexpr float ProbeRouteHeight( float difference ) {
	return difference < -64.0f ? -64.0f : difference > 64.0f ? 64.0f : difference;
}

constexpr bool ProbeCanStrafe( float fraction ) {
	return fraction > 0.9f;
}

constexpr bool ProbeAdvances( float horizontalDistanceSquared ) {
	return static_cast<int>( horizontalDistanceSquared ) > 128 * 128;
}

constexpr bool ProbeDrops( int health, bool primary, bool pulse, float groundFraction ) {
	return primary || ( ( pulse || health < 30 ) && groundFraction == 1.0f );
}

constexpr bool ProbeMayShoot( bool visible, bool chase ) {
	return visible || !chase;
}

struct probeRanged_t {
	bool face;
	bool fire;
	bool hunt;
};

// An unseen target still receives a shot when pursuit is forbidden. Only the probe
// forces a turn toward the target. The remote spins independently of its shot.
constexpr probeRanged_t ProbeRanged( bool visible, bool chase, bool delayDone, bool remote ) {
	const bool ranged = ProbeMayShoot( visible, chase );
	return { ranged && !remote, ranged && delayDone, chase };
}

// The releases calculated these bounds but always rolled 500..3000.
// Keep OpenJK's correction so the calculated skill intervals take effect.
constexpr int ProbeDelayMinimum( int skill ) {
	return skill == 1 ? 300 : 500;
}

constexpr int ProbeDelayMaximum( int skill ) {
	return skill == 0 ? 3000 : skill == 1 ? 1500 : 2000;
}

constexpr int ProbeDelay( int skill, bool remote, int draw ) {
	// Remote_Ranged always uses 500..3000.
	return ( remote ? 500 : ProbeDelayMinimum( skill ) ) + draw;
}

constexpr int ProbeDelayCount( int skill, bool remote ) {
	return ( remote ? 3000 : ProbeDelayMaximum( skill ) ) - ProbeDelay( skill, remote, 0 ) + 1;
}
}
