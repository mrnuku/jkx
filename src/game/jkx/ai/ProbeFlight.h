#pragma once

// Outcast single-player AI_ImperialProbe.cpp, Raven Software and OpenJK contributors.
namespace jk2 {
inline float ProbeDecay( float velocity ) {
	velocity *= 0.85f;
	return velocity > -1.0f && velocity < 1.0f ? 0.0f : velocity;
}

inline float ProbeCombatHeight( float velocity, float difference ) {
	if ( difference >= -8.0f && difference <= 8.0f ) {
		return velocity;
	}
	return ( velocity + ( difference < -16.0f ? -16.0f : difference > 16.0f ? 16.0f : difference ) ) * 0.5f;
}

// NPC_MoveToGoal sets MT_FLYSWIM vertical velocity from the next navigation step.
inline float ProbeRouteHeight( float difference ) {
	return difference < -64.0f ? -64.0f : difference > 64.0f ? 64.0f : difference;
}

inline bool ProbeCanStrafe( float fraction ) {
	return fraction > 0.9f;
}

inline bool ProbeAdvances( float horizontalDistanceSquared ) {
	return static_cast<int>( horizontalDistanceSquared ) > 128 * 128;
}

inline bool ProbeDrops( int health, bool primary, bool pulse, float groundFraction ) {
	return primary || ( ( pulse || health < 30 ) && groundFraction == 1.0f );
}

inline bool ProbeMayShoot( bool visible, bool chase ) {
	return visible || !chase;
}

inline int ProbeDelayMinimum( int skill ) {
	return skill == 1 ? 300 : 500;
}

inline int ProbeDelayMaximum( int skill ) {
	return skill == 0 ? 3000 : skill == 1 ? 1500 : 2000;
}
}
