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

inline bool ProbeCanStrafe( float fraction ) {
	return fraction > 0.9f;
}

inline bool ProbeAdvances( float horizontalDistanceSquared ) {
	return static_cast<int>( horizontalDistanceSquared ) > 128 * 128;
}

inline bool ProbeDrops( int health, bool primary, bool pulse, float groundFraction ) {
	return primary || ( ( pulse || health < 30 ) && groundFraction == 1.0f );
}
}
